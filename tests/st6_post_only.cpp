#include "lob/order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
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

void ExpectAccepted(const lob::Event& event, lob::OrderId id, lob::Side side, lob::Price price,
                    lob::Quantity qty, lob::TimeInForce tif) {
  const auto* accepted = std::get_if<lob::Accepted>(&event);
  ASSERT_NE(accepted, nullptr);
  EXPECT_EQ(accepted->order_id, id);
  EXPECT_EQ(accepted->side, side);
  EXPECT_EQ(accepted->price, price);
  EXPECT_EQ(accepted->qty, qty);
  EXPECT_EQ(accepted->time_in_force, tif);
}

void AddThroughAc15(lob::OrderBook& book) {
  book.add(1, lob::Side::Sell, 100, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(2, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(3, lob::Side::Buy, 100, 50, lob::TimeInForce::Ioc);
  EXPECT_TRUE(book.check_invariants());
  book.add(4, lob::Side::Buy, 105, 50, lob::TimeInForce::Fok);
  EXPECT_TRUE(book.check_invariants());
  book.add(5, lob::Side::Buy, 105, 40, lob::TimeInForce::Fok);
  EXPECT_TRUE(book.check_invariants());
}

}  // namespace

TEST(St6PostOnly, Ac16AndAc17ThenRejectedIdCanBeAddedLater) {
  lob::OrderBook book;
  AddThroughAc15(book);
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());

  const lob::CommandResult rested = book.add(6, lob::Side::Sell, 110, 15, lob::TimeInForce::PostOnly);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(rested.sequence, 6u);
  ASSERT_EQ(rested.events.size(), 1u);
  ExpectAccepted(rested.events[0], 6, lob::Side::Sell, 110, 15, lob::TimeInForce::PostOnly);

  const lob::OrderBook::LevelView ask_110 = book.level_at(lob::Side::Sell, 110);
  ASSERT_EQ(ask_110.orders.size(), 1u);
  EXPECT_EQ(ask_110.orders[0].id, 6u);
  EXPECT_EQ(ask_110.orders[0].remaining, 15u);
  EXPECT_EQ(ask_110.orders[0].filled, 0u);
  EXPECT_EQ(ask_110.orders[0].cancelled, 0u);
  EXPECT_EQ(ask_110.total, 15u);
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_EQ(book.best_ask()->price, 110);

  ExpectOnlyRejected(book.add(7, lob::Side::Buy, 110, 10, lob::TimeInForce::PostOnly), 7, 7,
                     lob::RejectReason::PostOnlyWouldCross);
  EXPECT_TRUE(book.check_invariants());
  const lob::OrderBook::LevelView ask_after = book.level_at(lob::Side::Sell, 110);
  ASSERT_EQ(ask_after.orders.size(), 1u);
  EXPECT_EQ(ask_after.orders[0].id, 6u);
  EXPECT_EQ(ask_after.orders[0].remaining, 15u);
  EXPECT_EQ(ask_after.orders[0].filled, 0u);

  const lob::CommandResult reused = book.add(7, lob::Side::Buy, 100, 10, lob::TimeInForce::PostOnly);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(reused.sequence, 8u);
  ASSERT_EQ(reused.events.size(), 1u);
  ExpectAccepted(reused.events[0], 7, lob::Side::Buy, 100, 10, lob::TimeInForce::PostOnly);
  const lob::OrderBook::LevelView bid_100 = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(bid_100.orders.size(), 1u);
  EXPECT_EQ(bid_100.orders[0].id, 7u);
  EXPECT_EQ(bid_100.orders[0].remaining, 10u);
  EXPECT_EQ(book.level_at(lob::Side::Sell, 110).orders[0].remaining, 15u);
}

TEST(St6PostOnly, Ac23JoinsTheTail) {
  lob::OrderBook book;
  book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult joined = book.add(2, lob::Side::Buy, 100, 5, lob::TimeInForce::PostOnly);
  EXPECT_TRUE(book.check_invariants());

  ASSERT_EQ(joined.events.size(), 1u);
  ExpectAccepted(joined.events[0], 2, lob::Side::Buy, 100, 5, lob::TimeInForce::PostOnly);
  const lob::OrderBook::LevelView bid_100 = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(bid_100.orders.size(), 2u);
  EXPECT_EQ(bid_100.orders[0].id, 1u);
  EXPECT_EQ(bid_100.orders[0].remaining, 10u);
  EXPECT_EQ(bid_100.orders[1].id, 2u);
  EXPECT_EQ(bid_100.orders[1].remaining, 5u);
  EXPECT_EQ(bid_100.orders[1].filled, 0u);
  EXPECT_EQ(bid_100.orders[1].cancelled, 0u);
  EXPECT_EQ(bid_100.total, 15u);
  EXPECT_FALSE(book.best_ask().has_value());
}

TEST(St6PostOnly, Ac24SellAtTheBestBidIsRejected) {
  lob::OrderBook book;
  book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.add(2, lob::Side::Sell, 100, 10, lob::TimeInForce::PostOnly), 2, 2,
                     lob::RejectReason::PostOnlyWouldCross);
  EXPECT_TRUE(book.check_invariants());

  const lob::OrderBook::LevelView bid_100 = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(bid_100.orders.size(), 1u);
  EXPECT_EQ(bid_100.orders[0].id, 1u);
  EXPECT_EQ(bid_100.orders[0].remaining, 10u);
  EXPECT_EQ(bid_100.orders[0].filled, 0u);
  EXPECT_FALSE(book.best_ask().has_value());
}

TEST(St6PostOnly, BuyBelowTheBestAskRests) {
  lob::OrderBook book;
  book.add(1, lob::Side::Sell, 105, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult rested = book.add(2, lob::Side::Buy, 100, 5, lob::TimeInForce::PostOnly);
  EXPECT_TRUE(book.check_invariants());

  ASSERT_EQ(rested.events.size(), 1u);
  ExpectAccepted(rested.events[0], 2, lob::Side::Buy, 100, 5, lob::TimeInForce::PostOnly);
  const lob::OrderBook::LevelView bid_100 = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(bid_100.orders.size(), 1u);
  EXPECT_EQ(bid_100.orders[0].remaining, 5u);
  EXPECT_EQ(book.level_at(lob::Side::Sell, 105).orders[0].remaining, 10u);
  ASSERT_TRUE(book.best_bid().has_value());
  EXPECT_EQ(book.best_bid()->price, 100);
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_EQ(book.best_ask()->price, 105);
}

TEST(St6PostOnly, SellAboveTheBestBidRests) {
  lob::OrderBook book;
  book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult rested = book.add(2, lob::Side::Sell, 105, 5, lob::TimeInForce::PostOnly);
  EXPECT_TRUE(book.check_invariants());

  ASSERT_EQ(rested.events.size(), 1u);
  ExpectAccepted(rested.events[0], 2, lob::Side::Sell, 105, 5, lob::TimeInForce::PostOnly);
  EXPECT_EQ(book.level_at(lob::Side::Buy, 100).orders[0].remaining, 10u);
  const lob::OrderBook::LevelView ask_105 = book.level_at(lob::Side::Sell, 105);
  ASSERT_EQ(ask_105.orders.size(), 1u);
  EXPECT_EQ(ask_105.orders[0].remaining, 5u);
  ASSERT_TRUE(book.best_bid().has_value());
  EXPECT_EQ(book.best_bid()->price, 100);
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_EQ(book.best_ask()->price, 105);
}

TEST(St6PostOnly, QuantityAndPriceRejectsPrecedeTheCrossCheck) {
  lob::OrderBook book;
  ExpectOnlyRejected(book.add(1, lob::Side::Buy, 100, 0, lob::TimeInForce::PostOnly), 1, 1,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.add(2, lob::Side::Sell, 0, 10, lob::TimeInForce::PostOnly), 2, 2,
                     lob::RejectReason::InvalidPrice);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
}

TEST(St6PostOnly, RestingIdSubmittedAsPostOnlyDoesNotTrade) {
  lob::OrderBook book;
  book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.add(1, lob::Side::Sell, 100, 10, lob::TimeInForce::PostOnly), 2, 1,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(book.check_invariants());

  const lob::OrderBook::LevelView bid_100 = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(bid_100.orders.size(), 1u);
  EXPECT_EQ(bid_100.orders[0].id, 1u);
  EXPECT_EQ(bid_100.orders[0].remaining, 10u);
  EXPECT_EQ(bid_100.orders[0].filled, 0u);
}
