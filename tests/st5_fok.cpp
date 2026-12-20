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

void ExpectTrade(const lob::Event& event, lob::OrderId maker, lob::OrderId taker, lob::Side taker_side,
                 lob::Price price, lob::Quantity qty, lob::Quantity maker_remaining,
                 lob::Quantity taker_remaining) {
  const auto* trade = std::get_if<lob::Trade>(&event);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, maker);
  EXPECT_EQ(trade->taker_id, taker);
  EXPECT_EQ(trade->taker_side, taker_side);
  EXPECT_EQ(trade->price, price);
  EXPECT_EQ(trade->qty, qty);
  EXPECT_EQ(trade->maker_remaining, maker_remaining);
  EXPECT_EQ(trade->taker_remaining, taker_remaining);
}

void ExpectAbsent(const lob::OrderBook& book, lob::Side side, lob::Price price) {
  const lob::OrderBook::LevelView level = book.level_at(side, price);
  EXPECT_TRUE(level.orders.empty());
  EXPECT_EQ(level.total, 0u);
  EXPECT_EQ(level.count, 0u);
}

bool Contains(const lob::OrderBook& book, lob::Side side, lob::Price price, lob::OrderId id) {
  for (const lob::OrderBook::OrderView& order : book.level_at(side, price).orders) {
    if (order.id == id) {
      return true;
    }
  }
  return false;
}

void AddAc13Book(lob::OrderBook& book) {
  book.add(1, lob::Side::Sell, 100, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(2, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(3, lob::Side::Buy, 100, 50, lob::TimeInForce::Ioc);
  EXPECT_TRUE(book.check_invariants());
}

}  // namespace

TEST(St5Fok, Ac14AndAc15ThenFilledIdStaysDuplicate) {
  lob::OrderBook book;
  AddAc13Book(book);
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_EQ(book.best_ask()->price, 105);

  ExpectOnlyRejected(book.add(4, lob::Side::Buy, 105, 50, lob::TimeInForce::Fok), 4, 4,
                     lob::RejectReason::FokInsufficientLiquidity);
  EXPECT_TRUE(book.check_invariants());

  const lob::OrderBook::LevelView ask_after_reject = book.level_at(lob::Side::Sell, 105);
  ASSERT_EQ(ask_after_reject.orders.size(), 1u);
  EXPECT_EQ(ask_after_reject.orders[0].id, 2u);
  EXPECT_EQ(ask_after_reject.orders[0].remaining, 40u);
  EXPECT_FALSE(book.best_bid().has_value());

  const lob::CommandResult filled = book.add(5, lob::Side::Buy, 105, 40, lob::TimeInForce::Fok);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(filled.sequence, 5u);
  ASSERT_EQ(filled.events.size(), 2u);
  ExpectAccepted(filled.events[0], 5, lob::Side::Buy, 105, 40, lob::TimeInForce::Fok);
  ExpectTrade(filled.events[1], 2, 5, lob::Side::Buy, 105, 40, 0, 0);
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
  ExpectAbsent(book, lob::Side::Sell, 105);
  ExpectAbsent(book, lob::Side::Buy, 105);

  ExpectOnlyRejected(book.add(5, lob::Side::Buy, 105, 40, lob::TimeInForce::Fok), 6, 5,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
}

TEST(St5Fok, RejectedFokIdCanBeAddedLater) {
  lob::OrderBook book;
  AddAc13Book(book);
  ExpectOnlyRejected(book.add(4, lob::Side::Buy, 105, 50, lob::TimeInForce::Fok), 4, 4,
                     lob::RejectReason::FokInsufficientLiquidity);
  EXPECT_TRUE(book.check_invariants());

  const lob::CommandResult reused = book.add(4, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(reused.sequence, 5u);
  ASSERT_EQ(reused.events.size(), 1u);
  ExpectAccepted(reused.events[0], 4, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);

  const lob::OrderBook::LevelView bid_100 = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(bid_100.orders.size(), 1u);
  EXPECT_EQ(bid_100.orders[0].id, 4u);
  EXPECT_EQ(bid_100.orders[0].remaining, 10u);
  const lob::OrderBook::LevelView ask_105 = book.level_at(lob::Side::Sell, 105);
  ASSERT_EQ(ask_105.orders.size(), 1u);
  EXPECT_EQ(ask_105.orders[0].id, 2u);
  EXPECT_EQ(ask_105.orders[0].remaining, 40u);
}

TEST(St5Fok, Ac21PartialMakerStaysAtTheHead) {
  lob::OrderBook book;
  book.add(1, lob::Side::Sell, 100, 30, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult fok = book.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Fok);
  EXPECT_TRUE(book.check_invariants());

  ASSERT_EQ(fok.events.size(), 2u);
  ExpectAccepted(fok.events[0], 2, lob::Side::Buy, 100, 10, lob::TimeInForce::Fok);
  ExpectTrade(fok.events[1], 1, 2, lob::Side::Buy, 100, 10, 20, 0);

  const lob::OrderBook::LevelView ask_100 = book.level_at(lob::Side::Sell, 100);
  ASSERT_EQ(ask_100.orders.size(), 1u);
  EXPECT_EQ(ask_100.orders[0].id, 1u);
  EXPECT_EQ(ask_100.orders[0].remaining, 20u);
  EXPECT_EQ(ask_100.orders[0].filled, 10u);
  EXPECT_EQ(ask_100.orders[0].cancelled, 0u);
  EXPECT_EQ(ask_100.total, 20u);
  ExpectAbsent(book, lob::Side::Buy, 100);
  EXPECT_FALSE(Contains(book, lob::Side::Sell, 100, 2));
}

TEST(St5Fok, Ac22EmptyBookRejectsAndTheIdCanRestLater) {
  lob::OrderBook book;
  ExpectOnlyRejected(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Fok), 1, 1,
                     lob::RejectReason::FokInsufficientLiquidity);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());

  const lob::CommandResult rested = book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  ASSERT_EQ(rested.events.size(), 1u);
  ExpectAccepted(rested.events[0], 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::OrderBook::LevelView bid_100 = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(bid_100.orders.size(), 1u);
  EXPECT_EQ(bid_100.orders[0].remaining, 10u);
}

TEST(St5Fok, SellAboveTheBestBidDoesNotCross) {
  lob::OrderBook book;
  book.add(1, lob::Side::Buy, 100, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.add(2, lob::Side::Sell, 101, 10, lob::TimeInForce::Fok), 2, 2,
                     lob::RejectReason::FokInsufficientLiquidity);
  EXPECT_TRUE(book.check_invariants());

  const lob::OrderBook::LevelView bid_100 = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(bid_100.orders.size(), 1u);
  EXPECT_EQ(bid_100.orders[0].id, 1u);
  EXPECT_EQ(bid_100.orders[0].remaining, 20u);
  ASSERT_TRUE(book.best_bid().has_value());
  EXPECT_EQ(book.best_bid()->price, 100);
}

TEST(St5Fok, SellEqualToTheBestBidFillsAndDoesNotRest) {
  lob::OrderBook book;
  book.add(1, lob::Side::Buy, 100, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult fok = book.add(2, lob::Side::Sell, 100, 20, lob::TimeInForce::Fok);
  EXPECT_TRUE(book.check_invariants());

  ASSERT_EQ(fok.events.size(), 2u);
  ExpectAccepted(fok.events[0], 2, lob::Side::Sell, 100, 20, lob::TimeInForce::Fok);
  ExpectTrade(fok.events[1], 1, 2, lob::Side::Sell, 100, 20, 0, 0);
  ExpectAbsent(book, lob::Side::Buy, 100);
  ExpectAbsent(book, lob::Side::Sell, 100);
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
}

TEST(St5Fok, QuantityAndPriceRejectsPrecedeTheSizeCheck) {
  lob::OrderBook book;
  ExpectOnlyRejected(book.add(1, lob::Side::Buy, 100, 0, lob::TimeInForce::Fok), 1, 1,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.add(2, lob::Side::Buy, 0, 10, lob::TimeInForce::Fok), 2, 2,
                     lob::RejectReason::InvalidPrice);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.best_bid().has_value());
}

TEST(St5Fok, RestingIdSubmittedAsFokDoesNotTrade) {
  lob::OrderBook book;
  book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.add(1, lob::Side::Sell, 100, 10, lob::TimeInForce::Fok), 2, 1,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(book.check_invariants());

  const lob::OrderBook::LevelView bid_100 = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(bid_100.orders.size(), 1u);
  EXPECT_EQ(bid_100.orders[0].id, 1u);
  EXPECT_EQ(bid_100.orders[0].remaining, 10u);
  EXPECT_EQ(bid_100.orders[0].filled, 0u);
}
