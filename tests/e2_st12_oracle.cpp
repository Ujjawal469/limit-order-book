#include "lob/order_book.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdlib>
#include <new>
#include <optional>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace {

constexpr std::size_t kMaxRecords = 256;

struct AllocRecord {
  void* ptr{nullptr};
  std::size_t size{0};
  bool freed{false};
};

AllocRecord g_records[kMaxRecords];
std::size_t g_record_count = 0;
std::size_t g_overflow = 0;
bool g_measuring = false;

void* TrackNew(std::size_t size) {
  if (size == 0) {
    size = 1;
  }
  void* ptr = std::malloc(size);
  if (ptr == nullptr) {
    throw std::bad_alloc();
  }
  if (g_measuring) {
    if (g_record_count < kMaxRecords) {
      g_records[g_record_count++] = AllocRecord{ptr, size, false};
    } else {
      ++g_overflow;
    }
  }
  return ptr;
}

void* TrackNewNoThrow(std::size_t size) noexcept {
  if (size == 0) {
    size = 1;
  }
  void* ptr = std::malloc(size);
  if (ptr != nullptr && g_measuring) {
    if (g_record_count < kMaxRecords) {
      g_records[g_record_count++] = AllocRecord{ptr, size, false};
    } else {
      ++g_overflow;
    }
  }
  return ptr;
}

void TrackDelete(void* ptr) noexcept {
  if (ptr == nullptr) {
    return;
  }
  if (g_measuring) {
    for (std::size_t index = 0; index < g_record_count; ++index) {
      if (g_records[index].ptr == ptr && !g_records[index].freed) {
        g_records[index].freed = true;
        break;
      }
    }
  }
  std::free(ptr);
}

void StartMeasure() {
  g_record_count = 0;
  g_overflow = 0;
  g_measuring = true;
}

void StopMeasure() { g_measuring = false; }

bool IsEventBufferSize(std::size_t size) {
  return size >= sizeof(lob::Event) && size % sizeof(lob::Event) == 0;
}

std::size_t BookStorageAllocations(const lob::CommandResult& result) {
  void* live = nullptr;
  if (result.events.capacity() > 0) {
    live = static_cast<void*>(const_cast<lob::Event*>(result.events.data()));
  }
  bool event_buffer[kMaxRecords]{};
  if (live != nullptr) {
    for (std::size_t index = 0; index < g_record_count; ++index) {
      if (g_records[index].ptr == live) {
        event_buffer[index] = true;
      }
    }
  }
  bool changed = true;
  while (changed) {
    changed = false;
    for (std::size_t freed = 0; freed < g_record_count; ++freed) {
      if (event_buffer[freed] || !g_records[freed].freed ||
          !IsEventBufferSize(g_records[freed].size)) {
        continue;
      }
      for (std::size_t later = freed + 1; later < g_record_count; ++later) {
        if (!event_buffer[later] || !IsEventBufferSize(g_records[later].size)) {
          continue;
        }
        if (g_records[freed].size < g_records[later].size) {
          event_buffer[freed] = true;
          changed = true;
          break;
        }
      }
    }
  }
  std::size_t count = g_overflow;
  for (std::size_t index = 0; index < g_record_count; ++index) {
    if (!event_buffer[index]) {
      ++count;
    }
  }
  return count;
}

template <typename Book>
concept HasCheckInvariants = requires(const Book& book) { book.check_invariants(); };

static_assert(!HasCheckInvariants<lob::PooledOrderBook>);
static_assert(std::is_same_v<decltype(&lob::PooledOrderBook::create),
                             std::optional<lob::PooledOrderBook> (*)(
                                 std::uint64_t, std::uint64_t, lob::Price, lob::Price,
                                 lob::PooledOrderBook::LadderKind)>);

void ExpectSameEvents(const lob::CommandResult& left, const lob::CommandResult& right) {
  EXPECT_EQ(left.sequence, right.sequence);
  ASSERT_EQ(left.events.size(), right.events.size());
  for (std::size_t index = 0; index < left.events.size(); ++index) {
    const lob::Event& a = left.events[index];
    const lob::Event& b = right.events[index];
    ASSERT_EQ(a.index(), b.index());
    if (const auto* accepted = std::get_if<lob::Accepted>(&a)) {
      const auto* other = std::get_if<lob::Accepted>(&b);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(accepted->order_id, other->order_id);
      EXPECT_EQ(accepted->side, other->side);
      EXPECT_EQ(accepted->price, other->price);
      EXPECT_EQ(accepted->qty, other->qty);
      EXPECT_EQ(accepted->time_in_force, other->time_in_force);
    } else if (const auto* rejected = std::get_if<lob::Rejected>(&a)) {
      const auto* other = std::get_if<lob::Rejected>(&b);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(rejected->order_id, other->order_id);
      EXPECT_EQ(rejected->reason, other->reason);
    } else if (const auto* trade = std::get_if<lob::Trade>(&a)) {
      const auto* other = std::get_if<lob::Trade>(&b);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(trade->maker_id, other->maker_id);
      EXPECT_EQ(trade->taker_id, other->taker_id);
      EXPECT_EQ(trade->taker_side, other->taker_side);
      EXPECT_EQ(trade->price, other->price);
      EXPECT_EQ(trade->qty, other->qty);
      EXPECT_EQ(trade->maker_remaining, other->maker_remaining);
      EXPECT_EQ(trade->taker_remaining, other->taker_remaining);
    } else if (const auto* cancelled = std::get_if<lob::Cancelled>(&a)) {
      const auto* other = std::get_if<lob::Cancelled>(&b);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(cancelled->order_id, other->order_id);
      EXPECT_EQ(cancelled->cancelled_qty, other->cancelled_qty);
    } else if (const auto* modified = std::get_if<lob::Modified>(&a)) {
      const auto* other = std::get_if<lob::Modified>(&b);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(modified->order_id, other->order_id);
      EXPECT_EQ(modified->old_price, other->old_price);
      EXPECT_EQ(modified->new_price, other->new_price);
      EXPECT_EQ(modified->old_qty, other->old_qty);
      EXPECT_EQ(modified->new_qty, other->new_qty);
      EXPECT_EQ(modified->priority_preserved, other->priority_preserved);
    } else {
      FAIL() << "unexpected event";
    }
  }
}

void ExpectSameQuote(const std::optional<lob::PooledOrderBook::Quote>& pooled,
                     const std::optional<lob::OrderBook::Quote>& oracle) {
  ASSERT_EQ(pooled.has_value(), oracle.has_value());
  if (!pooled.has_value()) {
    return;
  }
  EXPECT_EQ(pooled->price, oracle->price);
  EXPECT_EQ(pooled->total, oracle->total);
  EXPECT_EQ(pooled->count, oracle->count);
}

void ExpectSamePooledQuote(const std::optional<lob::PooledOrderBook::Quote>& left,
                           const std::optional<lob::PooledOrderBook::Quote>& right) {
  ASSERT_EQ(left.has_value(), right.has_value());
  if (!left.has_value()) {
    return;
  }
  EXPECT_EQ(left->price, right->price);
  EXPECT_EQ(left->total, right->total);
  EXPECT_EQ(left->count, right->count);
}

void ExpectSameFind(const std::optional<lob::PooledOrderBook::OrderDetail>& pooled,
                    const std::optional<lob::OrderBook::OrderDetail>& oracle) {
  ASSERT_EQ(pooled.has_value(), oracle.has_value());
  if (!pooled.has_value()) {
    return;
  }
  EXPECT_EQ(pooled->side, oracle->side);
  EXPECT_EQ(pooled->price, oracle->price);
  EXPECT_EQ(pooled->initial, oracle->initial);
  EXPECT_EQ(pooled->remaining, oracle->remaining);
  EXPECT_EQ(pooled->filled, oracle->filled);
}

void ExpectSamePooledFind(const std::optional<lob::PooledOrderBook::OrderDetail>& left,
                          const std::optional<lob::PooledOrderBook::OrderDetail>& right) {
  ASSERT_EQ(left.has_value(), right.has_value());
  if (!left.has_value()) {
    return;
  }
  EXPECT_EQ(left->side, right->side);
  EXPECT_EQ(left->price, right->price);
  EXPECT_EQ(left->initial, right->initial);
  EXPECT_EQ(left->remaining, right->remaining);
  EXPECT_EQ(left->filled, right->filled);
}

void ExpectSameLevel(const lob::PooledOrderBook::LevelView& pooled,
                     const lob::OrderBook::LevelView& oracle) {
  EXPECT_EQ(pooled.total, oracle.total);
  EXPECT_EQ(pooled.count, oracle.count);
  ASSERT_EQ(pooled.orders.size(), oracle.orders.size());
  for (std::size_t index = 0; index < pooled.orders.size(); ++index) {
    EXPECT_EQ(pooled.orders[index].id, oracle.orders[index].id);
    EXPECT_EQ(pooled.orders[index].original, oracle.orders[index].original);
    EXPECT_EQ(pooled.orders[index].remaining, oracle.orders[index].remaining);
    EXPECT_EQ(pooled.orders[index].filled, oracle.orders[index].filled);
    EXPECT_EQ(pooled.orders[index].cancelled, oracle.orders[index].cancelled);
  }
}

void ExpectSamePooledLevel(const lob::PooledOrderBook::LevelView& left,
                           const lob::PooledOrderBook::LevelView& right) {
  EXPECT_EQ(left.total, right.total);
  EXPECT_EQ(left.count, right.count);
  ASSERT_EQ(left.orders.size(), right.orders.size());
  for (std::size_t index = 0; index < left.orders.size(); ++index) {
    EXPECT_EQ(left.orders[index].id, right.orders[index].id);
    EXPECT_EQ(left.orders[index].original, right.orders[index].original);
    EXPECT_EQ(left.orders[index].remaining, right.orders[index].remaining);
    EXPECT_EQ(left.orders[index].filled, right.orders[index].filled);
    EXPECT_EQ(left.orders[index].cancelled, right.orders[index].cancelled);
  }
}

void ExpectSameDepth(const std::vector<lob::PooledOrderBook::Quote>& pooled,
                     const std::vector<lob::OrderBook::Quote>& oracle) {
  ASSERT_EQ(pooled.size(), oracle.size());
  for (std::size_t index = 0; index < pooled.size(); ++index) {
    EXPECT_EQ(pooled[index].price, oracle[index].price);
    EXPECT_EQ(pooled[index].total, oracle[index].total);
    EXPECT_EQ(pooled[index].count, oracle[index].count);
  }
}

void ExpectSamePooledDepth(const std::vector<lob::PooledOrderBook::Quote>& left,
                           const std::vector<lob::PooledOrderBook::Quote>& right) {
  ASSERT_EQ(left.size(), right.size());
  for (std::size_t index = 0; index < left.size(); ++index) {
    EXPECT_EQ(left[index].price, right[index].price);
    EXPECT_EQ(left[index].total, right[index].total);
    EXPECT_EQ(left[index].count, right[index].count);
  }
}

void ExpectSameQueries(const lob::PooledOrderBook& pooled, const lob::OrderBook& oracle) {
  ExpectSameQuote(pooled.best_bid(), oracle.best_bid());
  ExpectSameQuote(pooled.best_ask(), oracle.best_ask());
  ASSERT_EQ(pooled.spread().has_value(), oracle.spread().has_value());
  if (pooled.spread().has_value()) {
    EXPECT_EQ(*pooled.spread(), *oracle.spread());
  }
  EXPECT_EQ(pooled.bid_level_count(), oracle.bid_level_count());
  EXPECT_EQ(pooled.ask_level_count(), oracle.ask_level_count());
  EXPECT_EQ(pooled.total_resting_orders(), oracle.total_resting_orders());
  for (lob::OrderId id = 0; id <= 7; ++id) {
    ExpectSameFind(pooled.find_order(id), oracle.find_order(id));
  }
  ExpectSameDepth(pooled.depth(lob::Side::Buy, 0), oracle.depth(lob::Side::Buy, 0));
  ExpectSameDepth(pooled.depth(lob::Side::Buy, 2), oracle.depth(lob::Side::Buy, 2));
  ExpectSameDepth(pooled.depth(lob::Side::Buy, 5), oracle.depth(lob::Side::Buy, 5));
  ExpectSameDepth(pooled.depth(lob::Side::Sell, 1), oracle.depth(lob::Side::Sell, 1));
  ExpectSameDepth(pooled.depth(lob::Side::Sell, 5), oracle.depth(lob::Side::Sell, 5));
  for (lob::Price price = 89; price <= 111; ++price) {
    ExpectSameLevel(pooled.level_at(lob::Side::Buy, price), oracle.level_at(lob::Side::Buy, price));
    ExpectSameLevel(pooled.level_at(lob::Side::Sell, price), oracle.level_at(lob::Side::Sell, price));
  }
}

void ExpectSamePooledQueries(const lob::PooledOrderBook& left, const lob::PooledOrderBook& right) {
  ExpectSamePooledQuote(left.best_bid(), right.best_bid());
  ExpectSamePooledQuote(left.best_ask(), right.best_ask());
  ASSERT_EQ(left.spread().has_value(), right.spread().has_value());
  if (left.spread().has_value()) {
    EXPECT_EQ(*left.spread(), *right.spread());
  }
  EXPECT_EQ(left.bid_level_count(), right.bid_level_count());
  EXPECT_EQ(left.ask_level_count(), right.ask_level_count());
  EXPECT_EQ(left.total_resting_orders(), right.total_resting_orders());
  for (lob::OrderId id = 0; id <= 7; ++id) {
    ExpectSamePooledFind(left.find_order(id), right.find_order(id));
  }
  ExpectSamePooledDepth(left.depth(lob::Side::Buy, 2), right.depth(lob::Side::Buy, 2));
  ExpectSamePooledDepth(left.depth(lob::Side::Sell, 2), right.depth(lob::Side::Sell, 2));
  for (lob::Price price = 89; price <= 111; ++price) {
    ExpectSamePooledLevel(left.level_at(lob::Side::Buy, price), right.level_at(lob::Side::Buy, price));
    ExpectSamePooledLevel(left.level_at(lob::Side::Sell, price),
                          right.level_at(lob::Side::Sell, price));
  }
}

void ExpectOnlyRejected(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                        lob::RejectReason reason) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 1u);
  const auto* rejected = std::get_if<lob::Rejected>(&result.events.front());
  ASSERT_NE(rejected, nullptr);
  EXPECT_EQ(rejected->order_id, id);
  EXPECT_EQ(rejected->reason, reason);
}

void ExpectAccepted(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_FALSE(result.events.empty());
  const auto* accepted = std::get_if<lob::Accepted>(&result.events.front());
  ASSERT_NE(accepted, nullptr);
  EXPECT_EQ(accepted->order_id, id);
}

void ExpectQuote(const std::optional<lob::PooledOrderBook::Quote>& quote, lob::Price price,
                 lob::Quantity total, std::uint64_t count) {
  ASSERT_TRUE(quote.has_value());
  EXPECT_EQ(quote->price, price);
  EXPECT_EQ(quote->total, total);
  EXPECT_EQ(quote->count, count);
}

bool IsPooledOnlyReject(const lob::CommandResult& result) {
  if (result.events.size() != 1u) {
    return false;
  }
  const auto* rejected = std::get_if<lob::Rejected>(&result.events.front());
  if (rejected == nullptr) {
    return false;
  }
  return rejected->reason == lob::RejectReason::CapacityExhausted ||
         rejected->reason == lob::RejectReason::PriceOutsideWindow;
}

struct Measured {
  lob::CommandResult result;
  std::size_t book_storage{0};
};

Measured MeasureAdd(lob::PooledOrderBook& book, lob::OrderId id, lob::Side side, lob::Price price,
                    lob::Quantity qty, lob::TimeInForce tif) {
  StartMeasure();
  lob::CommandResult result = book.add(id, side, price, qty, tif);
  const std::size_t count = BookStorageAllocations(result);
  StopMeasure();
  return Measured{std::move(result), count};
}

Measured MeasureCancel(lob::PooledOrderBook& book, lob::OrderId id) {
  StartMeasure();
  lob::CommandResult result = book.cancel(id);
  const std::size_t count = BookStorageAllocations(result);
  StopMeasure();
  return Measured{std::move(result), count};
}

Measured MeasureModify(lob::PooledOrderBook& book, lob::OrderId id, lob::Price price,
                       lob::Quantity qty) {
  StartMeasure();
  lob::CommandResult result = book.modify(id, price, qty);
  const std::size_t count = BookStorageAllocations(result);
  StopMeasure();
  return Measured{std::move(result), count};
}

void ExpectNoBookStorage(const Measured& measured) { EXPECT_EQ(measured.book_storage, 0u); }

struct Pair {
  lob::PooledOrderBook pooled;
  lob::OrderBook oracle;
  bool aligned{true};

  Pair(lob::PooledOrderBook book, lob::OrderBook oracle_book)
      : pooled(std::move(book)), oracle(std::move(oracle_book)) {}
  Pair(Pair&&) = default;
  Pair& operator=(Pair&&) = default;
  Pair(const Pair&) = delete;
  Pair& operator=(const Pair&) = delete;
};

lob::PooledOrderBook MakeBook(std::uint64_t max_resting, std::uint64_t max_accepted,
                              lob::Price min_price, lob::Price max_price,
                              lob::PooledOrderBook::LadderKind kind) {
  std::optional<lob::PooledOrderBook> book =
      lob::PooledOrderBook::create(max_resting, max_accepted, min_price, max_price, kind);
  EXPECT_TRUE(book.has_value());
  return std::move(*book);
}

Pair MakeCovering(std::uint64_t max_resting, std::uint64_t max_accepted) {
  return Pair{MakeBook(max_resting, max_accepted, 1, 1000, lob::PooledOrderBook::LadderKind::Direct),
              lob::OrderBook{}};
}

Pair MakeWindow(std::uint64_t max_resting, std::uint64_t max_accepted, lob::Price min_price,
                lob::Price max_price, lob::PooledOrderBook::LadderKind kind) {
  return Pair{MakeBook(max_resting, max_accepted, min_price, max_price, kind), lob::OrderBook{}};
}

Measured ComparedAdd(Pair& pair, lob::OrderId id, lob::Side side, lob::Price price, lob::Quantity qty,
                     lob::TimeInForce tif) {
  Measured measured = MeasureAdd(pair.pooled, id, side, price, qty, tif);
  ExpectNoBookStorage(measured);
  if (IsPooledOnlyReject(measured.result)) {
    pair.aligned = false;
    return measured;
  }
  if (pair.aligned) {
    ExpectSameEvents(measured.result, pair.oracle.add(id, side, price, qty, tif));
    ExpectSameQueries(pair.pooled, pair.oracle);
  }
  return measured;
}

Measured ComparedCancel(Pair& pair, lob::OrderId id) {
  Measured measured = MeasureCancel(pair.pooled, id);
  ExpectNoBookStorage(measured);
  if (IsPooledOnlyReject(measured.result)) {
    pair.aligned = false;
    return measured;
  }
  if (pair.aligned) {
    ExpectSameEvents(measured.result, pair.oracle.cancel(id));
    ExpectSameQueries(pair.pooled, pair.oracle);
  }
  return measured;
}

Measured ComparedModify(Pair& pair, lob::OrderId id, lob::Price price, lob::Quantity qty) {
  Measured measured = MeasureModify(pair.pooled, id, price, qty);
  ExpectNoBookStorage(measured);
  if (IsPooledOnlyReject(measured.result)) {
    pair.aligned = false;
    return measured;
  }
  if (pair.aligned) {
    ExpectSameEvents(measured.result, pair.oracle.modify(id, price, qty));
    ExpectSameQueries(pair.pooled, pair.oracle);
  }
  return measured;
}

void RestAc3(Pair& pair) {
  Measured first = ComparedAdd(pair, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  Measured second = ComparedAdd(pair, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ExpectAccepted(first.result, 1, 1);
  ExpectAccepted(second.result, 2, 2);
  ASSERT_TRUE(pair.pooled.find_order(1).has_value());
  ASSERT_TRUE(pair.pooled.find_order(2).has_value());
}

void RestThreeBuys(Pair& pair) {
  for (lob::OrderId id = 1; id <= 3; ++id) {
    Measured added = ComparedAdd(pair, id, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
    ExpectAccepted(added.result, id, id);
  }
  EXPECT_EQ(pair.pooled.total_resting_orders(), 3u);
}

void BuildAc6(Pair& pair) {
  ComparedAdd(pair, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ComparedAdd(pair, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ComparedCancel(pair, 1);
  ComparedAdd(pair, 3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc);
  ComparedCancel(pair, 2);
}

void RunAc27(Pair& pair) {
  Measured buy = ComparedAdd(pair, 1, lob::Side::Buy, 90, 10, lob::TimeInForce::Gtc);
  Measured sell = ComparedAdd(pair, 2, lob::Side::Sell, 110, 5, lob::TimeInForce::Gtc);
  ExpectAccepted(buy.result, 1, 1);
  ExpectAccepted(sell.result, 2, 2);
  ExpectQuote(pair.pooled.best_bid(), 90, 10, 1);
  ExpectQuote(pair.pooled.best_ask(), 110, 5, 1);
  ASSERT_TRUE(pair.pooled.spread().has_value());
  EXPECT_EQ(*pair.pooled.spread(), 20);
}

void RunAc28(Pair& pair) {
  ComparedAdd(pair, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ComparedAdd(pair, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  Measured outside = ComparedAdd(pair, 3, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(outside.result, 3, 3, lob::RejectReason::PriceOutsideWindow);
  ExpectQuote(pair.pooled.best_bid(), 100, 10, 1);
  EXPECT_EQ(pair.pooled.bid_level_count(), 2u);
  EXPECT_FALSE(pair.pooled.find_order(3).has_value());
  Measured outside_high = ComparedAdd(pair, 3, lob::Side::Buy, 111, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(outside_high.result, 4, 3, lob::RejectReason::PriceOutsideWindow);
  Measured quantity = ComparedAdd(pair, 4, lob::Side::Buy, 89, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(quantity.result, 5, 4, lob::RejectReason::InvalidQuantity);
  Measured duplicate = ComparedAdd(pair, 1, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(duplicate.result, 6, 1, lob::RejectReason::DuplicateOrderId);
}

void RunAc31(Pair& pair) {
  ComparedAdd(pair, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ComparedAdd(pair, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ComparedCancel(pair, 1);
  ExpectQuote(pair.pooled.best_bid(), 99, 10, 1);
  const lob::PooledOrderBook::LevelView cleared = pair.pooled.level_at(lob::Side::Buy, 100);
  EXPECT_TRUE(cleared.orders.empty());
  EXPECT_EQ(pair.pooled.bid_level_count(), 1u);
}

void RunAc32(Pair& pair) {
  Measured first = ComparedAdd(pair, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  Measured second = ComparedAdd(pair, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  Measured third = ComparedAdd(pair, 3, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc);
  EXPECT_EQ(first.result.sequence, 1u);
  EXPECT_EQ(second.result.sequence, 2u);
  EXPECT_EQ(third.result.sequence, 3u);
  ExpectQuote(pair.pooled.best_bid(), 100, 10, 1);
  ExpectQuote(pair.pooled.best_ask(), 101, 5, 1);
  ASSERT_TRUE(pair.pooled.spread().has_value());
  EXPECT_EQ(*pair.pooled.spread(), 1);
  const std::vector<lob::PooledOrderBook::Quote> depth = pair.pooled.depth(lob::Side::Buy, 2);
  ASSERT_EQ(depth.size(), 2u);
  EXPECT_EQ(depth[0].price, 100);
  EXPECT_EQ(depth[1].price, 99);
  const lob::PooledOrderBook::LevelView inside = pair.pooled.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(inside.orders.size(), 1u);
  EXPECT_EQ(inside.orders.front().id, 1u);
  EXPECT_TRUE(pair.pooled.level_at(lob::Side::Buy, 89).orders.empty());
  Measured next = ComparedAdd(pair, 4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  EXPECT_EQ(next.result.sequence, 4u);
}

void RunAc37(Pair& pair) {
  ComparedAdd(pair, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ComparedAdd(pair, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ComparedCancel(pair, 1);
  EXPECT_FALSE(pair.pooled.find_order(1).has_value());
  Measured duplicate = ComparedAdd(pair, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(duplicate.result, 4, 1, lob::RejectReason::DuplicateOrderId);
  Measured six = ComparedAdd(pair, 6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectAccepted(six.result, 5, 6);
  ASSERT_TRUE(pair.pooled.find_order(6).has_value());
  EXPECT_EQ(pair.pooled.find_order(6)->price, 100);
  EXPECT_EQ(pair.pooled.find_order(6)->remaining, 10u);
  ASSERT_TRUE(pair.pooled.find_order(2).has_value());
  EXPECT_EQ(pair.pooled.find_order(2)->remaining, 10u);
}

void PrepareAc39(Pair& pair) {
  ComparedAdd(pair, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ComparedAdd(pair, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ComparedCancel(pair, 1);
  ComparedAdd(pair, 6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ComparedAdd(pair, 3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc);
  ComparedAdd(pair, 4, lob::Side::Buy, 97, 10, lob::TimeInForce::Gtc);
  ComparedCancel(pair, 2);
  EXPECT_FALSE(pair.pooled.find_order(2).has_value());
}

void ExpectUnchangedAfterReject(const lob::PooledOrderBook& book,
                                const std::optional<lob::PooledOrderBook::Quote>& bid,
                                const std::optional<lob::PooledOrderBook::Quote>& ask,
                                std::uint64_t resting) {
  ExpectSamePooledQuote(book.best_bid(), bid);
  ExpectSamePooledQuote(book.best_ask(), ask);
  EXPECT_EQ(book.total_resting_orders(), resting);
}

Measured RingAdd(lob::PooledOrderBook& direct, lob::PooledOrderBook& ring, lob::OrderId id,
                 lob::Side side, lob::Price price, lob::Quantity qty, lob::TimeInForce tif) {
  Measured direct_measured = MeasureAdd(direct, id, side, price, qty, tif);
  Measured ring_measured = MeasureAdd(ring, id, side, price, qty, tif);
  ExpectNoBookStorage(direct_measured);
  ExpectNoBookStorage(ring_measured);
  ExpectSameEvents(direct_measured.result, ring_measured.result);
  EXPECT_EQ(direct_measured.book_storage, ring_measured.book_storage);
  ExpectSamePooledQueries(direct, ring);
  return ring_measured;
}

Measured RingCancel(lob::PooledOrderBook& direct, lob::PooledOrderBook& ring, lob::OrderId id) {
  Measured direct_measured = MeasureCancel(direct, id);
  Measured ring_measured = MeasureCancel(ring, id);
  ExpectNoBookStorage(direct_measured);
  ExpectNoBookStorage(ring_measured);
  ExpectSameEvents(direct_measured.result, ring_measured.result);
  EXPECT_EQ(direct_measured.book_storage, ring_measured.book_storage);
  ExpectSamePooledQueries(direct, ring);
  return ring_measured;
}

Measured RingModify(lob::PooledOrderBook& direct, lob::PooledOrderBook& ring, lob::OrderId id,
                    lob::Price price, lob::Quantity qty) {
  Measured direct_measured = MeasureModify(direct, id, price, qty);
  Measured ring_measured = MeasureModify(ring, id, price, qty);
  ExpectNoBookStorage(direct_measured);
  ExpectNoBookStorage(ring_measured);
  ExpectSameEvents(direct_measured.result, ring_measured.result);
  EXPECT_EQ(direct_measured.book_storage, ring_measured.book_storage);
  ExpectSamePooledQueries(direct, ring);
  return ring_measured;
}

}  // namespace

void* operator new(std::size_t size) { return TrackNew(size); }
void* operator new[](std::size_t size) { return TrackNew(size); }
void* operator new(std::size_t size, const std::nothrow_t&) noexcept { return TrackNewNoThrow(size); }
void* operator new[](std::size_t size, const std::nothrow_t&) noexcept {
  return TrackNewNoThrow(size);
}
void operator delete(void* ptr) noexcept { TrackDelete(ptr); }
void operator delete[](void* ptr) noexcept { TrackDelete(ptr); }
void operator delete(void* ptr, std::size_t) noexcept { TrackDelete(ptr); }
void operator delete[](void* ptr, std::size_t) noexcept { TrackDelete(ptr); }
void operator delete(void* ptr, const std::nothrow_t&) noexcept { TrackDelete(ptr); }
void operator delete[](void* ptr, const std::nothrow_t&) noexcept { TrackDelete(ptr); }

TEST(E2St12Oracle, Ac1ZeroMaximumReturnsNoBook) {
  EXPECT_FALSE(g_measuring);
  EXPECT_FALSE(
      lob::PooledOrderBook::create(0, 3, 1, 1000, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
  EXPECT_FALSE(
      lob::PooledOrderBook::create(2, 0, 1, 1000, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
}

TEST(E2St12Oracle, Ac2PositiveMaximaReturnABook) {
  EXPECT_FALSE(g_measuring);
  Pair pair = MakeCovering(2, 3);
  EXPECT_FALSE(g_measuring);
  Measured first = ComparedAdd(pair, 1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(first.result, 1, 1, lob::RejectReason::InvalidQuantity);
}

TEST(E2St12Oracle, Ac3TwoRestingOrdersFillTheRestingCapacity) {
  Pair pair = MakeCovering(2, 3);
  RestAc3(pair);
  EXPECT_EQ(pair.pooled.find_order(1)->price, 100);
  EXPECT_EQ(pair.pooled.find_order(1)->remaining, 10u);
  EXPECT_EQ(pair.pooled.find_order(2)->price, 99);
  EXPECT_EQ(pair.pooled.find_order(2)->remaining, 10u);
}

TEST(E2St12Oracle, Ac4ThirdRestingAddIsCapacityExhausted) {
  Pair pair = MakeCovering(2, 3);
  RestAc3(pair);
  const auto bid = pair.pooled.best_bid();
  const auto ask = pair.pooled.best_ask();
  const std::uint64_t resting = pair.pooled.total_resting_orders();
  Measured rejected = ComparedAdd(pair, 3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(rejected.result, 3, 3, lob::RejectReason::CapacityExhausted);
  EXPECT_FALSE(pair.aligned);
  ASSERT_TRUE(pair.pooled.find_order(1).has_value());
  ASSERT_TRUE(pair.pooled.find_order(2).has_value());
  EXPECT_EQ(pair.pooled.find_order(1)->remaining, 10u);
  EXPECT_EQ(pair.pooled.find_order(2)->remaining, 10u);
  EXPECT_FALSE(pair.pooled.find_order(3).has_value());
  ExpectUnchangedAfterReject(pair.pooled, bid, ask, resting);
}

TEST(E2St12Oracle, Ac5CancelFreesARestingSlotAndKeepsTheIdAccepted) {
  Pair pair = MakeCovering(2, 3);
  RestAc3(pair);
  Measured capacity = ComparedAdd(pair, 3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(capacity.result, 3, 3, lob::RejectReason::CapacityExhausted);

  Measured cancelled = ComparedCancel(pair, 1);
  EXPECT_EQ(cancelled.result.sequence, 4u);
  ASSERT_EQ(cancelled.result.events.size(), 1u);
  const auto* event = std::get_if<lob::Cancelled>(&cancelled.result.events.front());
  ASSERT_NE(event, nullptr);
  EXPECT_EQ(event->cancelled_qty, 10u);
  EXPECT_FALSE(pair.pooled.find_order(1).has_value());

  Measured rested = ComparedAdd(pair, 3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc);
  ExpectAccepted(rested.result, 5, 3);
  ASSERT_TRUE(pair.pooled.find_order(3).has_value());
  EXPECT_EQ(pair.pooled.find_order(3)->price, 98);

  Measured duplicate = ComparedAdd(pair, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(duplicate.result, 6, 1, lob::RejectReason::DuplicateOrderId);
}

TEST(E2St12Oracle, Ac6FullAcceptedIdCapacityRejectsANewId) {
  Pair pair = MakeCovering(2, 3);
  BuildAc6(pair);
  const auto before = pair.pooled.find_order(3);
  ASSERT_TRUE(before.has_value());
  const auto bid = pair.pooled.best_bid();
  const auto ask = pair.pooled.best_ask();
  Measured rejected = ComparedAdd(pair, 4, lob::Side::Buy, 97, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(rejected.result, 6, 4, lob::RejectReason::CapacityExhausted);
  ASSERT_TRUE(pair.pooled.find_order(3).has_value());
  EXPECT_EQ(pair.pooled.find_order(3)->remaining, before->remaining);
  EXPECT_FALSE(pair.pooled.find_order(4).has_value());
  EXPECT_EQ(pair.pooled.total_resting_orders(), 1u);
  ExpectUnchangedAfterReject(pair.pooled, bid, ask, 1u);
}

TEST(E2St12Oracle, Ac7ExistingRejectWinsOverCapacityExhausted) {
  Pair pair = MakeCovering(2, 3);
  BuildAc6(pair);
  Measured duplicate = ComparedAdd(pair, 3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(duplicate.result, 6, 3, lob::RejectReason::DuplicateOrderId);
  Measured quantity = ComparedAdd(pair, 4, lob::Side::Buy, 97, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(quantity.result, 7, 4, lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(pair.aligned);
}

TEST(E2St12Oracle, Ac8NeverRestingAcceptUsesOnlyATableEntry) {
  Pair pair = MakeCovering(1, 2);
  ComparedAdd(pair, 1, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  ComparedAdd(pair, 2, lob::Side::Buy, 100, 10, lob::TimeInForce::Ioc);
  EXPECT_EQ(pair.pooled.total_resting_orders(), 0u);
  EXPECT_FALSE(pair.pooled.find_order(1).has_value());
  EXPECT_FALSE(pair.pooled.find_order(2).has_value());
  Measured rejected = ComparedAdd(pair, 3, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(rejected.result, 3, 3, lob::RejectReason::CapacityExhausted);
  EXPECT_FALSE(pair.pooled.find_order(3).has_value());
  EXPECT_EQ(pair.pooled.total_resting_orders(), 0u);
}

TEST(E2St12Oracle, Ac9OrderBookStillRestsTheTwoBuys) {
  lob::OrderBook book;
  const lob::CommandResult first = book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult second = book.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ASSERT_EQ(first.events.size(), 1u);
  ASSERT_EQ(second.events.size(), 1u);
  EXPECT_NE(std::get_if<lob::Accepted>(&first.events.front()), nullptr);
  EXPECT_NE(std::get_if<lob::Accepted>(&second.events.front()), nullptr);
  ASSERT_TRUE(book.find_order(1).has_value());
  ASSERT_TRUE(book.find_order(2).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 10u);
  EXPECT_EQ(book.find_order(2)->remaining, 10u);
}

TEST(E2St12Oracle, Ac10RestingMaximumAboveSlotRangeReturnsNoBook) {
  EXPECT_FALSE(lob::PooledOrderBook::create(4294967296ULL, 5, 1, 1000,
                                            lob::PooledOrderBook::LadderKind::Direct)
                   .has_value());
  EXPECT_FALSE(
      lob::PooledOrderBook::create(0, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
  Pair pair = MakeCovering(4, 5);
  Measured first = ComparedAdd(pair, 1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(first.result, 1, 1, lob::RejectReason::InvalidQuantity);
}

TEST(E2St12Oracle, Ac11ThreeOrdersAtOnePriceMatchInArrivalOrder) {
  Pair pair = MakeCovering(4, 5);
  RestThreeBuys(pair);
  Measured sell = ComparedAdd(pair, 4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  ASSERT_EQ(sell.result.events.size(), 2u);
  const auto* trade = std::get_if<lob::Trade>(&sell.result.events[1]);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 1u);
  EXPECT_EQ(trade->qty, 10u);
  EXPECT_EQ(trade->price, 100);
  EXPECT_FALSE(pair.pooled.find_order(1).has_value());
  ASSERT_TRUE(pair.pooled.find_order(2).has_value());
  ASSERT_TRUE(pair.pooled.find_order(3).has_value());
  EXPECT_EQ(pair.pooled.find_order(2)->remaining, 10u);
  EXPECT_EQ(pair.pooled.find_order(3)->remaining, 10u);
}

TEST(E2St12Oracle, Ac12SamePriceDecreaseKeepsTheOrderInPlace) {
  Pair pair = MakeCovering(4, 5);
  RestThreeBuys(pair);
  Measured modified = ComparedModify(pair, 1, 100, 4);
  ASSERT_EQ(modified.result.events.size(), 1u);
  const auto* event = std::get_if<lob::Modified>(&modified.result.events.front());
  ASSERT_NE(event, nullptr);
  EXPECT_TRUE(event->priority_preserved);
  ASSERT_TRUE(pair.pooled.find_order(1).has_value());
  EXPECT_EQ(pair.pooled.find_order(1)->remaining, 4u);
  Measured sell = ComparedAdd(pair, 4, lob::Side::Sell, 100, 4, lob::TimeInForce::Gtc);
  const auto* trade = std::get_if<lob::Trade>(&sell.result.events[1]);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 1u);
  EXPECT_FALSE(pair.pooled.find_order(1).has_value());
}

TEST(E2St12Oracle, Ac13QuantityIncreaseMovesTheOrderToTheTail) {
  Pair pair = MakeCovering(4, 5);
  RestThreeBuys(pair);
  Measured modified = ComparedModify(pair, 1, 100, 12);
  const auto* event = std::get_if<lob::Modified>(&modified.result.events.front());
  ASSERT_NE(event, nullptr);
  EXPECT_FALSE(event->priority_preserved);
  Measured sell = ComparedAdd(pair, 4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  const auto* trade = std::get_if<lob::Trade>(&sell.result.events[1]);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 2u);
  EXPECT_FALSE(pair.pooled.find_order(2).has_value());
  ASSERT_TRUE(pair.pooled.find_order(1).has_value());
  EXPECT_EQ(pair.pooled.find_order(1)->remaining, 12u);
}

TEST(E2St12Oracle, Ac14PriceChangeMovesTheOrderToTheTailOfTheNewPrice) {
  Pair pair = MakeCovering(4, 5);
  ComparedAdd(pair, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ComparedAdd(pair, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ComparedModify(pair, 1, 99, 10);
  ASSERT_TRUE(pair.pooled.find_order(1).has_value());
  EXPECT_EQ(pair.pooled.find_order(1)->price, 99);
  Measured sell = ComparedAdd(pair, 3, lob::Side::Sell, 99, 10, lob::TimeInForce::Gtc);
  const auto* trade = std::get_if<lob::Trade>(&sell.result.events[1]);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 2u);
  EXPECT_FALSE(pair.pooled.find_order(2).has_value());
  ASSERT_TRUE(pair.pooled.find_order(1).has_value());
  EXPECT_EQ(pair.pooled.find_order(1)->remaining, 10u);
}

TEST(E2St12Oracle, Ac15CancelRemovesOneOrderAndKeepsTheOthersInOrder) {
  Pair pair = MakeCovering(4, 5);
  RestThreeBuys(pair);
  Measured cancelled = ComparedCancel(pair, 2);
  const auto* event = std::get_if<lob::Cancelled>(&cancelled.result.events.front());
  ASSERT_NE(event, nullptr);
  EXPECT_EQ(event->cancelled_qty, 10u);
  EXPECT_FALSE(pair.pooled.find_order(2).has_value());
  Measured first_sell = ComparedAdd(pair, 4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  const auto* first_trade = std::get_if<lob::Trade>(&first_sell.result.events[1]);
  ASSERT_NE(first_trade, nullptr);
  EXPECT_EQ(first_trade->maker_id, 1u);
  Measured second_sell = ComparedAdd(pair, 5, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  const auto* second_trade = std::get_if<lob::Trade>(&second_sell.result.events[1]);
  ASSERT_NE(second_trade, nullptr);
  EXPECT_EQ(second_trade->maker_id, 3u);
}

TEST(E2St12Oracle, Ac16RejectedAddLeavesTheHeadInPlace) {
  Pair pair = MakeCovering(4, 5);
  RestThreeBuys(pair);
  Measured reject = ComparedAdd(pair, 4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(reject.result, 4, 4, lob::RejectReason::InvalidQuantity);
  Measured sell = ComparedAdd(pair, 5, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  const auto* trade = std::get_if<lob::Trade>(&sell.result.events[1]);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 1u);
}

TEST(E2St12Oracle, Ac17OrderBookStillMatchesTheEarliestOrderFirst) {
  lob::OrderBook oracle;
  oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  oracle.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  oracle.add(3, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult sell = oracle.add(4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  ASSERT_GE(sell.events.size(), 2u);
  const auto* trade = std::get_if<lob::Trade>(&sell.events[1]);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 1u);
  EXPECT_EQ(trade->qty, 10u);
  EXPECT_EQ(trade->price, 100);
}

TEST(E2St12Oracle, Ac18SamePriceSameQuantityKeepsPlace) {
  Pair pair = MakeCovering(4, 5);
  RestThreeBuys(pair);
  Measured modified = ComparedModify(pair, 1, 100, 10);
  const auto* event = std::get_if<lob::Modified>(&modified.result.events.front());
  ASSERT_NE(event, nullptr);
  EXPECT_TRUE(event->priority_preserved);
  Measured sell = ComparedAdd(pair, 4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  const auto* trade = std::get_if<lob::Trade>(&sell.result.events[1]);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 1u);
  EXPECT_FALSE(pair.pooled.find_order(1).has_value());
}

TEST(E2St12Oracle, Ac19CrossingPriceChangeMatchesAtTheMakerPrice) {
  Pair pair = MakeCovering(4, 5);
  ComparedAdd(pair, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ComparedAdd(pair, 2, lob::Side::Sell, 101, 10, lob::TimeInForce::Gtc);
  Measured modified = ComparedModify(pair, 1, 101, 10);
  const lob::Trade* trade = nullptr;
  for (const lob::Event& event : modified.result.events) {
    if (const auto* found = std::get_if<lob::Trade>(&event)) {
      trade = found;
    }
  }
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 2u);
  EXPECT_EQ(trade->price, 101);
  EXPECT_FALSE(pair.pooled.find_order(1).has_value());
  EXPECT_FALSE(pair.pooled.find_order(2).has_value());
}

TEST(E2St12Oracle, Ac20EmptyBookReturnsEmptyQueryResults) {
  Pair pair = MakeCovering(4, 5);
  EXPECT_FALSE(pair.pooled.best_bid().has_value());
  EXPECT_FALSE(pair.pooled.best_ask().has_value());
  EXPECT_FALSE(pair.pooled.spread().has_value());
  EXPECT_EQ(pair.pooled.bid_level_count(), 0u);
  EXPECT_EQ(pair.pooled.ask_level_count(), 0u);
  EXPECT_TRUE(pair.pooled.depth(lob::Side::Buy, 0).empty());
  EXPECT_TRUE(pair.pooled.depth(lob::Side::Buy, 5).empty());
  EXPECT_TRUE(pair.pooled.level_at(lob::Side::Buy, 100).orders.empty());
  ExpectSameQueries(pair.pooled, pair.oracle);
  Measured first = ComparedAdd(pair, 1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(first.result, 1, 1, lob::RejectReason::InvalidQuantity);
}

TEST(E2St12Oracle, Ac21BestBidAndLevelAtFollowArrivalOrder) {
  Pair pair = MakeCovering(4, 5);
  RestThreeBuys(pair);
  ExpectQuote(pair.pooled.best_bid(), 100, 30, 3);
  const lob::PooledOrderBook::LevelView level = pair.pooled.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(level.orders.size(), 3u);
  EXPECT_EQ(level.orders[0].id, 1u);
  EXPECT_EQ(level.orders[1].id, 2u);
  EXPECT_EQ(level.orders[2].id, 3u);
  ExpectSameQueries(pair.pooled, pair.oracle);
  Measured next = ComparedAdd(pair, 4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  EXPECT_EQ(next.result.sequence, 4u);
}

TEST(E2St12Oracle, Ac22LevelAtFollowsAKeptPlaceAndALostPlace) {
  Pair pair = MakeCovering(4, 5);
  RestThreeBuys(pair);
  ComparedModify(pair, 2, 100, 4);
  const lob::PooledOrderBook::LevelView kept = pair.pooled.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(kept.orders.size(), 3u);
  EXPECT_EQ(kept.orders[0].id, 1u);
  EXPECT_EQ(kept.orders[1].id, 2u);
  EXPECT_EQ(kept.orders[2].id, 3u);
  EXPECT_EQ(kept.orders[1].remaining, 4u);
  EXPECT_EQ(kept.orders[1].cancelled, 6u);
  ASSERT_TRUE(pair.pooled.best_bid().has_value());
  EXPECT_EQ(pair.pooled.best_bid()->total, 24u);
  ComparedModify(pair, 1, 100, 12);
  const lob::PooledOrderBook::LevelView moved = pair.pooled.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(moved.orders.size(), 3u);
  EXPECT_EQ(moved.orders[0].id, 2u);
  EXPECT_EQ(moved.orders[1].id, 3u);
  EXPECT_EQ(moved.orders[2].id, 1u);
  ExpectQuote(pair.pooled.best_bid(), 100, 26, 3);
}

TEST(E2St12Oracle, Ac23BestAskSpreadDepthAndAMissingPrice) {
  Pair pair = MakeCovering(4, 5);
  RestThreeBuys(pair);
  ComparedModify(pair, 2, 100, 4);
  ComparedModify(pair, 1, 100, 12);
  Measured sell = ComparedAdd(pair, 4, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc);
  EXPECT_EQ(sell.result.sequence, 6u);
  ExpectQuote(pair.pooled.best_ask(), 101, 5, 1);
  ASSERT_TRUE(pair.pooled.spread().has_value());
  EXPECT_EQ(*pair.pooled.spread(), 1);
  EXPECT_EQ(pair.pooled.bid_level_count(), 1u);
  EXPECT_EQ(pair.pooled.ask_level_count(), 1u);
  EXPECT_TRUE(pair.pooled.depth(lob::Side::Buy, 0).empty());
  const std::vector<lob::PooledOrderBook::Quote> bids = pair.pooled.depth(lob::Side::Buy, 5);
  ASSERT_EQ(bids.size(), 1u);
  EXPECT_EQ(bids[0].price, 100);
  EXPECT_EQ(bids[0].total, 26u);
  EXPECT_TRUE(pair.pooled.level_at(lob::Side::Sell, 100).orders.empty());
  ExpectSameQueries(pair.pooled, pair.oracle);

  Pair second = MakeCovering(4, 5);
  ComparedAdd(second, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ComparedAdd(second, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  const std::vector<lob::PooledOrderBook::Quote> two = second.pooled.depth(lob::Side::Buy, 2);
  ASSERT_EQ(two.size(), 2u);
  EXPECT_EQ(two[0].price, 100);
  EXPECT_EQ(two[1].price, 99);
  Measured next = ComparedAdd(pair, 5, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  EXPECT_EQ(next.result.sequence, 7u);
}

TEST(E2St12Oracle, Ac24RejectedCommandLeavesTheQueryResultsUnchanged) {
  Pair pair = MakeCovering(4, 5);
  RestThreeBuys(pair);
  ComparedModify(pair, 2, 100, 4);
  ComparedModify(pair, 1, 100, 12);
  ComparedAdd(pair, 4, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc);
  const auto bid = pair.pooled.best_bid();
  const auto ask = pair.pooled.best_ask();
  Measured reject = ComparedAdd(pair, 5, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(reject.result, 7, 5, lob::RejectReason::InvalidQuantity);
  ExpectSamePooledQuote(pair.pooled.best_bid(), bid);
  ExpectSamePooledQuote(pair.pooled.best_ask(), ask);
  ExpectSameQueries(pair.pooled, pair.oracle);
  Measured next = ComparedAdd(pair, 6, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  EXPECT_EQ(next.result.sequence, 8u);
}

TEST(E2St12Oracle, Ac25OrderBookQueryResultsAreUnchanged) {
  lob::OrderBook oracle;
  oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  oracle.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  oracle.add(3, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ASSERT_TRUE(oracle.best_bid().has_value());
  EXPECT_EQ(oracle.best_bid()->total, 30u);
  oracle.modify(2, 100, 4);
  oracle.modify(1, 100, 12);
  ASSERT_TRUE(oracle.best_bid().has_value());
  EXPECT_EQ(oracle.best_bid()->total, 26u);
  const lob::CommandResult sell = oracle.add(4, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc);
  EXPECT_EQ(sell.sequence, 6u);
  ASSERT_TRUE(oracle.best_ask().has_value());
  EXPECT_EQ(oracle.best_ask()->price, 101);
  ASSERT_TRUE(oracle.spread().has_value());
  EXPECT_EQ(*oracle.spread(), 1);
}

TEST(E2St12Oracle, Ac26InvalidAndValidS3Create) {
  EXPECT_FALSE(
      lob::PooledOrderBook::create(4, 5, 0, 110, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
  EXPECT_FALSE(
      lob::PooledOrderBook::create(4, 5, 110, 90, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
  EXPECT_FALSE(
      lob::PooledOrderBook::create(4, 5, 90, 0, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
  EXPECT_FALSE(
      lob::PooledOrderBook::create(0, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
  Pair direct = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  Measured first = ComparedAdd(direct, 1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(first.result, 1, 1, lob::RejectReason::InvalidQuantity);
  std::optional<lob::PooledOrderBook> ring =
      lob::PooledOrderBook::create(4, 5, 100, 100, lob::PooledOrderBook::LadderKind::Ring);
  ASSERT_TRUE(ring.has_value());
  Measured ring_first = MeasureAdd(*ring, 1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectNoBookStorage(ring_first);
  ExpectOnlyRejected(ring_first.result, 1, 1, lob::RejectReason::InvalidQuantity);
}

TEST(E2St12Oracle, Ac27InclusiveWindowBoundsCanRest) {
  Pair pair = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  RunAc27(pair);
}

TEST(E2St12Oracle, Ac28OutsideWindowAddIsPriceOutsideWindow) {
  Pair pair = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  RunAc28(pair);
  Pair fok = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  Measured rejected = ComparedAdd(fok, 1, lob::Side::Buy, 89, 10, lob::TimeInForce::Fok);
  ExpectOnlyRejected(rejected.result, 1, 1, lob::RejectReason::FokInsufficientLiquidity);
  EXPECT_TRUE(fok.aligned);
}

TEST(E2St12Oracle, Ac29OutsideWindowPriceWinsOverCapacityExhausted) {
  Pair pair = MakeWindow(1, 3, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ComparedAdd(pair, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const auto before = pair.pooled.find_order(1);
  ASSERT_TRUE(before.has_value());
  Measured outside = ComparedAdd(pair, 2, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(outside.result, 2, 2, lob::RejectReason::PriceOutsideWindow);
  ASSERT_TRUE(pair.pooled.find_order(1).has_value());
  EXPECT_EQ(pair.pooled.find_order(1)->remaining, before->remaining);
  EXPECT_FALSE(pair.pooled.find_order(2).has_value());
  Measured capacity = ComparedAdd(pair, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(capacity.result, 3, 2, lob::RejectReason::CapacityExhausted);
  EXPECT_FALSE(pair.pooled.find_order(2).has_value());
}

TEST(E2St12Oracle, Ac30OutsideWindowModifyIsPriceOutsideWindow) {
  Pair pair = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ComparedAdd(pair, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  Measured outside = ComparedModify(pair, 1, 89, 10);
  ExpectOnlyRejected(outside.result, 2, 1, lob::RejectReason::PriceOutsideWindow);
  ASSERT_TRUE(pair.pooled.find_order(1).has_value());
  EXPECT_EQ(pair.pooled.find_order(1)->price, 100);
  EXPECT_EQ(pair.pooled.find_order(1)->remaining, 10u);
  Measured quantity = ComparedModify(pair, 1, 89, 0);
  ExpectOnlyRejected(quantity.result, 3, 1, lob::RejectReason::InvalidQuantity);
  Measured price = ComparedModify(pair, 1, 0, 10);
  ExpectOnlyRejected(price.result, 4, 1, lob::RejectReason::InvalidPrice);
  Measured missing = ComparedModify(pair, 2, 89, 10);
  ExpectOnlyRejected(missing.result, 5, 2, lob::RejectReason::UnknownOrderId);
  ASSERT_TRUE(pair.pooled.find_order(1).has_value());
  EXPECT_EQ(pair.pooled.find_order(1)->price, 100);
  EXPECT_EQ(pair.pooled.find_order(1)->remaining, 10u);
}

TEST(E2St12Oracle, Ac31ClearingTheBestLevelMovesTheBestPrice) {
  Pair pair = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  RunAc31(pair);
}

TEST(E2St12Oracle, Ac32QueriesInsideTheWindowMatchOrderBook) {
  Pair pair = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  RunAc32(pair);
}

TEST(E2St12Oracle, Ac33RingMatchesDirectIncludingPriceOutsideWindow) {
  lob::PooledOrderBook direct27 =
      MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring27 = MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct27, ring27, 1, lob::Side::Buy, 90, 10, lob::TimeInForce::Gtc);
  RingAdd(direct27, ring27, 2, lob::Side::Sell, 110, 5, lob::TimeInForce::Gtc);
  Measured later27 = RingAdd(direct27, ring27, 3, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(later27.result, 3, 3, lob::RejectReason::PriceOutsideWindow);
  ExpectQuote(ring27.best_bid(), 90, 10, 1);
  ExpectQuote(ring27.best_ask(), 110, 5, 1);

  lob::PooledOrderBook direct28 =
      MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring28 = MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct28, ring28, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct28, ring28, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  RingAdd(direct28, ring28, 3, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  RingAdd(direct28, ring28, 3, lob::Side::Buy, 111, 10, lob::TimeInForce::Gtc);
  RingAdd(direct28, ring28, 4, lob::Side::Buy, 89, 0, lob::TimeInForce::Gtc);
  RingAdd(direct28, ring28, 1, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  Measured later28 = RingAdd(direct28, ring28, 5, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(later28.result, 7, 5, lob::RejectReason::PriceOutsideWindow);

  lob::PooledOrderBook direct_fok =
      MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring_fok = MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct_fok, ring_fok, 1, lob::Side::Buy, 89, 10, lob::TimeInForce::Fok);
  Measured later_fok = RingAdd(direct_fok, ring_fok, 2, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(later_fok.result, 2, 2, lob::RejectReason::PriceOutsideWindow);

  lob::PooledOrderBook direct31 =
      MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring31 = MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct31, ring31, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct31, ring31, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  RingCancel(direct31, ring31, 1);
  Measured later31 = RingAdd(direct31, ring31, 3, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(later31.result, 4, 3, lob::RejectReason::PriceOutsideWindow);
  ExpectQuote(ring31.best_bid(), 99, 10, 1);

  lob::PooledOrderBook direct32 =
      MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring32 = MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct32, ring32, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct32, ring32, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  RingAdd(direct32, ring32, 3, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc);
  RingAdd(direct32, ring32, 4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  Measured later32 = RingAdd(direct32, ring32, 5, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(later32.result, 5, 5, lob::RejectReason::PriceOutsideWindow);
  ExpectQuote(ring32.best_bid(), 100, 10, 1);
  ExpectQuote(ring32.best_ask(), 101, 5, 1);
}

TEST(E2St12Oracle, Ac34OrderBookStillRestsTheWindowBounds) {
  lob::OrderBook oracle;
  const lob::CommandResult buy = oracle.add(1, lob::Side::Buy, 90, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult sell = oracle.add(2, lob::Side::Sell, 110, 5, lob::TimeInForce::Gtc);
  EXPECT_EQ(buy.sequence, 1u);
  EXPECT_EQ(sell.sequence, 2u);
  ASSERT_TRUE(oracle.find_order(1).has_value());
  EXPECT_EQ(oracle.find_order(1)->price, 90);
  ASSERT_TRUE(oracle.find_order(2).has_value());
  EXPECT_EQ(oracle.find_order(2)->price, 110);
}

TEST(E2St12Oracle, Ac35CoveringWindowKeepsEarlierSequences) {
  Pair pair = MakeCovering(2, 3);
  Measured first = ComparedAdd(pair, 1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(first.result, 1, 1, lob::RejectReason::InvalidQuantity);
}

TEST(E2St12Oracle, Ac36ValidS4CreateReturnsABook) {
  EXPECT_FALSE(
      lob::PooledOrderBook::create(4, 5, 0, 110, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
  EXPECT_FALSE(
      lob::PooledOrderBook::create(0, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
  Pair pair = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  Measured first = ComparedAdd(pair, 1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(first.result, 1, 1, lob::RejectReason::InvalidQuantity);
}

TEST(E2St12Oracle, Ac37CollidingIdIsFoundAndCancelledIdStaysAccepted) {
  Pair pair = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  RunAc37(pair);
}

TEST(E2St12Oracle, Ac38OrderIdZeroCanBeAcceptedFoundAndCancelled) {
  Pair pair = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  Measured added = ComparedAdd(pair, 0, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectAccepted(added.result, 1, 0);
  ASSERT_TRUE(pair.pooled.find_order(0).has_value());
  EXPECT_EQ(pair.pooled.find_order(0)->remaining, 10u);
  Measured cancelled = ComparedCancel(pair, 0);
  EXPECT_EQ(cancelled.result.sequence, 2u);
  EXPECT_FALSE(pair.pooled.find_order(0).has_value());
  Measured duplicate = ComparedAdd(pair, 0, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(duplicate.result, 3, 0, lob::RejectReason::DuplicateOrderId);
}

TEST(E2St12Oracle, Ac39FullTableRejectsANewIdWithCapacityExhausted) {
  Pair pair = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  PrepareAc39(pair);
  const auto before = pair.pooled.find_order(6);
  ASSERT_TRUE(before.has_value());
  Measured rejected = ComparedAdd(pair, 7, lob::Side::Buy, 96, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(rejected.result, 8, 7, lob::RejectReason::CapacityExhausted);
  ASSERT_TRUE(pair.pooled.find_order(6).has_value());
  EXPECT_EQ(pair.pooled.find_order(6)->remaining, before->remaining);
  EXPECT_FALSE(pair.pooled.find_order(7).has_value());
  Measured duplicate = ComparedAdd(pair, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(duplicate.result, 9, 2, lob::RejectReason::DuplicateOrderId);
}

TEST(E2St12Oracle, Ac40ExistingRejectAndPriceOutsideWindowWinOverAFullTable) {
  Pair duplicate = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  PrepareAc39(duplicate);
  Measured dup = ComparedAdd(duplicate, 6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(dup.result, 8, 6, lob::RejectReason::DuplicateOrderId);

  Pair quantity = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  PrepareAc39(quantity);
  Measured qty = ComparedAdd(quantity, 7, lob::Side::Buy, 96, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(qty.result, 8, 7, lob::RejectReason::InvalidQuantity);

  Pair outside = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  PrepareAc39(outside);
  Measured window = ComparedAdd(outside, 7, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(window.result, 8, 7, lob::RejectReason::PriceOutsideWindow);
  EXPECT_FALSE(outside.pooled.find_order(7).has_value());
}

TEST(E2St12Oracle, Ac41CancelAndModifyOfACollidingIdKeepTheOracleResult) {
  Pair pair = MakeWindow(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  RunAc37(pair);
  Measured modified = ComparedModify(pair, 6, 100, 4);
  EXPECT_EQ(modified.result.sequence, 6u);
  ASSERT_TRUE(pair.pooled.find_order(6).has_value());
  EXPECT_EQ(pair.pooled.find_order(6)->remaining, 4u);
  Measured cancelled = ComparedCancel(pair, 6);
  EXPECT_EQ(cancelled.result.sequence, 7u);
  EXPECT_FALSE(pair.pooled.find_order(6).has_value());
  Measured missing = ComparedModify(pair, 1, 100, 10);
  ExpectOnlyRejected(missing.result, 8, 1, lob::RejectReason::UnknownOrderId);
}

TEST(E2St12Oracle, Ac42NeverRestingAcceptOccupiesATableEntry) {
  Pair pair = MakeWindow(1, 2, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ComparedAdd(pair, 1, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  ComparedAdd(pair, 2, lob::Side::Buy, 100, 10, lob::TimeInForce::Ioc);
  EXPECT_EQ(pair.pooled.total_resting_orders(), 0u);
  EXPECT_FALSE(pair.pooled.find_order(1).has_value());
  EXPECT_FALSE(pair.pooled.find_order(2).has_value());
  Measured rejected = ComparedAdd(pair, 3, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(rejected.result, 3, 3, lob::RejectReason::CapacityExhausted);
  EXPECT_FALSE(pair.pooled.find_order(3).has_value());
}

TEST(E2St12Oracle, Ac43RingMatchesDirectForAc36ThroughAc42) {
  EXPECT_FALSE(
      lob::PooledOrderBook::create(4, 5, 0, 110, lob::PooledOrderBook::LadderKind::Ring)
          .has_value());
  lob::PooledOrderBook direct36 =
      MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring36 = MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct36, ring36, 1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);

  lob::PooledOrderBook direct37 =
      MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring37 = MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct37, ring37, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct37, ring37, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  RingCancel(direct37, ring37, 1);
  RingAdd(direct37, ring37, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct37, ring37, 6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);

  lob::PooledOrderBook direct38 =
      MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring38 = MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct38, ring38, 0, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingCancel(direct38, ring38, 0);
  RingAdd(direct38, ring38, 0, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);

  lob::PooledOrderBook direct39 =
      MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring39 = MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct39, ring39, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct39, ring39, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  RingCancel(direct39, ring39, 1);
  RingAdd(direct39, ring39, 6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct39, ring39, 3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc);
  RingAdd(direct39, ring39, 4, lob::Side::Buy, 97, 10, lob::TimeInForce::Gtc);
  RingCancel(direct39, ring39, 2);
  Measured full = RingAdd(direct39, ring39, 7, lob::Side::Buy, 96, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(full.result, 8, 7, lob::RejectReason::CapacityExhausted);
  RingAdd(direct39, ring39, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);

  lob::PooledOrderBook direct_dup =
      MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring_dup = MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct_dup, ring_dup, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct_dup, ring_dup, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  RingCancel(direct_dup, ring_dup, 1);
  RingAdd(direct_dup, ring_dup, 6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct_dup, ring_dup, 3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc);
  RingAdd(direct_dup, ring_dup, 4, lob::Side::Buy, 97, 10, lob::TimeInForce::Gtc);
  RingCancel(direct_dup, ring_dup, 2);
  RingAdd(direct_dup, ring_dup, 6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);

  lob::PooledOrderBook direct_qty =
      MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring_qty = MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct_qty, ring_qty, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct_qty, ring_qty, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  RingCancel(direct_qty, ring_qty, 1);
  RingAdd(direct_qty, ring_qty, 6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct_qty, ring_qty, 3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc);
  RingAdd(direct_qty, ring_qty, 4, lob::Side::Buy, 97, 10, lob::TimeInForce::Gtc);
  RingCancel(direct_qty, ring_qty, 2);
  RingAdd(direct_qty, ring_qty, 7, lob::Side::Buy, 96, 0, lob::TimeInForce::Gtc);

  lob::PooledOrderBook direct_out =
      MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring_out = MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct_out, ring_out, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct_out, ring_out, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  RingCancel(direct_out, ring_out, 1);
  RingAdd(direct_out, ring_out, 6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct_out, ring_out, 3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc);
  RingAdd(direct_out, ring_out, 4, lob::Side::Buy, 97, 10, lob::TimeInForce::Gtc);
  RingCancel(direct_out, ring_out, 2);
  RingAdd(direct_out, ring_out, 7, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);

  lob::PooledOrderBook direct41 =
      MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring41 = MakeBook(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct41, ring41, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct41, ring41, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  RingCancel(direct41, ring41, 1);
  RingAdd(direct41, ring41, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct41, ring41, 6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  RingModify(direct41, ring41, 6, 100, 4);
  RingCancel(direct41, ring41, 6);
  RingModify(direct41, ring41, 1, 100, 10);

  lob::PooledOrderBook direct42 =
      MakeBook(1, 2, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring42 = MakeBook(1, 2, 1, 1000, lob::PooledOrderBook::LadderKind::Ring);
  RingAdd(direct42, ring42, 1, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  RingAdd(direct42, ring42, 2, lob::Side::Buy, 100, 10, lob::TimeInForce::Ioc);
  Measured cap = RingAdd(direct42, ring42, 3, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(cap.result, 3, 3, lob::RejectReason::CapacityExhausted);
}

TEST(E2St12Oracle, Ac44OrderBookIsUnchangedByTheIdTableStory) {
  lob::OrderBook oracle;
  oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  oracle.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  oracle.cancel(1);
  oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  oracle.add(6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ASSERT_TRUE(oracle.find_order(2).has_value());
  EXPECT_EQ(oracle.find_order(2)->remaining, 10u);
  ASSERT_TRUE(oracle.find_order(6).has_value());
  EXPECT_EQ(oracle.find_order(6)->remaining, 10u);
  EXPECT_FALSE(oracle.find_order(1).has_value());
}

TEST(E2St12Oracle, Ac54OrderBookIsUnchangedByTheOracleStory) {
  lob::OrderBook oracle;
  oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  oracle.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  oracle.add(3, lob::Side::Sell, 100, 4, lob::TimeInForce::Gtc);
  ASSERT_TRUE(oracle.find_order(1).has_value());
  EXPECT_EQ(oracle.find_order(1)->remaining, 6u);
  oracle.modify(2, 99, 6);
  oracle.cancel(1);
  ASSERT_TRUE(oracle.find_order(2).has_value());
  EXPECT_EQ(oracle.find_order(2)->remaining, 6u);
  EXPECT_FALSE(oracle.find_order(1).has_value());
}
