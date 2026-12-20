#include "lob/order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <variant>
#include <vector>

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
  EXPECT_EQ(accepted->time_in_force, lob::TimeInForce::Gtc);
}

void ExpectOrder(const lob::OrderBook::OrderView& order, lob::OrderId id, lob::Quantity original) {
  EXPECT_EQ(order.id, id);
  EXPECT_EQ(order.original, original);
  EXPECT_EQ(order.remaining, original);
  EXPECT_EQ(order.filled, 0u);
  EXPECT_EQ(order.cancelled, 0u);
  EXPECT_GT(order.remaining, 0u);
  EXPECT_EQ(order.filled + order.remaining + order.cancelled, order.original);
}

void ExpectLevel(const lob::OrderBook& book, lob::Side side, lob::Price price,
                 const std::vector<std::pair<lob::OrderId, lob::Quantity>>& expected) {
  const lob::OrderBook::LevelView level = book.level_at(side, price);
  ASSERT_EQ(level.orders.size(), expected.size());
  lob::Quantity sum = 0;
  for (std::size_t i = 0; i < expected.size(); ++i) {
    ExpectOrder(level.orders[i], expected[i].first, expected[i].second);
    sum += level.orders[i].remaining;
  }
  EXPECT_EQ(level.count, level.orders.size());
  EXPECT_EQ(level.total, sum);
}

void AddThroughAc4(lob::OrderBook& book) {
  book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(3, lob::Side::Buy, 102, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(4, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
}

}  // namespace

TEST(St2Rest, Ac1ThroughAc4RestWithoutCrossing) {
  lob::OrderBook book;

  ExpectOnlyAccepted(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc), 1, 1, lob::Side::Buy,
                     100, 50);
  EXPECT_TRUE(book.check_invariants());
  ASSERT_TRUE(book.best_bid().has_value());
  EXPECT_EQ(book.best_bid()->price, 100);
  EXPECT_FALSE(book.best_ask().has_value());
  ExpectLevel(book, lob::Side::Buy, 100, {{1, 50}});
  ExpectLevel(book, lob::Side::Sell, 105, {});

  ExpectOnlyAccepted(book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc), 2, 2, lob::Side::Buy,
                     100, 30);
  EXPECT_TRUE(book.check_invariants());
  ASSERT_TRUE(book.best_bid().has_value());
  EXPECT_EQ(book.best_bid()->price, 100);
  ExpectLevel(book, lob::Side::Buy, 100, {{1, 50}, {2, 30}});

  ExpectOnlyAccepted(book.add(3, lob::Side::Buy, 102, 20, lob::TimeInForce::Gtc), 3, 3, lob::Side::Buy,
                     102, 20);
  EXPECT_TRUE(book.check_invariants());
  ASSERT_TRUE(book.best_bid().has_value());
  EXPECT_EQ(book.best_bid()->price, 102);
  ExpectLevel(book, lob::Side::Buy, 102, {{3, 20}});
  ExpectLevel(book, lob::Side::Buy, 100, {{1, 50}, {2, 30}});

  const lob::CommandResult fourth = book.add(4, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(fourth, 4, 4, lob::Side::Sell, 105, 40);
  EXPECT_FALSE(std::holds_alternative<lob::Trade>(fourth.events.front()));
  ExpectLevel(book, lob::Side::Sell, 105, {{4, 40}});
  ASSERT_TRUE(book.best_bid().has_value());
  EXPECT_EQ(book.best_bid()->price, 102);
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_EQ(book.best_ask()->price, 105);
  ASSERT_TRUE(book.best_bid().has_value());
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_LT(book.best_bid()->price, book.best_ask()->price);
}

TEST(St2Rest, ZeroQuantityAfterARestLeavesTheBookUnchanged) {
  lob::OrderBook book;
  AddThroughAc4(book);
  const lob::OrderBook::LevelView bid_102 = book.level_at(lob::Side::Buy, 102);
  const lob::OrderBook::LevelView bid_100 = book.level_at(lob::Side::Buy, 100);
  const lob::OrderBook::LevelView ask_105 = book.level_at(lob::Side::Sell, 105);

  ExpectOnlyRejected(book.add(7, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 5, 7,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());

  EXPECT_EQ(book.level_at(lob::Side::Buy, 102).orders.size(), bid_102.orders.size());
  EXPECT_EQ(book.level_at(lob::Side::Buy, 102).total, bid_102.total);
  EXPECT_EQ(book.level_at(lob::Side::Buy, 102).count, bid_102.count);
  EXPECT_EQ(book.level_at(lob::Side::Buy, 100).orders.size(), bid_100.orders.size());
  EXPECT_EQ(book.level_at(lob::Side::Buy, 100).total, bid_100.total);
  EXPECT_EQ(book.level_at(lob::Side::Buy, 100).count, bid_100.count);
  EXPECT_EQ(book.level_at(lob::Side::Sell, 105).orders.size(), ask_105.orders.size());
  EXPECT_EQ(book.level_at(lob::Side::Sell, 105).total, ask_105.total);
  EXPECT_EQ(book.level_at(lob::Side::Sell, 105).count, ask_105.count);
  ExpectLevel(book, lob::Side::Buy, 102, {{3, 20}});
  ExpectLevel(book, lob::Side::Buy, 100, {{1, 50}, {2, 30}});
  ExpectLevel(book, lob::Side::Sell, 105, {{4, 40}});
}

TEST(St2Rest, RejectedIdCanRestLater) {
  lob::OrderBook book;
  ExpectOnlyRejected(book.add(9, lob::Side::Buy, 0, 10, lob::TimeInForce::Gtc), 1, 9,
                     lob::RejectReason::InvalidPrice);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.best_bid().has_value());
  ExpectLevel(book, lob::Side::Buy, 100, {});

  ExpectOnlyAccepted(book.add(9, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 2, 9, lob::Side::Buy,
                     100, 10);
  EXPECT_TRUE(book.check_invariants());
  ExpectLevel(book, lob::Side::Buy, 100, {{9, 10}});
}

TEST(St2Rest, RestingIdIsRejectedAsDuplicate) {
  lob::OrderBook book;
  ExpectOnlyAccepted(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc), 1, 1, lob::Side::Buy,
                     100, 50);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc), 2, 1,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(book.check_invariants());
  ExpectLevel(book, lob::Side::Buy, 100, {{1, 50}});
}

TEST(St2Rest, BuyBelowTheBestAskRestsAtItsPrice) {
  lob::OrderBook book;
  AddThroughAc4(book);

  const lob::CommandResult added = book.add(6, lob::Side::Buy, 104, 15, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(added, 5, 6, lob::Side::Buy, 104, 15);
  EXPECT_FALSE(std::holds_alternative<lob::Trade>(added.events.front()));
  ExpectLevel(book, lob::Side::Buy, 104, {{6, 15}});
  ExpectLevel(book, lob::Side::Buy, 102, {{3, 20}});
  ExpectLevel(book, lob::Side::Sell, 105, {{4, 40}});
  ASSERT_TRUE(book.best_bid().has_value());
  EXPECT_EQ(book.best_bid()->price, 104);
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_EQ(book.best_ask()->price, 105);
}
