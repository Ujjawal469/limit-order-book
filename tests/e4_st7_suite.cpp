#include "lob/instrument_router.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <variant>
#include <vector>

namespace {

lob::PooledOrderBook MakeBook(std::uint64_t max_resting, std::uint64_t max_accepted) {
  std::optional<lob::PooledOrderBook> book = lob::PooledOrderBook::create(
      max_resting, max_accepted, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  EXPECT_TRUE(book.has_value());
  return std::move(*book);
}

void ExpectRejected(const lob::CommandResult& result, lob::RejectReason reason) {
  ASSERT_EQ(result.events.size(), 1u);
  const auto* rejected = std::get_if<lob::Rejected>(&result.events.front());
  ASSERT_NE(rejected, nullptr);
  EXPECT_EQ(rejected->reason, reason);
}

bool HasTrade(const lob::CommandResult& result) {
  for (const lob::Event& event : result.events) {
    if (std::get_if<lob::Trade>(&event) != nullptr) {
      return true;
    }
  }
  return false;
}

lob::Quantity TradeQuantityAt(const lob::CommandResult& result, lob::Price price) {
  lob::Quantity total = 0;
  for (const lob::Event& event : result.events) {
    const auto* trade = std::get_if<lob::Trade>(&event);
    if (trade != nullptr && trade->price == price) {
      total += trade->qty;
    }
  }
  return total;
}

}  // namespace

TEST(E4St7Suite, Ac83IcebergWorkedTrace) {
  lob::PooledOrderBook book = MakeBook(4, 5);
  const lob::CommandResult added =
      book.add_iceberg(1, lob::Side::Sell, 100, 4, 10, lob::TimeInForce::Gtc);
  EXPECT_EQ(added.sequence, 1u);
  ASSERT_FALSE(added.events.empty());
  EXPECT_NE(std::get_if<lob::Accepted>(&added.events.front()), nullptr);
  auto found = book.find_order(1);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->remaining, 4u);
  auto depth = book.depth(lob::Side::Sell, 1);
  ASSERT_EQ(depth.size(), 1u);
  EXPECT_EQ(depth.front().total, 4u);

  book.add(2, lob::Side::Buy, 100, 4, lob::TimeInForce::Gtc);
  found = book.find_order(1);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->remaining, 4u);
  depth = book.depth(lob::Side::Sell, 1);
  ASSERT_EQ(depth.size(), 1u);
  EXPECT_EQ(depth.front().total, 4u);

  book.add(3, lob::Side::Buy, 100, 2, lob::TimeInForce::Gtc);
  found = book.find_order(1);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->remaining, 2u);

  book.add(4, lob::Side::Buy, 100, 2, lob::TimeInForce::Gtc);
  found = book.find_order(1);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->remaining, 2u);

  const lob::CommandResult cancelled = book.cancel(1);
  ASSERT_EQ(cancelled.events.size(), 1u);
  const auto* cancel_event = std::get_if<lob::Cancelled>(&cancelled.events.front());
  ASSERT_NE(cancel_event, nullptr);
  EXPECT_EQ(cancel_event->cancelled_qty, 2u);
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_EQ(book.total_resting_orders(), 0u);
}

TEST(E4St7Suite, Ac84StopWorkedTrace) {
  lob::PooledOrderBook book = MakeBook(4, 6);
  book.add(1, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc);

  const lob::CommandResult armed = book.add_stop(2, lob::Side::Buy, 101, 2);
  EXPECT_EQ(armed.sequence, 2u);
  EXPECT_FALSE(book.find_order(2).has_value());
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 5u);

  book.add(3, lob::Side::Buy, 100, 1, lob::TimeInForce::Gtc);
  EXPECT_FALSE(book.find_order(2).has_value());
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 5u);

  const lob::CommandResult trigger = book.add(4, lob::Side::Buy, 101, 1, lob::TimeInForce::Gtc);
  EXPECT_TRUE(HasTrade(trigger));
  EXPECT_EQ(TradeQuantityAt(trigger, 101), 3u);
  EXPECT_FALSE(book.find_order(2).has_value());
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 2u);
  EXPECT_FALSE(book.find_order(4).has_value());
}

TEST(E4St7Suite, Ac85SelfTradeWorkedTrace) {
  lob::PooledOrderBook book = MakeBook(4, 8);
  book.add(1, lob::Side::Sell, 100, 5, lob::TimeInForce::Gtc, 7);
  book.add(2, lob::Side::Sell, 100, 3, lob::TimeInForce::Gtc, 8);
  const lob::CommandResult buy = book.add(3, lob::Side::Buy, 100, 4, lob::TimeInForce::Gtc, 7);

  bool cancelled_first = false;
  bool traded_with_two = false;
  for (const lob::Event& event : buy.events) {
    const auto* cancelled = std::get_if<lob::Cancelled>(&event);
    if (cancelled != nullptr && cancelled->order_id == 1) {
      cancelled_first = true;
      EXPECT_EQ(cancelled->cancelled_qty, 5u);
    }
    const auto* trade = std::get_if<lob::Trade>(&event);
    if (trade != nullptr && trade->maker_id == 2 && trade->qty == 3) {
      traded_with_two = true;
    }
  }
  EXPECT_TRUE(cancelled_first);
  EXPECT_TRUE(traded_with_two);
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_FALSE(book.find_order(2).has_value());
  const auto rested = book.find_order(3);
  ASSERT_TRUE(rested.has_value());
  EXPECT_EQ(rested->remaining, 1u);
  EXPECT_EQ(rested->price, 100);
}

TEST(E4St7Suite, Ac86AuctionWorkedTrace) {
  lob::PooledOrderBook book = MakeBook(8, 8);
  const lob::CommandResult started =
      book.start_auction(lob::PooledOrderBook::AuctionKind::Opening, 100);
  EXPECT_EQ(started.sequence, 1u);

  const lob::CommandResult buy = book.add(1, lob::Side::Buy, 102, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult sell_two = book.add(2, lob::Side::Sell, 99, 6, lob::TimeInForce::Gtc);
  const lob::CommandResult sell_three = book.add(3, lob::Side::Sell, 101, 6, lob::TimeInForce::Gtc);
  EXPECT_FALSE(HasTrade(buy));
  EXPECT_FALSE(HasTrade(sell_two));
  EXPECT_FALSE(HasTrade(sell_three));
  ASSERT_TRUE(book.find_order(1).has_value());
  ASSERT_TRUE(book.find_order(2).has_value());
  ASSERT_TRUE(book.find_order(3).has_value());

  const lob::CommandResult crossed = book.uncross();
  EXPECT_EQ(TradeQuantityAt(crossed, 101), 10u);
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_FALSE(book.find_order(2).has_value());
  const auto leftover = book.find_order(3);
  ASSERT_TRUE(leftover.has_value());
  EXPECT_EQ(leftover->remaining, 2u);
}

TEST(E4St7Suite, Ac87RoutingWorkedTrace) {
  std::optional<lob::InstrumentRouter> created = lob::InstrumentRouter::create(
      std::vector<std::uint64_t>{1, 2}, 8, 8, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(created.has_value());
  lob::InstrumentRouter router = std::move(*created);

  const lob::CommandResult sell =
      router.add(1, 1, lob::Side::Sell, 100, 5, lob::TimeInForce::Gtc);
  EXPECT_NE(std::get_if<lob::Accepted>(&sell.events.front()), nullptr);
  ASSERT_TRUE(router.find_order(1, 1).has_value());

  const lob::CommandResult other_buy =
      router.add(2, 2, lob::Side::Buy, 100, 5, lob::TimeInForce::Gtc);
  EXPECT_FALSE(HasTrade(other_buy));
  ASSERT_TRUE(router.find_order(1, 1).has_value());
  EXPECT_EQ(router.find_order(1, 1)->remaining, 5u);
  ASSERT_TRUE(router.find_order(2, 2).has_value());

  const lob::CommandResult same_buy =
      router.add(1, 3, lob::Side::Buy, 100, 5, lob::TimeInForce::Gtc);
  EXPECT_TRUE(HasTrade(same_buy));
  EXPECT_FALSE(router.find_order(1, 1).has_value());
  ASSERT_TRUE(router.find_order(2, 2).has_value());

  const lob::CommandResult unknown =
      router.add(9, 4, lob::Side::Buy, 100, 1, lob::TimeInForce::Gtc);
  EXPECT_EQ(unknown.sequence, 0u);
  ExpectRejected(unknown, lob::RejectReason::UnknownInstrument);
}

TEST(E4St7Suite, Ac88RiskWorkedTrace) {
  lob::PooledOrderBook book = MakeBook(8, 8);
  book.set_risk_limits(5, 1000, 2);

  const lob::CommandResult sell = book.add(1, lob::Side::Sell, 100, 3, lob::TimeInForce::Gtc);
  EXPECT_NE(std::get_if<lob::Accepted>(&sell.events.front()), nullptr);
  ASSERT_TRUE(book.find_order(1).has_value());

  const lob::CommandResult trade = book.add(2, lob::Side::Buy, 100, 3, lob::TimeInForce::Gtc);
  EXPECT_TRUE(HasTrade(trade));
  EXPECT_EQ(book.total_resting_orders(), 0u);

  const lob::CommandResult qty = book.add(3, lob::Side::Buy, 100, 6, lob::TimeInForce::Gtc);
  ExpectRejected(qty, lob::RejectReason::MaxQuantityExceeded);
  EXPECT_EQ(book.total_resting_orders(), 0u);

  const lob::CommandResult collar = book.add(4, lob::Side::Buy, 103, 4, lob::TimeInForce::Gtc);
  ExpectRejected(collar, lob::RejectReason::PriceOutsideCollar);
  EXPECT_EQ(book.total_resting_orders(), 0u);

  const lob::CommandResult pass = book.add(5, lob::Side::Buy, 101, 4, lob::TimeInForce::Gtc);
  EXPECT_NE(std::get_if<lob::Accepted>(&pass.events.front()), nullptr);
  ASSERT_TRUE(book.find_order(5).has_value());
  EXPECT_EQ(book.find_order(5)->remaining, 4u);
  EXPECT_EQ(book.find_order(5)->price, 101);
}
