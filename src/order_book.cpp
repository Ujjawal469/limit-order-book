#include "lob/order_book.hpp"

#include <algorithm>
#include <iterator>
#include <utility>
#include <vector>

namespace lob {
namespace {

CommandResult RejectedResult(std::uint64_t sequence, OrderId id, RejectReason reason) {
  return CommandResult{sequence, {Rejected{id, reason}}};
}

}  // namespace

void OrderBook::write_ledger(const Order& order) {
  accepted_[order.id] = Accounting{order.original, order.remaining, order.filled, order.cancelled};
}

void OrderBook::match(Order& taker, std::vector<Event>& events) {
  auto fill_best = [this, &taker, &events](auto& book) -> bool {
    if (book.empty()) {
      return false;
    }
    const Price maker_price = book.begin()->first;
    const bool price_crosses =
        taker.side == Side::Buy ? maker_price <= taker.price : maker_price >= taker.price;
    if (!price_crosses) {
      return false;
    }

    Level& level = book.begin()->second;
    Order& maker = level.orders.front();
    const Quantity traded = std::min(taker.remaining, maker.remaining);
    if (traded == 0) {
      return false;
    }

    maker.remaining -= traded;
    maker.filled += traded;
    taker.remaining -= traded;
    taker.filled += traded;
    level.total -= traded;
    write_ledger(maker);
    write_ledger(taker);

    const OrderId maker_id = maker.id;
    const Price trade_price = maker.price;
    const Quantity maker_remaining = maker.remaining;
    events.push_back(Trade{maker_id, taker.id, taker.side, trade_price, traded, maker_remaining, taker.remaining});

    if (maker.remaining == 0) {
      resting_index_.erase(maker_id);
      level.orders.pop_front();
      --level.count;
      if (level.orders.empty()) {
        book.erase(book.begin());
      }
    }
    return true;
  };

  while (taker.remaining > 0) {
    const bool traded = taker.side == Side::Buy ? fill_best(asks_) : fill_best(bids_);
    if (!traded) {
      break;
    }
  }
}

void OrderBook::rest(const Order& order) {
  auto insert = [this, &order](auto& book) {
    Level& level = book.try_emplace(order.price).first->second;
    level.orders.push_back(order);
    level.total += order.remaining;
    ++level.count;
    resting_index_.emplace(order.id, RestingLocation{order.side, order.price, std::prev(level.orders.end())});
  };
  if (order.side == Side::Buy) {
    insert(bids_);
  } else {
    insert(asks_);
  }
}

CommandResult OrderBook::add(OrderId id, Side side, Price price, Quantity qty, TimeInForce tif) {
  const std::uint64_t sequence = next_sequence_;
  ++next_sequence_;

  if (qty == 0) {
    return RejectedResult(sequence, id, RejectReason::InvalidQuantity);
  }
  if (price <= 0) {
    return RejectedResult(sequence, id, RejectReason::InvalidPrice);
  }
  if (accepted_.contains(id)) {
    return RejectedResult(sequence, id, RejectReason::DuplicateOrderId);
  }
  if (tif != TimeInForce::Gtc && tif != TimeInForce::Ioc && tif != TimeInForce::Fok &&
      tif != TimeInForce::PostOnly) {
    return RejectedResult(sequence, id, RejectReason::InvalidTimeInForce);
  }

  if (tif == TimeInForce::Fok) {
    Quantity crossing = 0;
    if (side == Side::Buy) {
      for (const auto& level : asks_) {
        if (level.first > price) {
          break;
        }
        crossing += level.second.total;
      }
    } else {
      for (const auto& level : bids_) {
        if (level.first < price) {
          break;
        }
        crossing += level.second.total;
      }
    }
    if (crossing < qty) {
      return RejectedResult(sequence, id, RejectReason::FokInsufficientLiquidity);
    }
  }

  if (tif == TimeInForce::PostOnly) {
    const bool would_trade = side == Side::Buy ? !asks_.empty() && price >= asks_.begin()->first
                                               : !bids_.empty() && price <= bids_.begin()->first;
    if (would_trade) {
      return RejectedResult(sequence, id, RejectReason::PostOnlyWouldCross);
    }
  }

  accepted_.emplace(id, Accounting{qty, qty, 0, 0});
  std::vector<Event> events;
  events.push_back(Accepted{id, side, price, qty, tif});
  Order taker{id, side, price, qty, qty, 0, 0};
  match(taker, events);
  if (tif == TimeInForce::Ioc) {
    if (taker.remaining > 0) {
      events.push_back(Cancelled{id, taker.remaining});
      taker.cancelled = taker.remaining;
      taker.remaining = 0;
    }
  } else if (tif != TimeInForce::Fok && taker.remaining > 0) {
    rest(taker);
  }
  write_ledger(taker);
  return CommandResult{sequence, std::move(events)};
}

CommandResult OrderBook::cancel(OrderId id) {
  const std::uint64_t sequence = next_sequence_;
  ++next_sequence_;

  const auto found = resting_index_.find(id);
  if (found == resting_index_.end()) {
    return RejectedResult(sequence, id, RejectReason::UnknownOrderId);
  }

  const RestingLocation location = found->second;
  auto unlink = [&](auto& book) {
    const auto level_it = book.find(location.price);
    Level& level = level_it->second;
    const Quantity cancelled_qty = location.order->remaining;
    location.order->cancelled += cancelled_qty;
    location.order->remaining = 0;
    write_ledger(*location.order);
    level.total -= cancelled_qty;
    level.orders.erase(location.order);
    --level.count;
    if (level.orders.empty()) {
      book.erase(level_it);
    }
    return cancelled_qty;
  };

  const Quantity cancelled_qty = location.side == Side::Buy ? unlink(bids_) : unlink(asks_);
  resting_index_.erase(found);
  return CommandResult{sequence, {Cancelled{id, cancelled_qty}}};
}

CommandResult OrderBook::modify(OrderId id, Price new_price, Quantity new_qty) {
  const std::uint64_t sequence = next_sequence_;
  ++next_sequence_;
  if (new_qty == 0) {
    return RejectedResult(sequence, id, RejectReason::InvalidQuantity);
  }
  if (new_price <= 0) {
    return RejectedResult(sequence, id, RejectReason::InvalidPrice);
  }
  const auto found = resting_index_.find(id);
  if (found == resting_index_.end()) {
    return RejectedResult(sequence, id, RejectReason::UnknownOrderId);
  }

  const RestingLocation location = found->second;
  Order& resting = *location.order;
  const Price old_price = resting.price;
  const Quantity old_remaining = resting.remaining;
  const bool keeps_place = new_price == old_price && new_qty <= old_remaining;

  if (keeps_place) {
    if (new_qty < old_remaining) {
      const Quantity difference = old_remaining - new_qty;
      resting.cancelled += difference;
      resting.remaining = new_qty;
      Level& level = resting.side == Side::Buy ? bids_.find(location.price)->second
                                               : asks_.find(location.price)->second;
      level.total -= difference;
      write_ledger(resting);
    }
    return CommandResult{sequence, {Modified{id, old_price, new_price, old_remaining, new_qty, true}}};
  }

  const bool would_trade = new_price != old_price &&
                           (resting.side == Side::Buy ? !asks_.empty() && new_price >= asks_.begin()->first
                                                      : !bids_.empty() && new_price <= bids_.begin()->first);

  Order amended = resting;
  auto unlink = [&](auto& book) {
    const auto level_it = book.find(location.price);
    Level& level = level_it->second;
    level.total -= old_remaining;
    level.orders.erase(location.order);
    --level.count;
    if (level.orders.empty()) {
      book.erase(level_it);
    }
  };
  if (amended.side == Side::Buy) {
    unlink(bids_);
  } else {
    unlink(asks_);
  }
  resting_index_.erase(found);

  if (new_qty > old_remaining) {
    amended.original += new_qty - old_remaining;
  } else if (new_qty < old_remaining) {
    amended.cancelled += old_remaining - new_qty;
  }
  amended.remaining = new_qty;
  amended.price = new_price;
  write_ledger(amended);

  std::vector<Event> events;
  events.push_back(Modified{id, old_price, new_price, old_remaining, new_qty, false});
  if (would_trade) {
    match(amended, events);
  }
  if (amended.remaining > 0) {
    rest(amended);
  }
  write_ledger(amended);
  return CommandResult{sequence, std::move(events)};
}

std::optional<OrderBook::Quote> OrderBook::best_bid() const {
  if (bids_.empty()) {
    return std::nullopt;
  }
  const Level& level = bids_.begin()->second;
  return Quote{bids_.begin()->first, level.total, level.count};
}

std::optional<OrderBook::Quote> OrderBook::best_ask() const {
  if (asks_.empty()) {
    return std::nullopt;
  }
  const Level& level = asks_.begin()->second;
  return Quote{asks_.begin()->first, level.total, level.count};
}

std::optional<Price> OrderBook::spread() const {
  const std::optional<Quote> bid = best_bid();
  const std::optional<Quote> ask = best_ask();
  if (!bid.has_value() || !ask.has_value()) {
    return std::nullopt;
  }
  return ask->price - bid->price;
}

std::uint64_t OrderBook::total_resting_orders() const {
  std::uint64_t resting = 0;
  for (const auto& entry : bids_) {
    resting += entry.second.count;
  }
  for (const auto& entry : asks_) {
    resting += entry.second.count;
  }
  return resting;
}

std::uint64_t OrderBook::bid_level_count() const { return bids_.size(); }

std::uint64_t OrderBook::ask_level_count() const { return asks_.size(); }

std::vector<OrderBook::Quote> OrderBook::depth(Side side, std::uint64_t max_levels) const {
  std::vector<Quote> levels;
  if (max_levels == 0) {
    return levels;
  }
  auto append = [&](const auto& book_side) {
    for (const auto& entry : book_side) {
      if (levels.size() == max_levels) {
        break;
      }
      levels.push_back(Quote{entry.first, entry.second.total, entry.second.count});
    }
  };
  if (side == Side::Buy) {
    append(bids_);
  } else {
    append(asks_);
  }
  return levels;
}

std::optional<OrderBook::OrderDetail> OrderBook::find_order(OrderId id) const {
  const auto found = resting_index_.find(id);
  if (found == resting_index_.end()) {
    return std::nullopt;
  }
  const RestingLocation& location = found->second;
  const Order& order = *location.order;
  return OrderDetail{location.side, location.price, order.original, order.remaining, order.filled};
}

OrderBook::LevelView OrderBook::level_at(Side side, Price price) const {
  const Level* level = nullptr;
  if (side == Side::Buy) {
    const auto found = bids_.find(price);
    if (found == bids_.end()) {
      return LevelView{};
    }
    level = &found->second;
  } else {
    const auto found = asks_.find(price);
    if (found == asks_.end()) {
      return LevelView{};
    }
    level = &found->second;
  }

  LevelView view;
  view.total = level->total;
  view.count = level->count;
  view.orders.reserve(level->orders.size());
  for (const Order& order : level->orders) {
    view.orders.push_back(OrderView{order.id, order.original, order.remaining, order.filled, order.cancelled});
  }
  return view;
}

bool OrderBook::check_invariants() const {
  if (!bids_.empty() && !asks_.empty() && bids_.begin()->first >= asks_.begin()->first) {
    return false;
  }

  std::uint64_t resting_orders = 0;
  const auto check_side = [this, &resting_orders](const auto& book, Side side) {
    for (const auto& entry : book) {
      const Price price = entry.first;
      const Level& level = entry.second;
      if (level.count == 0 || level.total == 0 || level.orders.empty()) {
        return false;
      }
      Quantity summed = 0;
      std::uint64_t seen = 0;
      for (const Order& order : level.orders) {
        if (order.remaining == 0 || order.side != side || order.price != price) {
          return false;
        }
        const auto ledger = accepted_.find(order.id);
        if (ledger == accepted_.end()) {
          return false;
        }
        if (ledger->second.initial != order.original || ledger->second.remaining != order.remaining ||
            ledger->second.filled != order.filled || ledger->second.cancelled != order.cancelled) {
          return false;
        }
        const auto indexed = resting_index_.find(order.id);
        if (indexed == resting_index_.end() || indexed->second.side != side || indexed->second.price != price) {
          return false;
        }
        if (&(*indexed->second.order) != &order) {
          return false;
        }
        summed += order.remaining;
        ++seen;
        ++resting_orders;
      }
      if (summed != level.total || seen != level.count ||
          seen != static_cast<std::uint64_t>(level.orders.size())) {
        return false;
      }
    }
    return true;
  };

  if (!check_side(bids_, Side::Buy) || !check_side(asks_, Side::Sell)) {
    return false;
  }
  if (static_cast<std::uint64_t>(resting_index_.size()) != resting_orders) {
    return false;
  }

  for (const auto& entry : resting_index_) {
    const OrderId id = entry.first;
    const RestingLocation& location = entry.second;
    const Level* level = nullptr;
    if (location.side == Side::Buy) {
      const auto found = bids_.find(location.price);
      if (found == bids_.end()) {
        return false;
      }
      level = &found->second;
    } else {
      const auto found = asks_.find(location.price);
      if (found == asks_.end()) {
        return false;
      }
      level = &found->second;
    }
    bool found_order = false;
    for (const Order& order : level->orders) {
      if (order.id == id && &order == &(*location.order)) {
        found_order = true;
        break;
      }
    }
    if (!found_order) {
      return false;
    }
  }

  for (const auto& entry : accepted_) {
    const Accounting& accounting = entry.second;
    if (accounting.filled > accounting.initial) {
      return false;
    }
    const Quantity after_fill = accounting.initial - accounting.filled;
    if (accounting.remaining > after_fill || accounting.cancelled != after_fill - accounting.remaining) {
      return false;
    }
    const bool resting = resting_index_.contains(entry.first);
    if (resting != (accounting.remaining > 0)) {
      return false;
    }
  }
  return true;
}

}  // namespace lob
