#include "lob/order_book.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <variant>

namespace {

lob::PooledOrderBook MakeBook() {
  std::optional<lob::PooledOrderBook> book =
      lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  EXPECT_TRUE(book.has_value());
  return std::move(*book);
}

void ExpectRejected(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                    lob::RejectReason reason) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 1u);
  const auto* rejected = std::get_if<lob::Rejected>(&result.events.front());
  ASSERT_NE(rejected, nullptr);
  EXPECT_EQ(rejected->order_id, id);
  EXPECT_EQ(rejected->reason, reason);
}

}  // namespace

TEST(E4St1Iceberg, Ac1RestingIcebergShowsDisplayOnly) {
  lob::PooledOrderBook book = MakeBook();
  const lob::CommandResult added =
      book.add_iceberg(1, lob::Side::Sell, 100, 4, 10, lob::TimeInForce::Gtc);
  EXPECT_EQ(added.sequence, 1u);
  ASSERT_FALSE(added.events.empty());
  EXPECT_NE(std::get_if<lob::Accepted>(&added.events.front()), nullptr);
  const auto depth = book.depth(lob::Side::Sell, 1);
  ASSERT_EQ(depth.size(), 1u);
  EXPECT_EQ(depth.front().price, 100);
  EXPECT_EQ(depth.front().total, 4u);
  const auto found = book.find_order(1);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->remaining, 4u);
}

TEST(E4St1Iceberg, Ac2ThroughAc5AndAc16WorkedTrace) {
  lob::PooledOrderBook book = MakeBook();
  book.add_iceberg(1, lob::Side::Sell, 100, 4, 10, lob::TimeInForce::Gtc);

  const lob::CommandResult first_fill = book.add(2, lob::Side::Buy, 100, 4, lob::TimeInForce::Gtc);
  EXPECT_EQ(first_fill.sequence, 2u);
  ASSERT_GE(first_fill.events.size(), 2u);
  EXPECT_NE(std::get_if<lob::Accepted>(&first_fill.events.front()), nullptr);
  bool saw_trade = false;
  for (const lob::Event& event : first_fill.events) {
    EXPECT_EQ(std::get_if<lob::Modified>(&event), nullptr);
    if (std::get_if<lob::Trade>(&event) != nullptr) {
      saw_trade = true;
    }
  }
  EXPECT_TRUE(saw_trade);
  auto found = book.find_order(1);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->remaining, 4u);
  auto depth = book.depth(lob::Side::Sell, 1);
  ASSERT_EQ(depth.size(), 1u);
  EXPECT_EQ(depth.front().total, 4u);

  book.add(3, lob::Side::Buy, 100, 2, lob::TimeInForce::Gtc);
  found = book.find_order(1);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->remaining, 2u);
  depth = book.depth(lob::Side::Sell, 1);
  ASSERT_EQ(depth.size(), 1u);
  EXPECT_EQ(depth.front().total, 2u);

  book.add(4, lob::Side::Buy, 100, 2, lob::TimeInForce::Gtc);
  found = book.find_order(1);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->remaining, 2u);

  const lob::CommandResult cancelled = book.cancel(1);
  EXPECT_EQ(cancelled.sequence, 5u);
  ASSERT_EQ(cancelled.events.size(), 1u);
  const auto* cancel_event = std::get_if<lob::Cancelled>(&cancelled.events.front());
  ASSERT_NE(cancel_event, nullptr);
  EXPECT_EQ(cancel_event->cancelled_qty, 2u);
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_EQ(book.total_resting_orders(), 0u);
}

TEST(E4St1Iceberg, Ac6DisplayGreaterThanTotalIsInvalidQuantity) {
  lob::PooledOrderBook book = MakeBook();
  const lob::CommandResult rejected =
      book.add_iceberg(1, lob::Side::Sell, 100, 5, 3, lob::TimeInForce::Gtc);
  ExpectRejected(rejected, 1, 1, lob::RejectReason::InvalidQuantity);
  EXPECT_EQ(book.total_resting_orders(), 0u);
}

TEST(E4St1Iceberg, Ac7ZeroDisplayIsInvalidQuantity) {
  lob::PooledOrderBook book = MakeBook();
  ExpectRejected(book.add_iceberg(1, lob::Side::Buy, 100, 0, 4, lob::TimeInForce::Gtc), 1, 1,
                 lob::RejectReason::InvalidQuantity);
  EXPECT_EQ(book.total_resting_orders(), 0u);
}

TEST(E4St1Iceberg, Ac8ZeroTotalIsInvalidQuantity) {
  lob::PooledOrderBook book = MakeBook();
  ExpectRejected(book.add_iceberg(1, lob::Side::Buy, 100, 1, 0, lob::TimeInForce::Gtc), 1, 1,
                 lob::RejectReason::InvalidQuantity);
  EXPECT_EQ(book.total_resting_orders(), 0u);
}

TEST(E4St1Iceberg, Ac9CrossingPostOnlyIcebergIsRejected) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Sell, 100, 4, lob::TimeInForce::Gtc);
  ExpectRejected(book.add_iceberg(2, lob::Side::Buy, 100, 2, 4, lob::TimeInForce::PostOnly), 2, 2,
                 lob::RejectReason::PostOnlyWouldCross);
  EXPECT_TRUE(book.find_order(1).has_value());
  EXPECT_FALSE(book.find_order(2).has_value());
}

TEST(E4St1Iceberg, Ac10FokIcebergUsesTotalQuantity) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Sell, 100, 3, lob::TimeInForce::Gtc);
  ExpectRejected(book.add_iceberg(2, lob::Side::Buy, 100, 2, 4, lob::TimeInForce::Fok), 2, 2,
                 lob::RejectReason::FokInsufficientLiquidity);
  EXPECT_EQ(book.find_order(1)->remaining, 3u);

  const lob::CommandResult filled =
      book.add_iceberg(3, lob::Side::Buy, 100, 2, 3, lob::TimeInForce::Fok);
  EXPECT_EQ(filled.sequence, 3u);
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_FALSE(book.find_order(3).has_value());
}

TEST(E4St1Iceberg, Ac11IocIcebergDoesNotRest) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Sell, 100, 3, lob::TimeInForce::Gtc);
  const lob::CommandResult ioc =
      book.add_iceberg(2, lob::Side::Buy, 100, 2, 5, lob::TimeInForce::Ioc);
  EXPECT_EQ(ioc.sequence, 2u);
  EXPECT_FALSE(book.find_order(2).has_value());
  EXPECT_EQ(book.total_resting_orders(), 0u);
  ASSERT_FALSE(ioc.events.empty());
  EXPECT_NE(std::get_if<lob::Cancelled>(&ioc.events.back()), nullptr);
}

TEST(E4St1Iceberg, Ac12IncomingIcebergMatchesMoreThanDisplay) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Sell, 100, 6, lob::TimeInForce::Gtc);
  book.add_iceberg(2, lob::Side::Buy, 100, 2, 6, lob::TimeInForce::Gtc);
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_FALSE(book.find_order(2).has_value());
  EXPECT_EQ(book.total_resting_orders(), 0u);
}

TEST(E4St1Iceberg, Ac13ExistingRejectsStillApply) {
  lob::PooledOrderBook book = MakeBook();
  ExpectRejected(book.add_iceberg(1, lob::Side::Buy, 0, 2, 4, lob::TimeInForce::Gtc), 1, 1,
                 lob::RejectReason::InvalidPrice);
  book.add_iceberg(2, lob::Side::Buy, 100, 2, 4, lob::TimeInForce::Gtc);
  ExpectRejected(book.add_iceberg(2, lob::Side::Sell, 101, 2, 4, lob::TimeInForce::Gtc), 3, 2,
                 lob::RejectReason::DuplicateOrderId);
  ExpectRejected(book.add_iceberg(3, lob::Side::Buy, 99, 2, 4, static_cast<lob::TimeInForce>(4)), 4,
                 3, lob::RejectReason::InvalidTimeInForce);
  EXPECT_TRUE(book.find_order(2).has_value());
  EXPECT_FALSE(book.find_order(3).has_value());
}

TEST(E4St1Iceberg, Ac14PriceOutsideWindowIsRejected) {
  lob::PooledOrderBook book = MakeBook();
  ExpectRejected(book.add_iceberg(1, lob::Side::Buy, 89, 2, 4, lob::TimeInForce::Gtc), 1, 1,
                 lob::RejectReason::PriceOutsideWindow);
  EXPECT_EQ(book.total_resting_orders(), 0u);
}

TEST(E4St1Iceberg, Ac15NormalAddStillRestsFullQuantity) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Buy, 100, 7, lob::TimeInForce::Gtc);
  const auto found = book.find_order(1);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->remaining, 7u);
  lob::OrderBook oracle;
  oracle.add(1, lob::Side::Buy, 100, 7, lob::TimeInForce::Gtc);
  EXPECT_EQ(oracle.find_order(1)->remaining, 7u);
}
