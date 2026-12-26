#include "lob/order_book.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <variant>

namespace {

void ExpectSameEvents(const lob::CommandResult& pooled, const lob::CommandResult& oracle) {
  EXPECT_EQ(pooled.sequence, oracle.sequence);
  ASSERT_EQ(pooled.events.size(), oracle.events.size());
  for (std::size_t index = 0; index < pooled.events.size(); ++index) {
    const lob::Event& left = pooled.events[index];
    const lob::Event& right = oracle.events[index];
    ASSERT_EQ(left.index(), right.index());
    if (const auto* accepted = std::get_if<lob::Accepted>(&left)) {
      const auto* other = std::get_if<lob::Accepted>(&right);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(accepted->order_id, other->order_id);
      EXPECT_EQ(accepted->side, other->side);
      EXPECT_EQ(accepted->price, other->price);
      EXPECT_EQ(accepted->qty, other->qty);
      EXPECT_EQ(accepted->time_in_force, other->time_in_force);
    } else if (const auto* rejected = std::get_if<lob::Rejected>(&left)) {
      const auto* other = std::get_if<lob::Rejected>(&right);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(rejected->order_id, other->order_id);
      EXPECT_EQ(rejected->reason, other->reason);
    } else if (const auto* trade = std::get_if<lob::Trade>(&left)) {
      const auto* other = std::get_if<lob::Trade>(&right);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(trade->maker_id, other->maker_id);
      EXPECT_EQ(trade->taker_id, other->taker_id);
      EXPECT_EQ(trade->taker_side, other->taker_side);
      EXPECT_EQ(trade->price, other->price);
      EXPECT_EQ(trade->qty, other->qty);
      EXPECT_EQ(trade->maker_remaining, other->maker_remaining);
      EXPECT_EQ(trade->taker_remaining, other->taker_remaining);
    } else if (const auto* cancelled = std::get_if<lob::Cancelled>(&left)) {
      const auto* other = std::get_if<lob::Cancelled>(&right);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(cancelled->order_id, other->order_id);
      EXPECT_EQ(cancelled->cancelled_qty, other->cancelled_qty);
    } else {
      const auto* modified = std::get_if<lob::Modified>(&left);
      const auto* other = std::get_if<lob::Modified>(&right);
      ASSERT_NE(modified, nullptr);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(modified->order_id, other->order_id);
      EXPECT_EQ(modified->old_price, other->old_price);
      EXPECT_EQ(modified->new_price, other->new_price);
      EXPECT_EQ(modified->old_qty, other->old_qty);
      EXPECT_EQ(modified->new_qty, other->new_qty);
      EXPECT_EQ(modified->priority_preserved, other->priority_preserved);
    }
  }
}

void ExpectSameFind(const lob::PooledOrderBook& pooled, const lob::OrderBook& oracle, lob::OrderId id) {
  const std::optional<lob::PooledOrderBook::OrderDetail> left = pooled.find_order(id);
  const std::optional<lob::OrderBook::OrderDetail> right = oracle.find_order(id);
  ASSERT_EQ(left.has_value(), right.has_value());
  if (!left.has_value()) {
    return;
  }
  EXPECT_EQ(left->side, right->side);
  EXPECT_EQ(left->price, right->price);
  EXPECT_EQ(left->initial, right->initial);
  EXPECT_EQ(left->remaining, right->remaining);
  EXPECT_EQ(left->filled, right->filled);
}

void ExpectSameBook(const lob::PooledOrderBook& pooled, const lob::OrderBook& oracle) {
  EXPECT_EQ(pooled.total_resting_orders(), oracle.total_resting_orders());
  for (lob::OrderId id = 1; id <= 5; ++id) {
    ExpectSameFind(pooled, oracle, id);
  }
}

void RestThreeBuys(lob::PooledOrderBook& pooled, lob::OrderBook& oracle) {
  for (lob::OrderId id = 1; id <= 3; ++id) {
    const lob::CommandResult pooled_add =
        pooled.add(id, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
    const lob::CommandResult oracle_add =
        oracle.add(id, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
    ExpectSameEvents(pooled_add, oracle_add);
    ExpectSameFind(pooled, oracle, id);
  }
  EXPECT_EQ(pooled.total_resting_orders(), 3u);
  EXPECT_EQ(oracle.total_resting_orders(), 3u);
}

const lob::Trade* FirstTrade(const lob::CommandResult& result) {
  for (const lob::Event& event : result.events) {
    if (const auto* trade = std::get_if<lob::Trade>(&event)) {
      return trade;
    }
  }
  return nullptr;
}

}  // namespace

TEST(E2St4Modify, Ac12SamePriceDecreaseKeepsTheOrderInPlace) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;
  RestThreeBuys(*pooled, oracle);

  const lob::CommandResult pooled_modify = pooled->modify(1, 100, 4);
  const lob::CommandResult oracle_modify = oracle.modify(1, 100, 4);
  ExpectSameEvents(pooled_modify, oracle_modify);
  ASSERT_EQ(pooled_modify.events.size(), 1u);
  const auto* modified = std::get_if<lob::Modified>(&pooled_modify.events.front());
  ASSERT_NE(modified, nullptr);
  EXPECT_TRUE(modified->priority_preserved);
  ASSERT_TRUE(pooled->find_order(1).has_value());
  EXPECT_EQ(pooled->find_order(1)->remaining, 4u);
  ExpectSameBook(*pooled, oracle);

  const lob::CommandResult pooled_sell =
      pooled->add(4, lob::Side::Sell, 100, 4, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_sell =
      oracle.add(4, lob::Side::Sell, 100, 4, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_sell, oracle_sell);
  const lob::Trade* trade = FirstTrade(pooled_sell);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 1u);
  EXPECT_EQ(trade->qty, 4u);
  EXPECT_EQ(trade->price, 100);
  EXPECT_FALSE(pooled->find_order(1).has_value());
  ExpectSameBook(*pooled, oracle);
}

TEST(E2St4Modify, Ac13QuantityIncreaseMovesTheOrderToTheTail) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;
  RestThreeBuys(*pooled, oracle);

  const lob::CommandResult pooled_modify = pooled->modify(1, 100, 12);
  const lob::CommandResult oracle_modify = oracle.modify(1, 100, 12);
  ExpectSameEvents(pooled_modify, oracle_modify);
  ASSERT_EQ(pooled_modify.events.size(), 1u);
  const auto* modified = std::get_if<lob::Modified>(&pooled_modify.events.front());
  ASSERT_NE(modified, nullptr);
  EXPECT_FALSE(modified->priority_preserved);
  ASSERT_TRUE(pooled->find_order(1).has_value());
  EXPECT_EQ(pooled->find_order(1)->remaining, 12u);
  ExpectSameBook(*pooled, oracle);

  const lob::CommandResult pooled_sell =
      pooled->add(4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_sell =
      oracle.add(4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_sell, oracle_sell);
  const lob::Trade* trade = FirstTrade(pooled_sell);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 2u);
  EXPECT_EQ(trade->qty, 10u);
  EXPECT_EQ(trade->price, 100);
  EXPECT_FALSE(pooled->find_order(2).has_value());
  ASSERT_TRUE(pooled->find_order(1).has_value());
  EXPECT_EQ(pooled->find_order(1)->remaining, 12u);
  ExpectSameBook(*pooled, oracle);
}

TEST(E2St4Modify, Ac14PriceChangeMovesTheOrderToTheTailOfTheNewPrice) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;

  ExpectSameEvents(pooled->add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc),
                   oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc));
  ExpectSameEvents(pooled->add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc),
                   oracle.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc));
  ExpectSameBook(*pooled, oracle);

  const lob::CommandResult pooled_modify = pooled->modify(1, 99, 10);
  const lob::CommandResult oracle_modify = oracle.modify(1, 99, 10);
  ExpectSameEvents(pooled_modify, oracle_modify);
  ASSERT_EQ(pooled_modify.events.size(), 1u);
  const auto* modified = std::get_if<lob::Modified>(&pooled_modify.events.front());
  ASSERT_NE(modified, nullptr);
  EXPECT_FALSE(modified->priority_preserved);
  ASSERT_TRUE(pooled->find_order(1).has_value());
  EXPECT_EQ(pooled->find_order(1)->price, 99);
  EXPECT_EQ(pooled->find_order(1)->remaining, 10u);
  ExpectSameBook(*pooled, oracle);

  const lob::CommandResult pooled_sell =
      pooled->add(3, lob::Side::Sell, 99, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_sell =
      oracle.add(3, lob::Side::Sell, 99, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_sell, oracle_sell);
  const lob::Trade* trade = FirstTrade(pooled_sell);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 2u);
  EXPECT_EQ(trade->qty, 10u);
  EXPECT_EQ(trade->price, 99);
  EXPECT_FALSE(pooled->find_order(2).has_value());
  ASSERT_TRUE(pooled->find_order(1).has_value());
  EXPECT_EQ(pooled->find_order(1)->price, 99);
  EXPECT_EQ(pooled->find_order(1)->remaining, 10u);
  ExpectSameBook(*pooled, oracle);
}

TEST(E2St4Modify, Ac17OrderBookStillMatchesTheEarliestOrderFirst) {
  lob::OrderBook oracle;
  oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  oracle.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  oracle.add(3, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult sell = oracle.add(4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  const lob::Trade* trade = FirstTrade(sell);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 1u);
  EXPECT_EQ(trade->qty, 10u);
  EXPECT_EQ(trade->price, 100);
}

TEST(E2St4Modify, Ac18SamePriceSameQuantityKeepsPlace) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;
  RestThreeBuys(*pooled, oracle);

  const lob::CommandResult pooled_modify = pooled->modify(1, 100, 10);
  const lob::CommandResult oracle_modify = oracle.modify(1, 100, 10);
  ExpectSameEvents(pooled_modify, oracle_modify);
  ASSERT_EQ(pooled_modify.events.size(), 1u);
  const auto* modified = std::get_if<lob::Modified>(&pooled_modify.events.front());
  ASSERT_NE(modified, nullptr);
  EXPECT_TRUE(modified->priority_preserved);
  ASSERT_TRUE(pooled->find_order(1).has_value());
  EXPECT_EQ(pooled->find_order(1)->remaining, 10u);
  ExpectSameBook(*pooled, oracle);

  const lob::CommandResult pooled_sell =
      pooled->add(4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_sell =
      oracle.add(4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_sell, oracle_sell);
  const lob::Trade* trade = FirstTrade(pooled_sell);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 1u);
  EXPECT_EQ(trade->qty, 10u);
  EXPECT_EQ(trade->price, 100);
  EXPECT_FALSE(pooled->find_order(1).has_value());
  ExpectSameBook(*pooled, oracle);
}

TEST(E2St4Modify, Ac19CrossingPriceChangeMatchesAtTheMakerPrice) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;

  ExpectSameEvents(pooled->add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc),
                   oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc));
  ExpectSameEvents(pooled->add(2, lob::Side::Sell, 101, 10, lob::TimeInForce::Gtc),
                   oracle.add(2, lob::Side::Sell, 101, 10, lob::TimeInForce::Gtc));
  ExpectSameBook(*pooled, oracle);

  const lob::CommandResult pooled_modify = pooled->modify(1, 101, 10);
  const lob::CommandResult oracle_modify = oracle.modify(1, 101, 10);
  ExpectSameEvents(pooled_modify, oracle_modify);
  const lob::Trade* trade = FirstTrade(pooled_modify);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 2u);
  EXPECT_EQ(trade->qty, 10u);
  EXPECT_EQ(trade->price, 101);
  EXPECT_FALSE(pooled->find_order(1).has_value());
  EXPECT_FALSE(pooled->find_order(2).has_value());
  EXPECT_EQ(pooled->total_resting_orders(), 0u);
  ExpectSameBook(*pooled, oracle);
}
