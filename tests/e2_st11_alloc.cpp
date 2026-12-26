#include "lob/order_book.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdlib>
#include <new>
#include <optional>
#include <type_traits>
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
  for (lob::OrderId id : {lob::OrderId{1}, lob::OrderId{2}, lob::OrderId{3}, lob::OrderId{4}}) {
    ExpectSameFind(pooled.find_order(id), oracle.find_order(id));
  }
  ExpectSameDepth(pooled.depth(lob::Side::Buy, 2), oracle.depth(lob::Side::Buy, 2));
  ExpectSameDepth(pooled.depth(lob::Side::Sell, 2), oracle.depth(lob::Side::Sell, 2));
  ExpectSameLevel(pooled.level_at(lob::Side::Buy, 99), oracle.level_at(lob::Side::Buy, 99));
  ExpectSameLevel(pooled.level_at(lob::Side::Buy, 100), oracle.level_at(lob::Side::Buy, 100));
  ExpectSameLevel(pooled.level_at(lob::Side::Sell, 100), oracle.level_at(lob::Side::Sell, 100));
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
  for (lob::OrderId id : {lob::OrderId{1}, lob::OrderId{2}, lob::OrderId{3}, lob::OrderId{4}}) {
    ExpectSamePooledFind(left.find_order(id), right.find_order(id));
  }
  ExpectSamePooledDepth(left.depth(lob::Side::Buy, 2), right.depth(lob::Side::Buy, 2));
  ExpectSamePooledDepth(left.depth(lob::Side::Sell, 2), right.depth(lob::Side::Sell, 2));
  ExpectSamePooledLevel(left.level_at(lob::Side::Buy, 99), right.level_at(lob::Side::Buy, 99));
  ExpectSamePooledLevel(left.level_at(lob::Side::Buy, 100), right.level_at(lob::Side::Buy, 100));
  ExpectSamePooledLevel(left.level_at(lob::Side::Sell, 100), right.level_at(lob::Side::Sell, 100));
}

lob::PooledOrderBook MakeBook(std::uint64_t max_resting, std::uint64_t max_accepted,
                              lob::PooledOrderBook::LadderKind kind) {
  std::optional<lob::PooledOrderBook> book =
      lob::PooledOrderBook::create(max_resting, max_accepted, 90, 110, kind);
  EXPECT_TRUE(book.has_value());
  return std::move(*book);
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

void RunAc46(lob::PooledOrderBook& pooled, lob::OrderBook& oracle, bool compare_oracle) {
  Measured buy1 = MeasureAdd(pooled, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectNoBookStorage(buy1);
  EXPECT_EQ(buy1.result.sequence, 1u);
  if (compare_oracle) {
    ExpectSameEvents(buy1.result, oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc));
    ExpectSameQueries(pooled, oracle);
  }

  Measured buy2 = MeasureAdd(pooled, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ExpectNoBookStorage(buy2);
  EXPECT_EQ(buy2.result.sequence, 2u);
  if (compare_oracle) {
    ExpectSameEvents(buy2.result, oracle.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc));
    ExpectSameQueries(pooled, oracle);
  }

  Measured sell = MeasureAdd(pooled, 3, lob::Side::Sell, 100, 4, lob::TimeInForce::Gtc);
  ExpectNoBookStorage(sell);
  EXPECT_EQ(sell.result.sequence, 3u);
  ASSERT_EQ(sell.result.events.size(), 2u);
  const auto* trade = std::get_if<lob::Trade>(&sell.result.events[1]);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 1u);
  EXPECT_EQ(trade->qty, 4u);
  EXPECT_EQ(trade->price, 100);
  ASSERT_TRUE(pooled.find_order(1).has_value());
  EXPECT_EQ(pooled.find_order(1)->remaining, 6u);
  if (compare_oracle) {
    ExpectSameEvents(sell.result, oracle.add(3, lob::Side::Sell, 100, 4, lob::TimeInForce::Gtc));
    ExpectSameQueries(pooled, oracle);
  }

  Measured modify = MeasureModify(pooled, 2, 99, 6);
  ExpectNoBookStorage(modify);
  EXPECT_EQ(modify.result.sequence, 4u);
  ASSERT_TRUE(pooled.find_order(2).has_value());
  EXPECT_EQ(pooled.find_order(2)->remaining, 6u);
  const lob::PooledOrderBook::LevelView kept = pooled.level_at(lob::Side::Buy, 99);
  ASSERT_EQ(kept.orders.size(), 1u);
  EXPECT_EQ(kept.orders.front().id, 2u);
  EXPECT_EQ(kept.orders.front().remaining, 6u);
  if (compare_oracle) {
    ExpectSameEvents(modify.result, oracle.modify(2, 99, 6));
    ExpectSameQueries(pooled, oracle);
  }

  Measured cancel = MeasureCancel(pooled, 1);
  ExpectNoBookStorage(cancel);
  EXPECT_EQ(cancel.result.sequence, 5u);
  ASSERT_EQ(cancel.result.events.size(), 1u);
  const auto* cancelled = std::get_if<lob::Cancelled>(&cancel.result.events.front());
  ASSERT_NE(cancelled, nullptr);
  EXPECT_EQ(cancelled->cancelled_qty, 6u);
  EXPECT_FALSE(pooled.find_order(1).has_value());
  ASSERT_TRUE(pooled.best_bid().has_value());
  EXPECT_EQ(pooled.best_bid()->price, 99);
  EXPECT_EQ(pooled.best_bid()->total, 6u);
  EXPECT_EQ(pooled.best_bid()->count, 1u);
  if (compare_oracle) {
    ExpectSameEvents(cancel.result, oracle.cancel(1));
    ExpectSameQueries(pooled, oracle);
  }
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

TEST(E2St11Alloc, Ac45CreateMayAllocateAndFirstCommandIsSequenceOne) {
  EXPECT_FALSE(g_measuring);
  lob::PooledOrderBook book = MakeBook(4, 5, lob::PooledOrderBook::LadderKind::Direct);
  EXPECT_FALSE(g_measuring);
  Measured first = MeasureAdd(book, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_EQ(first.result.sequence, 1u);
  ExpectNoBookStorage(first);
}

TEST(E2St11Alloc, Ac46RestMatchModifyAndCancelAllocateNoBookStorage) {
  lob::PooledOrderBook pooled = MakeBook(4, 5, lob::PooledOrderBook::LadderKind::Direct);
  lob::OrderBook oracle;
  RunAc46(pooled, oracle, true);
}

TEST(E2St11Alloc, Ac47QueriesMayAllocateAndLeaveTheSequence) {
  lob::PooledOrderBook pooled = MakeBook(4, 5, lob::PooledOrderBook::LadderKind::Direct);
  lob::OrderBook oracle;
  RunAc46(pooled, oracle, true);

  const std::vector<lob::PooledOrderBook::Quote> depth = pooled.depth(lob::Side::Buy, 2);
  const lob::PooledOrderBook::LevelView level = pooled.level_at(lob::Side::Buy, 99);
  const std::vector<lob::OrderBook::Quote> oracle_depth = oracle.depth(lob::Side::Buy, 2);
  const lob::OrderBook::LevelView oracle_level = oracle.level_at(lob::Side::Buy, 99);
  ExpectSameDepth(depth, oracle_depth);
  ExpectSameLevel(level, oracle_level);
  ASSERT_EQ(level.orders.size(), 1u);
  EXPECT_EQ(level.orders.front().id, 2u);
  EXPECT_EQ(level.orders.front().remaining, 6u);
  ASSERT_TRUE(pooled.find_order(2).has_value());
  EXPECT_EQ(pooled.find_order(2)->remaining, 6u);
  ASSERT_TRUE(pooled.best_bid().has_value());
  EXPECT_EQ(pooled.best_bid()->price, 99);
  EXPECT_EQ(pooled.best_bid()->total, 6u);
  EXPECT_EQ(pooled.best_bid()->count, 1u);
  ExpectSameQueries(pooled, oracle);

  Measured next = MeasureAdd(pooled, 4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  EXPECT_EQ(next.result.sequence, 6u);
}

TEST(E2St11Alloc, Ac48SharedRejectMatchesOrderBook) {
  lob::PooledOrderBook pooled = MakeBook(4, 5, lob::PooledOrderBook::LadderKind::Direct);
  lob::OrderBook oracle;
  RunAc46(pooled, oracle, true);
  (void)pooled.depth(lob::Side::Buy, 2);
  (void)pooled.level_at(lob::Side::Buy, 99);

  Measured reject = MeasureAdd(pooled, 4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectNoBookStorage(reject);
  EXPECT_EQ(reject.result.sequence, 6u);
  ASSERT_EQ(reject.result.events.size(), 1u);
  const auto* rejected = std::get_if<lob::Rejected>(&reject.result.events.front());
  ASSERT_NE(rejected, nullptr);
  EXPECT_EQ(rejected->reason, lob::RejectReason::InvalidQuantity);
  ASSERT_TRUE(pooled.find_order(2).has_value());
  EXPECT_EQ(pooled.find_order(2)->remaining, 6u);
  ExpectSameEvents(reject.result, oracle.add(4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc));
  ExpectSameQueries(pooled, oracle);
}

TEST(E2St11Alloc, Ac49PriceOutsideWindowIsNotCompared) {
  lob::PooledOrderBook pooled = MakeBook(4, 5, lob::PooledOrderBook::LadderKind::Direct);
  lob::OrderBook oracle;
  RunAc46(pooled, oracle, false);
  Measured reject = MeasureAdd(pooled, 4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  EXPECT_EQ(reject.result.sequence, 6u);

  Measured outside = MeasureAdd(pooled, 4, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  ExpectNoBookStorage(outside);
  EXPECT_EQ(outside.result.sequence, 7u);
  ASSERT_EQ(outside.result.events.size(), 1u);
  const auto* rejected = std::get_if<lob::Rejected>(&outside.result.events.front());
  ASSERT_NE(rejected, nullptr);
  EXPECT_EQ(rejected->reason, lob::RejectReason::PriceOutsideWindow);
  EXPECT_FALSE(pooled.find_order(4).has_value());
  ASSERT_TRUE(pooled.best_bid().has_value());
  EXPECT_EQ(pooled.best_bid()->price, 99);
  EXPECT_EQ(pooled.best_bid()->total, 6u);
  EXPECT_EQ(pooled.best_bid()->count, 1u);

  Measured modify = MeasureModify(pooled, 2, 89, 6);
  ExpectNoBookStorage(modify);
  EXPECT_EQ(modify.result.sequence, 8u);
  ASSERT_EQ(modify.result.events.size(), 1u);
  const auto* modify_reject = std::get_if<lob::Rejected>(&modify.result.events.front());
  ASSERT_NE(modify_reject, nullptr);
  EXPECT_EQ(modify_reject->reason, lob::RejectReason::PriceOutsideWindow);
  ASSERT_TRUE(pooled.find_order(2).has_value());
  EXPECT_EQ(pooled.find_order(2)->price, 99);
  EXPECT_EQ(pooled.find_order(2)->remaining, 6u);
}

TEST(E2St11Alloc, Ac50CapacityExhaustedIsNotCompared) {
  lob::PooledOrderBook book = MakeBook(1, 2, lob::PooledOrderBook::LadderKind::Direct);
  Measured first = MeasureAdd(book, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectNoBookStorage(first);
  EXPECT_EQ(first.result.sequence, 1u);

  Measured reject = MeasureAdd(book, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ExpectNoBookStorage(reject);
  EXPECT_EQ(reject.result.sequence, 2u);
  ASSERT_EQ(reject.result.events.size(), 1u);
  const auto* rejected = std::get_if<lob::Rejected>(&reject.result.events.front());
  ASSERT_NE(rejected, nullptr);
  EXPECT_EQ(rejected->reason, lob::RejectReason::CapacityExhausted);
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 10u);
  EXPECT_FALSE(book.find_order(2).has_value());
}

TEST(E2St11Alloc, Ac51RingMatchesDirect) {
  lob::PooledOrderBook direct = MakeBook(4, 5, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring = MakeBook(4, 5, lob::PooledOrderBook::LadderKind::Ring);
  ExpectSamePooledQueries(direct, ring);

  Measured direct_buy1 = MeasureAdd(direct, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  Measured ring_buy1 = MeasureAdd(ring, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(direct_buy1.result, ring_buy1.result);
  EXPECT_EQ(direct_buy1.book_storage, ring_buy1.book_storage);
  ExpectNoBookStorage(ring_buy1);
  EXPECT_EQ(ring_buy1.result.sequence, 1u);
  ExpectSamePooledQueries(direct, ring);

  Measured direct_buy2 = MeasureAdd(direct, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  Measured ring_buy2 = MeasureAdd(ring, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(direct_buy2.result, ring_buy2.result);
  EXPECT_EQ(direct_buy2.book_storage, ring_buy2.book_storage);
  ExpectNoBookStorage(ring_buy2);
  ExpectSamePooledQueries(direct, ring);

  Measured direct_sell = MeasureAdd(direct, 3, lob::Side::Sell, 100, 4, lob::TimeInForce::Gtc);
  Measured ring_sell = MeasureAdd(ring, 3, lob::Side::Sell, 100, 4, lob::TimeInForce::Gtc);
  ExpectSameEvents(direct_sell.result, ring_sell.result);
  EXPECT_EQ(direct_sell.book_storage, ring_sell.book_storage);
  ExpectNoBookStorage(ring_sell);
  ExpectSamePooledQueries(direct, ring);

  Measured direct_modify = MeasureModify(direct, 2, 99, 6);
  Measured ring_modify = MeasureModify(ring, 2, 99, 6);
  ExpectSameEvents(direct_modify.result, ring_modify.result);
  EXPECT_EQ(direct_modify.book_storage, ring_modify.book_storage);
  ExpectNoBookStorage(ring_modify);
  ExpectSamePooledQueries(direct, ring);

  Measured direct_cancel = MeasureCancel(direct, 1);
  Measured ring_cancel = MeasureCancel(ring, 1);
  ExpectSameEvents(direct_cancel.result, ring_cancel.result);
  EXPECT_EQ(direct_cancel.book_storage, ring_cancel.book_storage);
  ExpectNoBookStorage(ring_cancel);
  ExpectSamePooledQueries(direct, ring);

  const std::vector<lob::PooledOrderBook::Quote> direct_depth = direct.depth(lob::Side::Buy, 2);
  const std::vector<lob::PooledOrderBook::Quote> ring_depth = ring.depth(lob::Side::Buy, 2);
  ExpectSamePooledDepth(direct_depth, ring_depth);
  ExpectSamePooledLevel(direct.level_at(lob::Side::Buy, 99), ring.level_at(lob::Side::Buy, 99));
  ExpectSamePooledQueries(direct, ring);

  Measured direct_qty = MeasureAdd(direct, 4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  Measured ring_qty = MeasureAdd(ring, 4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectSameEvents(direct_qty.result, ring_qty.result);
  EXPECT_EQ(direct_qty.book_storage, ring_qty.book_storage);
  ExpectNoBookStorage(ring_qty);
  EXPECT_EQ(ring_qty.result.sequence, 6u);
  ExpectSamePooledQueries(direct, ring);

  Measured direct_outside = MeasureAdd(direct, 4, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  Measured ring_outside = MeasureAdd(ring, 4, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(direct_outside.result, ring_outside.result);
  EXPECT_EQ(direct_outside.book_storage, ring_outside.book_storage);
  ExpectNoBookStorage(ring_outside);
  EXPECT_EQ(ring_outside.result.sequence, 7u);
  ExpectSamePooledQueries(direct, ring);

  Measured direct_modify_out = MeasureModify(direct, 2, 89, 6);
  Measured ring_modify_out = MeasureModify(ring, 2, 89, 6);
  ExpectSameEvents(direct_modify_out.result, ring_modify_out.result);
  EXPECT_EQ(direct_modify_out.book_storage, ring_modify_out.book_storage);
  ExpectNoBookStorage(ring_modify_out);
  EXPECT_EQ(ring_modify_out.result.sequence, 8u);
  ExpectSamePooledQueries(direct, ring);

  lob::PooledOrderBook direct_cap = MakeBook(1, 2, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring_cap = MakeBook(1, 2, lob::PooledOrderBook::LadderKind::Ring);
  Measured direct_rest = MeasureAdd(direct_cap, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  Measured ring_rest = MeasureAdd(ring_cap, 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(direct_rest.result, ring_rest.result);
  EXPECT_EQ(direct_rest.book_storage, ring_rest.book_storage);
  ExpectNoBookStorage(ring_rest);
  ExpectSamePooledQueries(direct_cap, ring_cap);
  Measured direct_full = MeasureAdd(direct_cap, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  Measured ring_full = MeasureAdd(ring_cap, 2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(direct_full.result, ring_full.result);
  EXPECT_EQ(direct_full.book_storage, ring_full.book_storage);
  ExpectNoBookStorage(ring_full);
  EXPECT_EQ(ring_full.result.sequence, 2u);
  ExpectSamePooledQueries(direct_cap, ring_cap);
}
