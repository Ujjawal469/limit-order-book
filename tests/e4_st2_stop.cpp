#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <variant>

namespace {

lob::PooledOrderBook MakeBook() {
  std::optional<lob::PooledOrderBook> book =
      lob::PooledOrderBook::create(4, 6, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  EXPECT_TRUE(book.has_value());
  return std::move(*book);
}

void ExpectRejected(const lob::CommandResult& result, lob::RejectReason reason) {
  ASSERT_EQ(result.events.size(), 1u);
  const auto* rejected = std::get_if<lob::Rejected>(&result.events.front());
  ASSERT_NE(rejected, nullptr);
  EXPECT_EQ(rejected->reason, reason);
}

}  // namespace

TEST(E4St2Stop, Ac17ThroughAc19AndAc28WorkedTrace) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc);

  const lob::CommandResult armed = book.add_stop(2, lob::Side::Buy, 101, 2);
  EXPECT_EQ(armed.sequence, 2u);
  ASSERT_FALSE(armed.events.empty());
  EXPECT_NE(std::get_if<lob::Accepted>(&armed.events.front()), nullptr);
  auto depth = book.depth(lob::Side::Sell, 1);
  ASSERT_EQ(depth.size(), 1u);
  EXPECT_EQ(depth.front().total, 5u);
  EXPECT_FALSE(book.find_order(2).has_value());

  book.add(3, lob::Side::Buy, 100, 1, lob::TimeInForce::Gtc);
  EXPECT_FALSE(book.find_order(2).has_value());
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 5u);

  book.add(4, lob::Side::Buy, 101, 1, lob::TimeInForce::Gtc);
  EXPECT_FALSE(book.find_order(2).has_value());
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 2u);
  EXPECT_FALSE(book.find_order(4).has_value());
}

TEST(E4St2Stop, Ac20TriggeredStopDoesNotRest) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Sell, 101, 1, lob::TimeInForce::Gtc);
  book.add_stop(2, lob::Side::Buy, 101, 2);
  const lob::CommandResult trigger = book.add(3, lob::Side::Buy, 101, 1, lob::TimeInForce::Gtc);
  bool saw_cancel = false;
  for (const lob::Event& event : trigger.events) {
    const auto* cancelled = std::get_if<lob::Cancelled>(&event);
    if (cancelled != nullptr && cancelled->order_id == 2) {
      saw_cancel = true;
      EXPECT_EQ(cancelled->cancelled_qty, 2u);
    }
  }
  EXPECT_TRUE(saw_cancel);
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_FALSE(book.find_order(2).has_value());
  EXPECT_EQ(book.total_resting_orders(), 0u);
}

TEST(E4St2Stop, Ac21StopLimitRestsGtcRemainder) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Buy, 100, 1, lob::TimeInForce::Gtc);
  const lob::CommandResult armed =
      book.add_stop_limit(2, lob::Side::Sell, 100, 100, 3, lob::TimeInForce::Gtc);
  EXPECT_NE(std::get_if<lob::Accepted>(&armed.events.front()), nullptr);
  EXPECT_FALSE(book.find_order(2).has_value());
  book.add(3, lob::Side::Sell, 100, 1, lob::TimeInForce::Gtc);
  EXPECT_FALSE(book.find_order(1).has_value());
  const auto found = book.find_order(2);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->price, 100);
  EXPECT_EQ(found->remaining, 3u);
}

TEST(E4St2Stop, Ac22CancelRemovesArmedStop) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc);
  book.add_stop(2, lob::Side::Buy, 101, 2);
  const lob::CommandResult cancelled = book.cancel(2);
  ASSERT_EQ(cancelled.events.size(), 1u);
  const auto* event = std::get_if<lob::Cancelled>(&cancelled.events.front());
  ASSERT_NE(event, nullptr);
  EXPECT_EQ(event->cancelled_qty, 2u);
  EXPECT_FALSE(book.find_order(2).has_value());
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 5u);
}

TEST(E4St2Stop, Ac23ZeroStopQuantityIsInvalidQuantity) {
  lob::PooledOrderBook book = MakeBook();
  const lob::CommandResult rejected = book.add_stop(1, lob::Side::Buy, 101, 0);
  EXPECT_EQ(rejected.sequence, 1u);
  ExpectRejected(rejected, lob::RejectReason::InvalidQuantity);
  EXPECT_EQ(book.total_resting_orders(), 0u);
  const lob::CommandResult armed = book.add_stop(1, lob::Side::Buy, 101, 2);
  EXPECT_EQ(armed.sequence, 2u);
  EXPECT_NE(std::get_if<lob::Accepted>(&armed.events.front()), nullptr);
  EXPECT_FALSE(book.find_order(1).has_value());
}

TEST(E4St2Stop, Ac24NonPositiveStopPriceIsInvalidPrice) {
  lob::PooledOrderBook book = MakeBook();
  ExpectRejected(book.add_stop(1, lob::Side::Buy, 0, 2), lob::RejectReason::InvalidPrice);
  EXPECT_EQ(book.total_resting_orders(), 0u);
  const lob::CommandResult armed = book.add_stop(1, lob::Side::Buy, 101, 2);
  EXPECT_NE(std::get_if<lob::Accepted>(&armed.events.front()), nullptr);
  EXPECT_FALSE(book.find_order(1).has_value());
}

TEST(E4St2Stop, Ac25SellStopTriggersAtOrBelowStopPrice) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Buy, 100, 2, lob::TimeInForce::Gtc);
  book.add_stop(2, lob::Side::Sell, 100, 1);
  book.add(3, lob::Side::Buy, 105, 1, lob::TimeInForce::Gtc);
  book.add(4, lob::Side::Sell, 105, 1, lob::TimeInForce::Gtc);
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 2u);
  EXPECT_FALSE(book.find_order(2).has_value());
  EXPECT_FALSE(book.find_order(3).has_value());

  book.add(5, lob::Side::Sell, 100, 1, lob::TimeInForce::Gtc);
  EXPECT_FALSE(book.find_order(2).has_value());
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_EQ(book.total_resting_orders(), 0u);
}

TEST(E4St2Stop, StopLimitRejectsAndDuplicateId) {
  lob::PooledOrderBook book = MakeBook();
  ExpectRejected(book.add_stop_limit(1, lob::Side::Buy, 101, 101, 0, lob::TimeInForce::Gtc),
                 lob::RejectReason::InvalidQuantity);
  ExpectRejected(book.add_stop_limit(1, lob::Side::Buy, 101, 0, 2, lob::TimeInForce::Gtc),
                 lob::RejectReason::InvalidPrice);
  const lob::CommandResult armed =
      book.add_stop_limit(1, lob::Side::Buy, 101, 102, 2, lob::TimeInForce::Gtc);
  EXPECT_NE(std::get_if<lob::Accepted>(&armed.events.front()), nullptr);
  EXPECT_FALSE(book.find_order(1).has_value());
  ExpectRejected(book.add_stop(1, lob::Side::Sell, 100, 1), lob::RejectReason::DuplicateOrderId);
  ExpectRejected(book.add_stop_limit(1, lob::Side::Sell, 100, 100, 1, lob::TimeInForce::Gtc),
                 lob::RejectReason::DuplicateOrderId);
}
