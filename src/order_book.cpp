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
  if (accepted_ids_.contains(id)) {
    return RejectedResult(sequence, id, RejectReason::DuplicateOrderId);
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

  accepted_ids_.insert(id);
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
  return CommandResult{sequence, std::move(events)};
}

std::optional<Price> OrderBook::best_bid() const {
  if (bids_.empty()) {
    return std::nullopt;
  }
  return bids_.begin()->first;
}

std::optional<Price> OrderBook::best_ask() const {
  if (asks_.empty()) {
    return std::nullopt;
  }
  return asks_.begin()->first;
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

}  // namespace lob
