#include "lob/pooled_order_book.hpp"

#include <algorithm>
#include <bit>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

namespace lob {
namespace {

CommandResult RejectedResult(std::uint64_t sequence, OrderId id, RejectReason reason) {
  return CommandResult{sequence, {Rejected{id, reason}}};
}

}  // namespace

PooledOrderBook::PooledOrderBook(std::uint64_t max_resting, std::uint64_t max_accepted,
                                Price min_price, Price max_price, LadderKind ladder_kind,
                                std::size_t width)
    : max_resting_(max_resting),
      max_accepted_(max_accepted),
      min_price_(min_price),
      max_price_(max_price),
      ladder_kind_(ladder_kind),
      resting_slots_(static_cast<std::size_t>(max_resting)),
      id_table_(static_cast<std::size_t>(max_accepted)),
      bid_ladder_(width),
      ask_ladder_(width) {
  const std::size_t level0_words = (width / 64) + ((width % 64) == 0 ? 0 : 1);
  const std::size_t level1_words = (level0_words / 64) + ((level0_words % 64) == 0 ? 0 : 1);
  bid_occupancy_.level0.assign(level0_words, 0);
  bid_occupancy_.level1.assign(level1_words, 0);
  ask_occupancy_.level0.assign(level0_words, 0);
  ask_occupancy_.level1.assign(level1_words, 0);
}

std::optional<PooledOrderBook> PooledOrderBook::create(std::uint64_t max_resting,
                                                      std::uint64_t max_accepted, Price min_price,
                                                      Price max_price, LadderKind ladder_kind) {
  if (max_resting == 0 || max_accepted == 0 || max_resting > 4294967295ULL) {
    return std::nullopt;
  }
  if (min_price <= 0 || max_price <= 0 || min_price > max_price) {
    return std::nullopt;
  }
  if (ladder_kind != LadderKind::Direct && ladder_kind != LadderKind::Ring) {
    return std::nullopt;
  }

  const Price span = max_price - min_price;
  if (span == std::numeric_limits<Price>::max()) {
    return std::nullopt;
  }
  const Price width_price = span + 1;
  if (width_price <= 0 ||
      static_cast<std::uint64_t>(width_price) >
          static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
    return std::nullopt;
  }
  const std::size_t width = static_cast<std::size_t>(width_price);
  if (width > (std::numeric_limits<std::size_t>::max() - 63)) {
    return std::nullopt;
  }

  try {
    return PooledOrderBook{max_resting, max_accepted, min_price, max_price, ladder_kind, width};
  } catch (const std::bad_alloc&) {
    return std::nullopt;
  } catch (const std::length_error&) {
    return std::nullopt;
  }
}

std::optional<std::size_t> PooledOrderBook::find_id_index(OrderId id) const {
  if (id_table_.empty()) {
    return std::nullopt;
  }
  const std::size_t slot_count = id_table_.size();
  std::size_t index = static_cast<std::size_t>(id % slot_count);
  for (std::size_t probed = 0; probed < slot_count; ++probed) {
    const IdSlot& slot = id_table_[index];
    if (!slot.occupied) {
      return std::nullopt;
    }
    if (slot.id == id) {
      return index;
    }
    index = (index + 1) % slot_count;
  }
  return std::nullopt;
}

bool PooledOrderBook::id_accepted(OrderId id) const { return find_id_index(id).has_value(); }

bool PooledOrderBook::has_free_accepted() const { return accepted_count_ < id_table_.size(); }

bool PooledOrderBook::has_free_resting() const {
  for (const RestingSlot& slot : resting_slots_) {
    if (!slot.occupied) {
      return true;
    }
  }
  return false;
}

std::optional<std::uint32_t> PooledOrderBook::find_resting_slot(OrderId id) const {
  const std::optional<std::size_t> found = find_id_index(id);
  if (!found.has_value()) {
    return std::nullopt;
  }
  const IdSlot& slot = id_table_[*found];
  if (!slot.resting) {
    return std::nullopt;
  }
  return slot.resting_slot;
}

void PooledOrderBook::accept_id(OrderId id) {
  if (id_table_.empty()) {
    return;
  }
  const std::size_t slot_count = id_table_.size();
  std::size_t index = static_cast<std::size_t>(id % slot_count);
  for (std::size_t probed = 0; probed < slot_count; ++probed) {
    IdSlot& slot = id_table_[index];
    if (!slot.occupied) {
      slot.occupied = true;
      slot.id = id;
      slot.resting = false;
      slot.resting_slot = kEmptyLink;
      ++accepted_count_;
      return;
    }
    index = (index + 1) % slot_count;
  }
}

void PooledOrderBook::erase_id(OrderId id) {
  const std::optional<std::size_t> found = find_id_index(id);
  if (!found.has_value() || id_table_.empty()) {
    return;
  }
  const std::size_t slot_count = id_table_.size();
  std::size_t hole = *found;
  id_table_[hole] = IdSlot{};
  if (accepted_count_ > 0) {
    --accepted_count_;
  }
  std::size_t cursor = hole;
  while (true) {
    cursor = (cursor + 1) % slot_count;
    if (!id_table_[cursor].occupied) {
      return;
    }
    const std::size_t home = static_cast<std::size_t>(id_table_[cursor].id % slot_count);
    const bool stays =
        hole <= cursor ? (hole < home && home <= cursor) : (home > hole || home <= cursor);
    if (stays) {
      continue;
    }
    id_table_[hole] = id_table_[cursor];
    id_table_[cursor] = IdSlot{};
    hole = cursor;
  }
}

void PooledOrderBook::mark_resting(OrderId id, std::uint32_t slot) {
  const std::optional<std::size_t> found = find_id_index(id);
  if (!found.has_value()) {
    return;
  }
  id_table_[*found].resting = true;
  id_table_[*found].resting_slot = slot;
}

void PooledOrderBook::clear_resting(OrderId id) {
  const std::optional<std::size_t> found = find_id_index(id);
  if (!found.has_value()) {
    return;
  }
  id_table_[*found].resting = false;
  id_table_[*found].resting_slot = kEmptyLink;
}

std::uint32_t PooledOrderBook::take_resting_slot() {
  for (std::uint32_t index = 0; index < resting_slots_.size(); ++index) {
    if (!resting_slots_[index].occupied) {
      resting_slots_[index].occupied = true;
      resting_slots_[index].prev = kEmptyLink;
      resting_slots_[index].next = kEmptyLink;
      return index;
    }
  }
  return 0;
}

void PooledOrderBook::free_resting_slot(std::uint32_t slot) {
  if (resting_slots_[slot].occupied) {
    clear_resting(resting_slots_[slot].order.id);
  }
  resting_slots_[slot].occupied = false;
  resting_slots_[slot].order = Order{};
  resting_slots_[slot].prev = kEmptyLink;
  resting_slots_[slot].next = kEmptyLink;
}

bool PooledOrderBook::price_in_window(Price price) const {
  return price >= min_price_ && price <= max_price_;
}

std::size_t PooledOrderBook::price_index(Price price) const {
  return static_cast<std::size_t>(price - min_price_);
}

Price PooledOrderBook::price_at(std::size_t index) const {
  return min_price_ + static_cast<Price>(index);
}

PooledOrderBook::OccupancyBitset& PooledOrderBook::occupancy_for(Side side) {
  return side == Side::Buy ? bid_occupancy_ : ask_occupancy_;
}

const PooledOrderBook::OccupancyBitset& PooledOrderBook::occupancy_for(Side side) const {
  return side == Side::Buy ? bid_occupancy_ : ask_occupancy_;
}

std::vector<PooledOrderBook::Level>& PooledOrderBook::ladder_for(Side side) {
  return side == Side::Buy ? bid_ladder_ : ask_ladder_;
}

const std::vector<PooledOrderBook::Level>& PooledOrderBook::ladder_for(Side side) const {
  return side == Side::Buy ? bid_ladder_ : ask_ladder_;
}

void PooledOrderBook::set_level_occupied(Side side, std::size_t index) {
  OccupancyBitset& bits = occupancy_for(side);
  const std::size_t word = index / 64;
  bits.level0[word] |= std::uint64_t{1} << (index % 64);
  bits.level1[word / 64] |= std::uint64_t{1} << (word % 64);
}

void PooledOrderBook::clear_level_occupied(Side side, std::size_t index) {
  OccupancyBitset& bits = occupancy_for(side);
  const std::size_t word = index / 64;
  bits.level0[word] &= ~(std::uint64_t{1} << (index % 64));
  if (bits.level0[word] == 0) {
    bits.level1[word / 64] &= ~(std::uint64_t{1} << (word % 64));
  }
}

std::optional<std::size_t> PooledOrderBook::best_index(Side side) const {
  const OccupancyBitset& bits = occupancy_for(side);
  if (side == Side::Sell) {
    for (std::size_t level1 = 0; level1 < bits.level1.size(); ++level1) {
      const std::uint64_t level1_word = bits.level1[level1];
      if (level1_word == 0) {
        continue;
      }
      const std::size_t word =
          level1 * 64 + static_cast<std::size_t>(std::countr_zero(level1_word));
      if (word >= bits.level0.size() || bits.level0[word] == 0) {
        continue;
      }
      return word * 64 + static_cast<std::size_t>(std::countr_zero(bits.level0[word]));
    }
    return std::nullopt;
  }

  for (std::size_t level1 = bits.level1.size(); level1-- > 0;) {
    const std::uint64_t level1_word = bits.level1[level1];
    if (level1_word == 0) {
      continue;
    }
    const std::size_t word =
        level1 * 64 + static_cast<std::size_t>(63 - std::countl_zero(level1_word));
    if (word >= bits.level0.size() || bits.level0[word] == 0) {
      continue;
    }
    return word * 64 + static_cast<std::size_t>(63 - std::countl_zero(bits.level0[word]));
  }
  return std::nullopt;
}

std::optional<std::size_t> PooledOrderBook::next_worse_index(Side side, std::size_t index) const {
  const OccupancyBitset& bits = occupancy_for(side);
  const std::size_t width = ladder_for(side).size();
  if (side == Side::Sell) {
    std::size_t cursor = index + 1;
    while (cursor < width) {
      const std::size_t word = cursor / 64;
      const std::uint64_t masked =
          bits.level0[word] & (~std::uint64_t{0} << (cursor % 64));
      if (masked != 0) {
        const std::size_t found =
            word * 64 + static_cast<std::size_t>(std::countr_zero(masked));
        if (found < width) {
          return found;
        }
        return std::nullopt;
      }
      cursor = (word + 1) * 64;
    }
    return std::nullopt;
  }

  if (index == 0) {
    return std::nullopt;
  }
  std::size_t cursor = index;
  while (cursor > 0) {
    --cursor;
    const std::size_t word = cursor / 64;
    const std::uint64_t bit = std::uint64_t{1} << (cursor % 64);
    if ((bits.level0[word] & bit) != 0) {
      return cursor;
    }
  }
  return std::nullopt;
}

std::uint64_t PooledOrderBook::occupied_level_count(Side side) const {
  std::uint64_t count = 0;
  for (const std::uint64_t word : occupancy_for(side).level0) {
    count += static_cast<std::uint64_t>(std::popcount(word));
  }
  return count;
}

Quantity PooledOrderBook::crossing_quantity(Side side, Price price) const {
  Quantity crossing = 0;
  const Side opposite = side == Side::Buy ? Side::Sell : Side::Buy;
  std::optional<std::size_t> index = best_index(opposite);
  while (index.has_value()) {
    const Price level_price = price_at(*index);
    const bool crosses = side == Side::Buy ? level_price <= price : level_price >= price;
    if (!crosses) {
      break;
    }
    crossing += ladder_for(opposite)[*index].total;
    index = next_worse_index(opposite, *index);
  }
  return crossing;
}

Quantity PooledOrderBook::fillable_quantity(Side side, Price price, bool has_participant,
                                            std::uint64_t participant_id) const {
  Quantity fillable = 0;
  const Side opposite = side == Side::Buy ? Side::Sell : Side::Buy;
  std::optional<std::size_t> index = best_index(opposite);
  while (index.has_value()) {
    const Price level_price = price_at(*index);
    const bool crosses = side == Side::Buy ? level_price <= price : level_price >= price;
    if (!crosses) {
      break;
    }
    std::uint32_t slot = ladder_for(opposite)[*index].head;
    while (slot != kEmptyLink) {
      const Order& maker = resting_slots_[slot].order;
      const bool blocked = has_participant && maker.has_participant &&
                           maker.participant_id == participant_id;
      if (!blocked) {
        fillable += maker.remaining;
      }
      slot = resting_slots_[slot].next;
    }
    index = next_worse_index(opposite, *index);
  }
  return fillable;
}

bool PooledOrderBook::same_participant(const Order& taker, const Order& maker) const {
  return taker.has_participant && maker.has_participant &&
         taker.participant_id == maker.participant_id;
}

void PooledOrderBook::cancel_maker_self_trade(std::uint32_t maker_slot, std::vector<Event>& events) {
  Order& maker = resting_slots_[maker_slot].order;
  const Quantity cancelled_qty = maker.remaining + maker.hidden;
  const OrderId maker_id = maker.id;
  unlink(maker_slot);
  maker.cancelled += cancelled_qty;
  maker.remaining = 0;
  maker.hidden = 0;
  free_resting_slot(maker_slot);
  events.push_back(Cancelled{maker_id, cancelled_qty});
}

void PooledOrderBook::match(Order& taker, std::vector<Event>& events) {
  while (taker.remaining > 0) {
    const Side opposite = taker.side == Side::Buy ? Side::Sell : Side::Buy;
    const std::optional<std::size_t> index = best_index(opposite);
    if (!index.has_value()) {
      break;
    }
    const Price maker_price = price_at(*index);
    const bool price_crosses =
        taker.side == Side::Buy ? maker_price <= taker.price : maker_price >= taker.price;
    if (!price_crosses) {
      break;
    }

    Level& level = ladder_for(opposite)[*index];
    const std::uint32_t maker_slot = level.head;
    Order& maker = resting_slots_[maker_slot].order;
    if (same_participant(taker, maker)) {
      cancel_maker_self_trade(maker_slot, events);
      continue;
    }
    const Quantity traded = std::min(taker.remaining, maker.remaining);
    if (traded == 0) {
      break;
    }

    maker.remaining -= traded;
    maker.filled += traded;
    taker.remaining -= traded;
    taker.filled += traded;
    level.total -= traded;

    events.push_back(Trade{maker.id, taker.id, taker.side, maker.price, traded, maker.remaining,
                           taker.remaining});
    note_trade(maker.price);

    if (maker.remaining == 0) {
      if (maker.iceberg && maker.hidden > 0) {
        unlink(maker_slot);
        const Quantity replenished = std::min(maker.peak_display, maker.hidden);
        maker.hidden -= replenished;
        maker.remaining = replenished;
        link_tail(maker_slot);
      } else {
        unlink(maker_slot);
        free_resting_slot(maker_slot);
      }
    }
  }
}

void PooledOrderBook::match_any(Order& taker, std::vector<Event>& events) {
  const Price saved = taker.price;
  taker.price = taker.side == Side::Buy ? std::numeric_limits<Price>::max() : 1;
  match(taker, events);
  taker.price = saved;
}

void PooledOrderBook::rest(const Order& order) {
  const std::uint32_t slot = take_resting_slot();
  resting_slots_[slot].order = order;
  link_tail(slot);
  mark_resting(order.id, slot);
}

void PooledOrderBook::link_tail(std::uint32_t slot) {
  const Order& order = resting_slots_[slot].order;
  if (!price_in_window(order.price)) {
    return;
  }
  const std::size_t index = price_index(order.price);
  Level& level = ladder_for(order.side)[index];
  const bool was_empty = level.head == kEmptyLink;
  resting_slots_[slot].prev = level.tail;
  resting_slots_[slot].next = kEmptyLink;
  if (level.tail == kEmptyLink) {
    level.head = slot;
  } else {
    resting_slots_[level.tail].next = slot;
  }
  level.tail = slot;
  level.total += order.remaining;
  ++level.count;
  if (was_empty) {
    set_level_occupied(order.side, index);
  }
}

void PooledOrderBook::unlink(std::uint32_t slot) {
  const Order& order = resting_slots_[slot].order;
  if (!price_in_window(order.price)) {
    return;
  }
  const std::size_t index = price_index(order.price);
  Level& level = ladder_for(order.side)[index];
  level.total -= order.remaining;
  --level.count;
  const std::uint32_t prev = resting_slots_[slot].prev;
  const std::uint32_t next = resting_slots_[slot].next;
  if (prev == kEmptyLink) {
    level.head = next;
  } else {
    resting_slots_[prev].next = next;
  }
  if (next == kEmptyLink) {
    level.tail = prev;
  } else {
    resting_slots_[next].prev = prev;
  }
  resting_slots_[slot].prev = kEmptyLink;
  resting_slots_[slot].next = kEmptyLink;
  if (level.head == kEmptyLink) {
    level = Level{};
    clear_level_occupied(order.side, index);
  }
}

CommandResult PooledOrderBook::add(OrderId id, Side side, Price price, Quantity qty,
                                   TimeInForce tif) {
  return add_order(id, side, price, qty, tif, false, 0);
}

CommandResult PooledOrderBook::add(OrderId id, Side side, Price price, Quantity qty, TimeInForce tif,
                                   std::uint64_t participant_id) {
  return add_order(id, side, price, qty, tif, true, participant_id);
}

CommandResult PooledOrderBook::add_order(OrderId id, Side side, Price price, Quantity qty,
                                         TimeInForce tif, bool has_participant,
                                         std::uint64_t participant_id) {
  const std::uint64_t sequence = next_sequence_;
  ++next_sequence_;

  if (qty == 0) {
    return RejectedResult(sequence, id, RejectReason::InvalidQuantity);
  }
  if (price <= 0) {
    return RejectedResult(sequence, id, RejectReason::InvalidPrice);
  }
  if (id_accepted(id)) {
    return RejectedResult(sequence, id, RejectReason::DuplicateOrderId);
  }
  if (tif != TimeInForce::Gtc && tif != TimeInForce::Ioc && tif != TimeInForce::Fok &&
      tif != TimeInForce::PostOnly) {
    return RejectedResult(sequence, id, RejectReason::InvalidTimeInForce);
  }
  if (auction_open_ && tif != TimeInForce::Gtc) {
    return RejectedResult(sequence, id, RejectReason::InvalidTimeInForce);
  }

  if (tif == TimeInForce::Fok &&
      fillable_quantity(side, price, has_participant, participant_id) < qty) {
    return RejectedResult(sequence, id, RejectReason::FokInsufficientLiquidity);
  }

  if (tif == TimeInForce::PostOnly) {
    const Side opposite = side == Side::Buy ? Side::Sell : Side::Buy;
    const std::optional<std::size_t> best = best_index(opposite);
    const bool would_trade =
        best.has_value() &&
        (side == Side::Buy ? price >= price_at(*best) : price <= price_at(*best));
    if (would_trade) {
      return RejectedResult(sequence, id, RejectReason::PostOnlyWouldCross);
    }
  }

  if (const std::optional<RejectReason> reason = risk_reject(price, qty)) {
    return RejectedResult(sequence, id, *reason);
  }

  if (!price_in_window(price)) {
    return RejectedResult(sequence, id, RejectReason::PriceOutsideWindow);
  }

  const Quantity filled = auction_open_ ? 0 : std::min(qty, crossing_quantity(side, price));
  const bool would_rest =
      auction_open_ || ((tif == TimeInForce::Gtc || tif == TimeInForce::PostOnly) && filled < qty);
  if (!has_free_accepted() || (would_rest && !has_free_resting())) {
    return RejectedResult(sequence, id, RejectReason::CapacityExhausted);
  }

  accept_id(id);
  std::vector<Event> events;
  events.push_back(Accepted{id, side, price, qty, tif});
  Order taker{id, side, price, qty, qty, 0, 0};
  taker.has_participant = has_participant;
  taker.participant_id = participant_id;
  if (auction_open_) {
    rest(taker);
    return CommandResult{sequence, std::move(events)};
  }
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
  release_armed_stops(events);
  return CommandResult{sequence, std::move(events)};
}

CommandResult PooledOrderBook::add_iceberg(OrderId id, Side side, Price price, Quantity display_qty,
                                          Quantity total_qty, TimeInForce tif) {
  return add_iceberg_order(id, side, price, display_qty, total_qty, tif, false, 0);
}

CommandResult PooledOrderBook::add_iceberg(OrderId id, Side side, Price price, Quantity display_qty,
                                          Quantity total_qty, TimeInForce tif,
                                          std::uint64_t participant_id) {
  return add_iceberg_order(id, side, price, display_qty, total_qty, tif, true, participant_id);
}

CommandResult PooledOrderBook::add_iceberg_order(OrderId id, Side side, Price price,
                                                Quantity display_qty, Quantity total_qty,
                                                TimeInForce tif, bool has_participant,
                                                std::uint64_t participant_id) {
  const std::uint64_t sequence = next_sequence_;
  ++next_sequence_;

  if (display_qty == 0 || total_qty == 0 || display_qty > total_qty) {
    return RejectedResult(sequence, id, RejectReason::InvalidQuantity);
  }
  if (price <= 0) {
    return RejectedResult(sequence, id, RejectReason::InvalidPrice);
  }
  if (id_accepted(id)) {
    return RejectedResult(sequence, id, RejectReason::DuplicateOrderId);
  }
  if (tif != TimeInForce::Gtc && tif != TimeInForce::Ioc && tif != TimeInForce::Fok &&
      tif != TimeInForce::PostOnly) {
    return RejectedResult(sequence, id, RejectReason::InvalidTimeInForce);
  }
  if (auction_open_ && tif != TimeInForce::Gtc) {
    return RejectedResult(sequence, id, RejectReason::InvalidTimeInForce);
  }

  if (tif == TimeInForce::Fok &&
      fillable_quantity(side, price, has_participant, participant_id) < total_qty) {
    return RejectedResult(sequence, id, RejectReason::FokInsufficientLiquidity);
  }

  if (tif == TimeInForce::PostOnly) {
    const Side opposite = side == Side::Buy ? Side::Sell : Side::Buy;
    const std::optional<std::size_t> best = best_index(opposite);
    const bool would_trade =
        best.has_value() &&
        (side == Side::Buy ? price >= price_at(*best) : price <= price_at(*best));
    if (would_trade) {
      return RejectedResult(sequence, id, RejectReason::PostOnlyWouldCross);
    }
  }

  if (const std::optional<RejectReason> reason = risk_reject(price, total_qty)) {
    return RejectedResult(sequence, id, *reason);
  }

  if (!price_in_window(price)) {
    return RejectedResult(sequence, id, RejectReason::PriceOutsideWindow);
  }

  const Quantity filled = auction_open_ ? 0 : std::min(total_qty, crossing_quantity(side, price));
  const bool would_rest = auction_open_ || ((tif == TimeInForce::Gtc || tif == TimeInForce::PostOnly) &&
                                            filled < total_qty);
  if (!has_free_accepted() || (would_rest && !has_free_resting())) {
    return RejectedResult(sequence, id, RejectReason::CapacityExhausted);
  }

  accept_id(id);
  std::vector<Event> events;
  events.push_back(Accepted{id, side, price, total_qty, tif});
  Order taker{id, side, price, total_qty, total_qty, 0, 0};
  taker.has_participant = has_participant;
  taker.participant_id = participant_id;
  if (auction_open_) {
    Order resting = taker;
    resting.iceberg = true;
    resting.peak_display = display_qty;
    resting.original = total_qty;
    if (total_qty > display_qty) {
      resting.remaining = display_qty;
      resting.hidden = total_qty - display_qty;
    }
    rest(resting);
    return CommandResult{sequence, std::move(events)};
  }
  match(taker, events);
  if (tif == TimeInForce::Ioc) {
    if (taker.remaining > 0) {
      events.push_back(Cancelled{id, taker.remaining});
      taker.cancelled = taker.remaining;
      taker.remaining = 0;
    }
  } else if (tif != TimeInForce::Fok && taker.remaining > 0) {
    Order resting = taker;
    resting.iceberg = true;
    resting.peak_display = display_qty;
    resting.original = total_qty;
    if (taker.remaining > display_qty) {
      resting.remaining = display_qty;
      resting.hidden = taker.remaining - display_qty;
    } else {
      resting.remaining = taker.remaining;
      resting.hidden = 0;
    }
    rest(resting);
  }
  release_armed_stops(events);
  return CommandResult{sequence, std::move(events)};
}

CommandResult PooledOrderBook::add_stop(OrderId id, Side side, Price stop_price, Quantity qty) {
  const CommandResult armed = add_stop_limit(id, side, stop_price, stop_price, qty, TimeInForce::Gtc);
  if (!armed_stops_.empty() && armed_stops_.back().id == id) {
    armed_stops_.back().stop_limit = false;
  }
  return armed;
}

CommandResult PooledOrderBook::add_stop(OrderId id, Side side, Price stop_price, Quantity qty,
                                        std::uint64_t participant_id) {
  const CommandResult armed =
      add_stop_limit(id, side, stop_price, stop_price, qty, TimeInForce::Gtc, participant_id);
  if (!armed_stops_.empty() && armed_stops_.back().id == id) {
    armed_stops_.back().stop_limit = false;
  }
  return armed;
}

CommandResult PooledOrderBook::add_stop_limit(OrderId id, Side side, Price stop_price,
                                              Price limit_price, Quantity qty, TimeInForce tif) {
  return add_stop_limit_order(id, side, stop_price, limit_price, qty, tif, false, 0);
}

CommandResult PooledOrderBook::add_stop_limit(OrderId id, Side side, Price stop_price,
                                              Price limit_price, Quantity qty, TimeInForce tif,
                                              std::uint64_t participant_id) {
  return add_stop_limit_order(id, side, stop_price, limit_price, qty, tif, true, participant_id);
}

CommandResult PooledOrderBook::add_stop_limit_order(OrderId id, Side side, Price stop_price,
                                                    Price limit_price, Quantity qty, TimeInForce tif,
                                                    bool has_participant,
                                                    std::uint64_t participant_id) {
  const std::uint64_t sequence = next_sequence_;
  ++next_sequence_;

  if (qty == 0) {
    return RejectedResult(sequence, id, RejectReason::InvalidQuantity);
  }
  if (stop_price <= 0 || limit_price <= 0) {
    return RejectedResult(sequence, id, RejectReason::InvalidPrice);
  }
  if (id_accepted(id)) {
    return RejectedResult(sequence, id, RejectReason::DuplicateOrderId);
  }
  if (tif != TimeInForce::Gtc && tif != TimeInForce::Ioc && tif != TimeInForce::Fok &&
      tif != TimeInForce::PostOnly) {
    return RejectedResult(sequence, id, RejectReason::InvalidTimeInForce);
  }
  if (const std::optional<RejectReason> reason = risk_reject(limit_price, qty)) {
    return RejectedResult(sequence, id, *reason);
  }
  if (!price_in_window(stop_price) || !price_in_window(limit_price)) {
    return RejectedResult(sequence, id, RejectReason::PriceOutsideWindow);
  }
  if (!has_free_accepted()) {
    return RejectedResult(sequence, id, RejectReason::CapacityExhausted);
  }

  accept_id(id);
  armed_stops_.push_back(ArmedStop{id, side, stop_price, limit_price, qty, tif, true, next_arrival_++,
                                   has_participant, participant_id});
  return CommandResult{sequence, {Accepted{id, side, stop_price, qty, tif}}};
}

CommandResult PooledOrderBook::cancel(OrderId id) {
  const std::uint64_t sequence = next_sequence_;
  ++next_sequence_;

  for (std::size_t index = 0; index < armed_stops_.size(); ++index) {
    if (armed_stops_[index].id == id) {
      const Quantity cancelled_qty = armed_stops_[index].qty;
      armed_stops_.erase(armed_stops_.begin() + static_cast<std::ptrdiff_t>(index));
      return CommandResult{sequence, {Cancelled{id, cancelled_qty}}};
    }
  }

  const std::optional<std::uint32_t> found = find_resting_slot(id);
  if (!found.has_value()) {
    return RejectedResult(sequence, id, RejectReason::UnknownOrderId);
  }

  const std::uint32_t slot = *found;
  Order& order = resting_slots_[slot].order;
  const Quantity cancelled_qty = order.remaining + order.hidden;
  unlink(slot);
  order.cancelled += cancelled_qty;
  order.remaining = 0;
  order.hidden = 0;
  free_resting_slot(slot);
  return CommandResult{sequence, {Cancelled{id, cancelled_qty}}};
}

CommandResult PooledOrderBook::modify(OrderId id, Price new_price, Quantity new_qty) {
  const std::uint64_t sequence = next_sequence_;
  ++next_sequence_;
  if (new_qty == 0) {
    return RejectedResult(sequence, id, RejectReason::InvalidQuantity);
  }
  if (new_price <= 0) {
    return RejectedResult(sequence, id, RejectReason::InvalidPrice);
  }
  const std::optional<std::uint32_t> found = find_resting_slot(id);
  if (!found.has_value()) {
    return RejectedResult(sequence, id, RejectReason::UnknownOrderId);
  }
  if (const std::optional<RejectReason> reason = risk_reject(new_price, new_qty)) {
    return RejectedResult(sequence, id, *reason);
  }
  if (!price_in_window(new_price)) {
    return RejectedResult(sequence, id, RejectReason::PriceOutsideWindow);
  }

  const std::uint32_t slot = *found;
  Order& resting = resting_slots_[slot].order;
  const Price old_price = resting.price;
  const Quantity old_remaining = resting.remaining;
  const bool keeps_place = new_price == old_price && new_qty <= old_remaining;

  if (keeps_place) {
    if (new_qty < old_remaining) {
      const Quantity difference = old_remaining - new_qty;
      resting.cancelled += difference;
      resting.remaining = new_qty;
      if (price_in_window(old_price)) {
        Level& level = ladder_for(resting.side)[price_index(old_price)];
        level.total -= difference;
      }
    }
    return CommandResult{sequence, {Modified{id, old_price, new_price, old_remaining, new_qty, true}}};
  }

  const Side opposite = resting.side == Side::Buy ? Side::Sell : Side::Buy;
  const std::optional<std::size_t> best = best_index(opposite);
  const bool would_trade =
      new_price != old_price && best.has_value() &&
      (resting.side == Side::Buy ? new_price >= price_at(*best) : new_price <= price_at(*best));

  Order amended = resting;
  unlink(slot);

  if (new_qty > old_remaining) {
    amended.original += new_qty - old_remaining;
  } else if (new_qty < old_remaining) {
    amended.cancelled += old_remaining - new_qty;
  }
  amended.remaining = new_qty;
  amended.price = new_price;

  std::vector<Event> events;
  events.push_back(Modified{id, old_price, new_price, old_remaining, new_qty, false});
  if (would_trade && !auction_open_) {
    match(amended, events);
  }
  if (amended.remaining > 0) {
    resting_slots_[slot].order = amended;
    link_tail(slot);
  } else {
    free_resting_slot(slot);
  }
  release_armed_stops(events);
  return CommandResult{sequence, std::move(events)};
}

CommandResult PooledOrderBook::start_auction(AuctionKind kind, Price reference_price) {
  const std::uint64_t sequence = next_sequence_;
  ++next_sequence_;
  if (reference_price <= 0) {
    return RejectedResult(sequence, 0, RejectReason::InvalidPrice);
  }
  if (auction_open_) {
    return RejectedResult(sequence, 0, RejectReason::AuctionAlreadyOpen);
  }
  auction_open_ = true;
  auction_kind_ = kind;
  auction_reference_ = reference_price;
  return CommandResult{sequence, {}};
}

CommandResult PooledOrderBook::set_risk_limits(Quantity max_quantity, std::uint64_t max_notional,
                                               std::uint64_t price_collar) {
  const std::uint64_t sequence = next_sequence_;
  ++next_sequence_;
  max_quantity_ = max_quantity;
  max_notional_ = max_notional;
  price_collar_ = price_collar;
  return CommandResult{sequence, {}};
}

CommandResult PooledOrderBook::uncross() {
  const std::uint64_t sequence = next_sequence_;
  ++next_sequence_;
  if (!auction_open_) {
    return RejectedResult(sequence, 0, RejectReason::NoAuctionOpen);
  }

  bool found = false;
  Price chosen = min_price_;
  Quantity best_executable = 0;
  Price best_distance = 0;
  for (Price candidate = min_price_; candidate <= max_price_; ++candidate) {
    Quantity buy_qty = 0;
    Quantity sell_qty = 0;
    for (const RestingSlot& slot : resting_slots_) {
      if (!slot.occupied) {
        continue;
      }
      const Order& order = slot.order;
      if (order.side == Side::Buy && order.price >= candidate) {
        buy_qty += auction_quantity(order);
      } else if (order.side == Side::Sell && order.price <= candidate) {
        sell_qty += auction_quantity(order);
      }
    }
    const Quantity executable = std::min(buy_qty, sell_qty);
    if (executable == 0) {
      continue;
    }
    const Price distance = candidate >= auction_reference_ ? candidate - auction_reference_
                                                           : auction_reference_ - candidate;
    const bool better =
        !found || executable > best_executable ||
        (executable == best_executable &&
         (distance < best_distance || (distance == best_distance && candidate > chosen)));
    if (better) {
      found = true;
      chosen = candidate;
      best_executable = executable;
      best_distance = distance;
    }
  }

  std::vector<Event> events;
  if (found) {
    std::vector<std::uint32_t> buys;
    std::vector<std::uint32_t> sells;
    collect_auction_slots(Side::Buy, buys);
    collect_auction_slots(Side::Sell, sells);
    std::vector<Quantity> buy_left(buys.size(), 0);
    std::vector<Quantity> sell_left(sells.size(), 0);
    for (std::size_t i = 0; i < buys.size(); ++i) {
      const Order& order = resting_slots_[buys[i]].order;
      buy_left[i] = order.price >= chosen ? auction_quantity(order) : 0;
    }
    for (std::size_t i = 0; i < sells.size(); ++i) {
      const Order& order = resting_slots_[sells[i]].order;
      sell_left[i] = order.price <= chosen ? auction_quantity(order) : 0;
    }

    for (std::size_t bi = 0; bi < buys.size(); ++bi) {
      if (buy_left[bi] == 0) {
        continue;
      }
      const Order& buy = resting_slots_[buys[bi]].order;
      for (std::size_t si = 0; si < sells.size() && buy_left[bi] > 0; ++si) {
        if (sell_left[si] == 0) {
          continue;
        }
        const Order& sell = resting_slots_[sells[si]].order;
        if (same_participant(buy, sell)) {
          continue;
        }
        const Quantity traded = std::min(buy_left[bi], sell_left[si]);
        buy_left[bi] -= traded;
        sell_left[si] -= traded;
        events.push_back(Trade{sell.id, buy.id, Side::Buy, chosen, traded, sell_left[si],
                               buy_left[bi]});
        note_trade(chosen);
      }
    }

    for (std::size_t i = 0; i < buys.size(); ++i) {
      const Order& order = resting_slots_[buys[i]].order;
      if (order.price >= chosen) {
        apply_auction_leftover(buys[i], buy_left[i]);
      }
    }
    for (std::size_t i = 0; i < sells.size(); ++i) {
      if (!resting_slots_[sells[i]].occupied) {
        continue;
      }
      const Order& order = resting_slots_[sells[i]].order;
      if (order.price <= chosen) {
        apply_auction_leftover(sells[i], sell_left[i]);
      }
    }
  }

  auction_open_ = false;
  return CommandResult{sequence, std::move(events)};
}

std::optional<PooledOrderBook::Quote> PooledOrderBook::best_bid() const {
  const std::optional<std::size_t> index = best_index(Side::Buy);
  if (!index.has_value()) {
    return std::nullopt;
  }
  const Level& level = bid_ladder_[*index];
  return Quote{price_at(*index), level.total, level.count};
}

std::optional<PooledOrderBook::Quote> PooledOrderBook::best_ask() const {
  const std::optional<std::size_t> index = best_index(Side::Sell);
  if (!index.has_value()) {
    return std::nullopt;
  }
  const Level& level = ask_ladder_[*index];
  return Quote{price_at(*index), level.total, level.count};
}

std::optional<Price> PooledOrderBook::spread() const {
  const std::optional<Quote> bid = best_bid();
  const std::optional<Quote> ask = best_ask();
  if (!bid.has_value() || !ask.has_value()) {
    return std::nullopt;
  }
  return ask->price - bid->price;
}

std::uint64_t PooledOrderBook::bid_level_count() const { return occupied_level_count(Side::Buy); }

std::uint64_t PooledOrderBook::ask_level_count() const { return occupied_level_count(Side::Sell); }

std::vector<PooledOrderBook::Quote> PooledOrderBook::depth(Side side, std::uint64_t max_levels) const {
  std::vector<Quote> levels;
  if (max_levels == 0) {
    return levels;
  }
  std::optional<std::size_t> index = best_index(side);
  while (index.has_value() && levels.size() < max_levels) {
    const Level& level = ladder_for(side)[*index];
    levels.push_back(Quote{price_at(*index), level.total, level.count});
    index = next_worse_index(side, *index);
  }
  return levels;
}

PooledOrderBook::LevelView PooledOrderBook::level_at(Side side, Price price) const {
  if (!price_in_window(price)) {
    return LevelView{};
  }
  const Level& level = ladder_for(side)[price_index(price)];
  if (level.head == kEmptyLink) {
    return LevelView{};
  }

  LevelView view;
  view.total = level.total;
  view.count = level.count;
  std::uint32_t slot = level.head;
  while (slot != kEmptyLink) {
    const Order& order = resting_slots_[slot].order;
    view.orders.push_back(
        OrderView{order.id, order.original, order.remaining, order.filled, order.cancelled});
    slot = resting_slots_[slot].next;
  }
  return view;
}

std::optional<PooledOrderBook::OrderDetail> PooledOrderBook::find_order(OrderId id) const {
  const std::optional<std::uint32_t> found = find_resting_slot(id);
  if (!found.has_value()) {
    return std::nullopt;
  }
  const Order& order = resting_slots_[*found].order;
  return OrderDetail{order.side, order.price, order.original, order.remaining, order.filled};
}

void PooledOrderBook::release_armed_stops(std::vector<Event>& events) {
  bool progressed = true;
  while (progressed) {
    progressed = false;
    std::size_t chosen = armed_stops_.size();
    for (std::size_t index = 0; index < armed_stops_.size(); ++index) {
      const ArmedStop& stop = armed_stops_[index];
      bool hit = false;
      for (const Event& event : events) {
        const auto* trade = std::get_if<Trade>(&event);
        if (trade == nullptr) {
          continue;
        }
        if (stop.side == Side::Buy && trade->price >= stop.stop_price) {
          hit = true;
        }
        if (stop.side == Side::Sell && trade->price <= stop.stop_price) {
          hit = true;
        }
      }
      if (!hit) {
        continue;
      }
      if (chosen == armed_stops_.size() || stop.arrival < armed_stops_[chosen].arrival) {
        chosen = index;
      }
    }
    if (chosen == armed_stops_.size()) {
      return;
    }
    enter_triggered_stop(chosen, events);
    progressed = true;
  }
}

void PooledOrderBook::enter_triggered_stop(std::size_t index, std::vector<Event>& events) {
  const ArmedStop stop = armed_stops_[index];
  armed_stops_.erase(armed_stops_.begin() + static_cast<std::ptrdiff_t>(index));
  ++next_sequence_;

  const Price entry_price = stop.stop_limit ? stop.limit_price : stop.stop_price;
  if (const std::optional<RejectReason> reason = risk_reject(entry_price, stop.qty)) {
    events.push_back(Rejected{stop.id, *reason});
    return;
  }
  events.push_back(Accepted{stop.id, stop.side, entry_price, stop.qty, stop.tif});
  Order taker{stop.id, stop.side, entry_price, stop.qty, stop.qty, 0, 0};
  taker.has_participant = stop.has_participant;
  taker.participant_id = stop.participant_id;

  if (!stop.stop_limit) {
    match_any(taker, events);
    if (taker.remaining > 0) {
      events.push_back(Cancelled{stop.id, taker.remaining});
    }
    return;
  }

  if (stop.tif == TimeInForce::Fok &&
      fillable_quantity(stop.side, stop.limit_price, stop.has_participant, stop.participant_id) <
          stop.qty) {
    events.push_back(Rejected{stop.id, RejectReason::FokInsufficientLiquidity});
    return;
  }
  if (stop.tif == TimeInForce::PostOnly) {
    const Side opposite = stop.side == Side::Buy ? Side::Sell : Side::Buy;
    const std::optional<std::size_t> best = best_index(opposite);
    const bool would_trade =
        best.has_value() && (stop.side == Side::Buy ? stop.limit_price >= price_at(*best)
                                                    : stop.limit_price <= price_at(*best));
    if (would_trade) {
      events.push_back(Rejected{stop.id, RejectReason::PostOnlyWouldCross});
      return;
    }
  }

  match(taker, events);
  if (stop.tif == TimeInForce::Ioc) {
    if (taker.remaining > 0) {
      events.push_back(Cancelled{stop.id, taker.remaining});
    }
    return;
  }
  if (stop.tif != TimeInForce::Fok && taker.remaining > 0 && has_free_resting()) {
    rest(taker);
  }
}

std::optional<RejectReason> PooledOrderBook::risk_reject(Price price, Quantity qty) const {
  if (max_quantity_ != 0 && qty > max_quantity_) {
    return RejectReason::MaxQuantityExceeded;
  }
  if (max_notional_ != 0) {
    const std::uint64_t unit_price = static_cast<std::uint64_t>(price);
    if (price <= 0 || qty > std::numeric_limits<std::uint64_t>::max() / unit_price ||
        unit_price * qty > max_notional_) {
      return RejectReason::MaxNotionalExceeded;
    }
  }
  if (price_collar_ != 0 && has_last_trade_) {
    const Price distance =
        price >= last_trade_price_ ? price - last_trade_price_ : last_trade_price_ - price;
    if (static_cast<std::uint64_t>(distance) > price_collar_) {
      return RejectReason::PriceOutsideCollar;
    }
  }
  return std::nullopt;
}

void PooledOrderBook::note_trade(Price price) {
  has_last_trade_ = true;
  last_trade_price_ = price;
}

Quantity PooledOrderBook::auction_quantity(const Order& order) const {
  return order.remaining + order.hidden;
}

void PooledOrderBook::collect_auction_slots(Side side, std::vector<std::uint32_t>& slots) const {
  slots.clear();
  std::optional<std::size_t> index = best_index(side);
  while (index.has_value()) {
    std::uint32_t slot = ladder_for(side)[*index].head;
    while (slot != kEmptyLink) {
      slots.push_back(slot);
      slot = resting_slots_[slot].next;
    }
    index = next_worse_index(side, *index);
  }
}

void PooledOrderBook::apply_auction_leftover(std::uint32_t slot, Quantity leftover) {
  if (!resting_slots_[slot].occupied) {
    return;
  }
  Order& order = resting_slots_[slot].order;
  const Quantity before = auction_quantity(order);
  if (leftover >= before) {
    return;
  }
  order.filled += before - leftover;
  if (leftover == 0) {
    unlink(slot);
    order.remaining = 0;
    order.hidden = 0;
    free_resting_slot(slot);
    return;
  }

  const Quantity old_display = order.remaining;
  Quantity new_display = leftover;
  Quantity new_hidden = 0;
  if (order.iceberg) {
    new_display = std::min(order.peak_display, leftover);
    new_hidden = leftover - new_display;
  }
  if (price_in_window(order.price)) {
    Level& level = ladder_for(order.side)[price_index(order.price)];
    level.total -= old_display;
    level.total += new_display;
  }
  order.remaining = new_display;
  order.hidden = new_hidden;
}

std::uint64_t PooledOrderBook::total_resting_orders() const {
  std::uint64_t resting = 0;
  for (const RestingSlot& slot : resting_slots_) {
    if (slot.occupied) {
      ++resting;
    }
  }
  return resting;
}

}  // namespace lob
