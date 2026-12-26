#include "lob/order_book.hpp"
#include "lob/pooled_order_book.hpp"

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

}  // namespace

TEST(E2St1Create, Ac1ZeroMaximumReturnsNoBook) {
  EXPECT_FALSE(lob::PooledOrderBook::create(0, 3, 1, 1000, lob::PooledOrderBook::LadderKind::Direct).has_value());
  EXPECT_FALSE(lob::PooledOrderBook::create(2, 0, 1, 1000, lob::PooledOrderBook::LadderKind::Direct).has_value());
}

TEST(E2St1Create, Ac2PositiveMaximaReturnABookAndSequenceStartsAtOne) {
  std::optional<lob::PooledOrderBook> book = lob::PooledOrderBook::create(2, 3, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());

  const lob::CommandResult result =
      book->add(1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(result, 1, 1, lob::RejectReason::InvalidQuantity);
}

TEST(E2St1Create, Ac9OrderBookStillRestsTheTwoBuys) {
  lob::OrderBook book;
  const lob::CommandResult first = book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult second = book.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);

  ASSERT_EQ(first.events.size(), 1u);
  ASSERT_EQ(second.events.size(), 1u);
  EXPECT_NE(std::get_if<lob::Accepted>(&first.events.front()), nullptr);
  EXPECT_NE(std::get_if<lob::Accepted>(&second.events.front()), nullptr);

  const std::optional<lob::OrderBook::OrderDetail> one = book.find_order(1);
  const std::optional<lob::OrderBook::OrderDetail> two = book.find_order(2);
  ASSERT_TRUE(one.has_value());
  ASSERT_TRUE(two.has_value());
  EXPECT_EQ(one->price, 100);
  EXPECT_EQ(one->remaining, 10u);
  EXPECT_EQ(two->price, 99);
  EXPECT_EQ(two->remaining, 10u);
}
