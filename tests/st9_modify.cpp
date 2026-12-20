#include "lob/order_book.hpp"

#include <gtest/gtest.h>

#include <variant>

namespace {

void ExpectOnlyRejected(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                        lob::RejectReason reason) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 1u);
  const auto* rejected = std::get_if<lob::Rejected>(&result.events.front());
  ASSERT_NE(rejected, nullptr);
  EXPECT_EQ(rejected->order_id, id);
  EXPECT_EQ(rejected->reason, reason);
}

void ExpectOnlyAccepted(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                        lob::Side side, lob::Price price, lob::Quantity qty) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 1u);
  const auto* accepted = std::get_if<lob::Accepted>(&result.events.front());
  ASSERT_NE(accepted, nullptr);
  EXPECT_EQ(accepted->order_id, id);
  EXPECT_EQ(accepted->side, side);
  EXPECT_EQ(accepted->price, price);
  EXPECT_EQ(accepted->qty, qty);
}

void ExpectOnlyCancelled(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                         lob::Quantity qty) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 1u);
  const auto* cancelled = std::get_if<lob::Cancelled>(&result.events.front());
  ASSERT_NE(cancelled, nullptr);
  EXPECT_EQ(cancelled->order_id, id);
  EXPECT_EQ(cancelled->cancelled_qty, qty);
}

void ExpectOnlyModified(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                        lob::Price old_price, lob::Price new_price, lob::Quantity old_qty,
                        lob::Quantity new_qty, bool priority_preserved) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 1u);
  const auto* modified = std::get_if<lob::Modified>(&result.events.front());
  ASSERT_NE(modified, nullptr);
  EXPECT_EQ(modified->order_id, id);
  EXPECT_EQ(modified->old_price, old_price);
  EXPECT_EQ(modified->new_price, new_price);
  EXPECT_EQ(modified->old_qty, old_qty);
  EXPECT_EQ(modified->new_qty, new_qty);
  EXPECT_EQ(modified->priority_preserved, priority_preserved);
}

void ExpectLevel(const lob::OrderBook::LevelView& level, std::initializer_list<lob::OrderId> ids,
                 lob::Quantity total) {
  ASSERT_EQ(level.orders.size(), ids.size());
  EXPECT_EQ(level.count, ids.size());
  EXPECT_EQ(level.total, total);
  std::size_t index = 0;
  for (lob::OrderId id : ids) {
    EXPECT_EQ(level.orders[index].id, id);
    ++index;
  }
}

}  // namespace

TEST(St9Modify, Ac33ThroughAc36KeepPlaceThenMove) {
  lob::OrderBook book;
  ExpectOnlyAccepted(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc), 1, 1, lob::Side::Buy, 100, 50);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc), 2, 2, lob::Side::Buy, 100, 30);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(book.add(3, lob::Side::Buy, 100, 20, lob::TimeInForce::Gtc), 3, 3, lob::Side::Buy, 100, 20);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyCancelled(book.cancel(3), 4, 3, 20);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(book.add(4, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 5, 4, lob::Side::Buy, 100, 10);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyCancelled(book.cancel(2), 6, 2, 30);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyCancelled(book.cancel(1), 7, 1, 50);
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyModified(book.modify(4, 100, 10), 8, 4, 100, 100, 10, 10, true);
  EXPECT_TRUE(book.check_invariants());
  const lob::OrderBook::LevelView unchanged = book.level_at(lob::Side::Buy, 100);
  ExpectLevel(unchanged, {4}, 10);
  EXPECT_EQ(unchanged.orders.front().remaining, 10u);
  EXPECT_EQ(unchanged.orders.front().filled, 0u);
  EXPECT_EQ(unchanged.orders.front().cancelled, 0u);
  EXPECT_EQ(unchanged.orders.front().original, 10u);

  ExpectOnlyModified(book.modify(4, 100, 6), 9, 4, 100, 100, 10, 6, true);
  EXPECT_TRUE(book.check_invariants());
  const lob::OrderBook::LevelView decreased = book.level_at(lob::Side::Buy, 100);
  ExpectLevel(decreased, {4}, 6);
  EXPECT_EQ(decreased.orders.front().remaining, 6u);
  EXPECT_EQ(decreased.orders.front().filled, 0u);
  EXPECT_EQ(decreased.orders.front().cancelled, 4u);
  EXPECT_EQ(decreased.orders.front().original, 10u);

  ExpectOnlyAccepted(book.add(5, lob::Side::Buy, 100, 15, lob::TimeInForce::Gtc), 10, 5, lob::Side::Buy, 100, 15);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyModified(book.modify(4, 100, 9), 11, 4, 100, 100, 6, 9, false);
  EXPECT_TRUE(book.check_invariants());
  const lob::OrderBook::LevelView moved = book.level_at(lob::Side::Buy, 100);
  ExpectLevel(moved, {5, 4}, 24);
  EXPECT_EQ(moved.orders[1].remaining, 9u);
  EXPECT_EQ(moved.orders[1].filled, 0u);
  EXPECT_EQ(moved.orders[1].cancelled, 4u);
  EXPECT_EQ(moved.orders[1].original, 13u);

  ExpectOnlyModified(book.modify(5, 99, 15), 12, 5, 100, 99, 15, 15, false);
  EXPECT_TRUE(book.check_invariants());
  const lob::OrderBook::LevelView at_99 = book.level_at(lob::Side::Buy, 99);
  ExpectLevel(at_99, {5}, 15);
  EXPECT_EQ(at_99.orders.front().remaining, 15u);
  EXPECT_EQ(at_99.orders.front().filled, 0u);
  EXPECT_EQ(at_99.orders.front().cancelled, 0u);
  ExpectLevel(book.level_at(lob::Side::Buy, 100), {4}, 9);
  ASSERT_TRUE(book.best_bid().has_value());
  EXPECT_EQ(book.best_bid()->price, 100);
}

TEST(St9Modify, Ac41ZeroQuantityPrecedesThePriceCheck) {
  lob::OrderBook book;
  ExpectOnlyRejected(book.modify(7, 100, 0), 1, 7, lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.modify(7, 0, 5), 2, 7, lob::RejectReason::InvalidPrice);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.best_bid().has_value());
}

TEST(St9Modify, RejectsLeaveTheRestingOrderUnchanged) {
  lob::OrderBook book;
  ExpectOnlyAccepted(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 1, lob::Side::Buy, 100, 10);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.modify(1, 100, 0), 2, 1, lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.modify(1, 0, 5), 3, 1, lob::RejectReason::InvalidPrice);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.modify(99, 100, 5), 4, 99, lob::RejectReason::UnknownOrderId);
  EXPECT_TRUE(book.check_invariants());
  const lob::OrderBook::LevelView level = book.level_at(lob::Side::Buy, 100);
  ExpectLevel(level, {1}, 10);
  EXPECT_EQ(level.orders.front().remaining, 10u);
  EXPECT_EQ(level.orders.front().original, 10u);
}
