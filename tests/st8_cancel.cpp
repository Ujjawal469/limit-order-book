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

TEST(St8Cancel, Ac30ThroughAc32CancelTailMiddleAndHead) {
  lob::OrderBook book;
  ExpectOnlyAccepted(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc), 1, 1, lob::Side::Buy, 100, 50);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc), 2, 2, lob::Side::Buy, 100, 30);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(book.add(3, lob::Side::Buy, 100, 20, lob::TimeInForce::Gtc), 3, 3, lob::Side::Buy, 100, 20);
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyCancelled(book.cancel(3), 4, 3, 20);
  EXPECT_TRUE(book.check_invariants());
  ExpectLevel(book.level_at(lob::Side::Buy, 100), {1, 2}, 80);

  ExpectOnlyAccepted(book.add(4, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 5, 4, lob::Side::Buy, 100, 10);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyCancelled(book.cancel(2), 6, 2, 30);
  EXPECT_TRUE(book.check_invariants());
  ExpectLevel(book.level_at(lob::Side::Buy, 100), {1, 4}, 60);

  ExpectOnlyCancelled(book.cancel(1), 7, 1, 50);
  EXPECT_TRUE(book.check_invariants());
  const lob::OrderBook::LevelView level = book.level_at(lob::Side::Buy, 100);
  ExpectLevel(level, {4}, 10);
  EXPECT_EQ(level.orders.front().remaining, 10u);
  EXPECT_EQ(level.orders.front().filled, 0u);
  EXPECT_EQ(level.orders.front().cancelled, 0u);

  ExpectOnlyRejected(book.cancel(1), 8, 1, lob::RejectReason::UnknownOrderId);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.cancel(99), 9, 99, lob::RejectReason::UnknownOrderId);
  EXPECT_TRUE(book.check_invariants());
  ExpectLevel(book.level_at(lob::Side::Buy, 100), {4}, 10);
}

TEST(St8Cancel, Ac45CancelledIdStaysDuplicate) {
  lob::OrderBook book;
  book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(3, lob::Side::Buy, 100, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.cancel(3);
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyRejected(book.add(3, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 5, 3,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(book.check_invariants());
  ExpectLevel(book.level_at(lob::Side::Buy, 100), {1, 2}, 80);
}

TEST(St8Cancel, LastOrderRemovesTheLevel) {
  lob::OrderBook book;
  book.add(4, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyCancelled(book.cancel(4), 2, 4, 10);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.best_bid().has_value());
  ExpectLevel(book.level_at(lob::Side::Buy, 100), {}, 0);
}

TEST(St8Cancel, CancelMiddleAskLeavesTheOthersInOrder) {
  lob::OrderBook book;
  book.add(1, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(2, lob::Side::Sell, 100, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(3, lob::Side::Sell, 100, 30, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyCancelled(book.cancel(2), 4, 2, 20);
  EXPECT_TRUE(book.check_invariants());
  ExpectLevel(book.level_at(lob::Side::Sell, 100), {1, 3}, 40);
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_EQ(book.best_ask()->price, 100);
}

TEST(St8Cancel, UnknownOnAnEmptyBook) {
  lob::OrderBook book;
  ExpectOnlyRejected(book.cancel(1), 1, 1, lob::RejectReason::UnknownOrderId);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
}

TEST(St8Cancel, CancelFilledIdDoesNotChangeTheBook) {
  lob::OrderBook book;
  book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult sell = book.add(2, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(sell.sequence, 2u);
  ASSERT_EQ(sell.events.size(), 2u);
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());

  ExpectOnlyRejected(book.cancel(2), 3, 2, lob::RejectReason::UnknownOrderId);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
}
