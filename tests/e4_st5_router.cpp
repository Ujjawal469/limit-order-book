#include "lob/instrument_router.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <variant>
#include <vector>

namespace {

lob::InstrumentRouter MakeRouter() {
  std::optional<lob::InstrumentRouter> router = lob::InstrumentRouter::create(
      std::vector<std::uint64_t>{1, 2}, 8, 8, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  EXPECT_TRUE(router.has_value());
  return std::move(*router);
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

}  // namespace

TEST(E4St5Router, Ac55ThroughAc59WorkedTrace) {
  lob::InstrumentRouter router = MakeRouter();

  const lob::CommandResult sell =
      router.add(1, 1, lob::Side::Sell, 100, 5, lob::TimeInForce::Gtc);
  EXPECT_NE(std::get_if<lob::Accepted>(&sell.events.front()), nullptr);
  const auto asks = router.depth(1, lob::Side::Sell, 1);
  ASSERT_EQ(asks.size(), 1u);
  EXPECT_EQ(asks.front().total, 5u);
  EXPECT_EQ(router.total_resting_orders(2), 0u);

  const lob::CommandResult other_buy =
      router.add(2, 2, lob::Side::Buy, 100, 5, lob::TimeInForce::Gtc);
  EXPECT_FALSE(HasTrade(other_buy));
  ASSERT_TRUE(router.find_order(1, 1).has_value());
  EXPECT_EQ(router.find_order(1, 1)->remaining, 5u);
  ASSERT_TRUE(router.find_order(2, 2).has_value());

  const lob::CommandResult same_buy =
      router.add(1, 3, lob::Side::Buy, 100, 5, lob::TimeInForce::Gtc);
  EXPECT_TRUE(HasTrade(same_buy));
  EXPECT_EQ(router.total_resting_orders(1), 0u);
  ASSERT_TRUE(router.find_order(2, 2).has_value());
  EXPECT_EQ(router.find_order(2, 2)->remaining, 5u);

  const lob::CommandResult unknown =
      router.add(9, 4, lob::Side::Buy, 100, 1, lob::TimeInForce::Gtc);
  EXPECT_EQ(unknown.sequence, 0u);
  ExpectRejected(unknown, lob::RejectReason::UnknownInstrument);
  EXPECT_EQ(router.total_resting_orders(1), 0u);
  EXPECT_EQ(router.total_resting_orders(2), 1u);
}

TEST(E4St5Router, Ac60AndAc61SameOrderIdAndQuery) {
  lob::InstrumentRouter router = MakeRouter();
  router.add(1, 1, lob::Side::Sell, 100, 1, lob::TimeInForce::Gtc);
  router.add(2, 1, lob::Side::Sell, 101, 1, lob::TimeInForce::Gtc);
  const auto first = router.find_order(1, 1);
  const auto second = router.find_order(2, 1);
  ASSERT_TRUE(first.has_value());
  ASSERT_TRUE(second.has_value());
  EXPECT_EQ(first->price, 100);
  EXPECT_EQ(second->price, 101);
}

TEST(E4St5Router, Ac62EmptyOrDuplicateCreateReturnsNoRouter) {
  EXPECT_FALSE(lob::InstrumentRouter::create({}, 8, 8, 90, 110,
                                             lob::PooledOrderBook::LadderKind::Direct)
                   .has_value());
  EXPECT_FALSE(lob::InstrumentRouter::create(std::vector<std::uint64_t>{1, 1}, 8, 8, 90, 110,
                                             lob::PooledOrderBook::LadderKind::Direct)
                   .has_value());
}

TEST(E4St5Router, Ac63RoutedCancelStaysOnOneBook) {
  lob::InstrumentRouter router = MakeRouter();
  router.add(1, 1, lob::Side::Sell, 100, 1, lob::TimeInForce::Gtc);
  router.add(2, 1, lob::Side::Sell, 101, 1, lob::TimeInForce::Gtc);
  const lob::CommandResult cancelled = router.cancel(1, 1);
  ASSERT_EQ(cancelled.events.size(), 1u);
  EXPECT_NE(std::get_if<lob::Cancelled>(&cancelled.events.front()), nullptr);
  EXPECT_FALSE(router.find_order(1, 1).has_value());
  ASSERT_TRUE(router.find_order(2, 1).has_value());
  EXPECT_EQ(router.find_order(2, 1)->remaining, 1u);
}

TEST(E4St5Router, Ac64RoutedAuctionStaysOnOneBook) {
  lob::InstrumentRouter router = MakeRouter();
  const lob::CommandResult started =
      router.start_auction(1, lob::PooledOrderBook::AuctionKind::Opening, 100);
  EXPECT_EQ(started.sequence, 1u);
  for (const lob::Event& event : started.events) {
    EXPECT_EQ(std::get_if<lob::Rejected>(&event), nullptr);
  }
  router.add(1, 1, lob::Side::Sell, 100, 2, lob::TimeInForce::Gtc);
  const lob::CommandResult auction_buy =
      router.add(1, 2, lob::Side::Buy, 100, 2, lob::TimeInForce::Gtc);
  EXPECT_FALSE(HasTrade(auction_buy));

  router.add(2, 3, lob::Side::Sell, 100, 2, lob::TimeInForce::Gtc);
  const lob::CommandResult continuous_buy =
      router.add(2, 4, lob::Side::Buy, 100, 2, lob::TimeInForce::Gtc);
  EXPECT_TRUE(HasTrade(continuous_buy));
  EXPECT_EQ(router.total_resting_orders(2), 0u);
  EXPECT_EQ(router.total_resting_orders(1), 2u);
}

TEST(E4St5Router, UnknownQueryIsEmpty) {
  lob::InstrumentRouter router = MakeRouter();
  EXPECT_FALSE(router.find_order(9, 1).has_value());
  EXPECT_TRUE(router.depth(9, lob::Side::Buy, 1).empty());
  EXPECT_EQ(router.total_resting_orders(9), 0u);
}
