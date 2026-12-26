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

}  // namespace

TEST(E2St3Fifo, Ac10RestingMaximumAboveSlotRangeReturnsNoBook) {
  EXPECT_FALSE(lob::PooledOrderBook::create(4294967296ULL, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct).has_value());
  EXPECT_FALSE(lob::PooledOrderBook::create(0, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct).has_value());

  std::optional<lob::PooledOrderBook> book = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  const lob::CommandResult result = book->add(1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(result, 1, 1, lob::RejectReason::InvalidQuantity);
}

TEST(E2St3Fifo, Ac11ThreeOrdersAtOnePriceMatchInArrivalOrder) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;
  RestThreeBuys(*pooled, oracle);

  const lob::CommandResult pooled_sell =
      pooled->add(4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_sell =
      oracle.add(4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_sell, oracle_sell);
  ASSERT_EQ(pooled_sell.events.size(), 2u);
  const auto* trade = std::get_if<lob::Trade>(&pooled_sell.events[1]);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 1u);
  EXPECT_EQ(trade->qty, 10u);
  EXPECT_EQ(trade->price, 100);

  EXPECT_FALSE(pooled->find_order(1).has_value());
  ASSERT_TRUE(pooled->find_order(2).has_value());
  ASSERT_TRUE(pooled->find_order(3).has_value());
  EXPECT_EQ(pooled->find_order(2)->remaining, 10u);
  EXPECT_EQ(pooled->find_order(3)->remaining, 10u);
  ExpectSameFind(*pooled, oracle, 1);
  ExpectSameFind(*pooled, oracle, 2);
  ExpectSameFind(*pooled, oracle, 3);
  EXPECT_EQ(pooled->total_resting_orders(), oracle.total_resting_orders());
  EXPECT_EQ(pooled->total_resting_orders(), 2u);
}

TEST(E2St3Fifo, Ac15CancelRemovesOneOrderAndKeepsTheOthersInOrder) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;
  RestThreeBuys(*pooled, oracle);

  const lob::CommandResult pooled_cancel = pooled->cancel(2);
  const lob::CommandResult oracle_cancel = oracle.cancel(2);
  ExpectSameEvents(pooled_cancel, oracle_cancel);
  ASSERT_EQ(pooled_cancel.events.size(), 1u);
  const auto* cancelled = std::get_if<lob::Cancelled>(&pooled_cancel.events.front());
  ASSERT_NE(cancelled, nullptr);
  EXPECT_EQ(cancelled->cancelled_qty, 10u);
  EXPECT_FALSE(pooled->find_order(2).has_value());
  ExpectSameFind(*pooled, oracle, 2);

  const lob::CommandResult pooled_first_sell =
      pooled->add(4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_first_sell =
      oracle.add(4, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_first_sell, oracle_first_sell);
  ASSERT_GE(pooled_first_sell.events.size(), 2u);
  const auto* first_trade = std::get_if<lob::Trade>(&pooled_first_sell.events[1]);
  ASSERT_NE(first_trade, nullptr);
  EXPECT_EQ(first_trade->maker_id, 1u);
  EXPECT_EQ(first_trade->qty, 10u);
  EXPECT_EQ(first_trade->price, 100);

  const lob::CommandResult pooled_second_sell =
      pooled->add(5, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_second_sell =
      oracle.add(5, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_second_sell, oracle_second_sell);
  ASSERT_GE(pooled_second_sell.events.size(), 2u);
  const auto* second_trade = std::get_if<lob::Trade>(&pooled_second_sell.events[1]);
  ASSERT_NE(second_trade, nullptr);
  EXPECT_EQ(second_trade->maker_id, 3u);
  EXPECT_EQ(second_trade->qty, 10u);
  EXPECT_EQ(second_trade->price, 100);
  ExpectSameFind(*pooled, oracle, 1);
  ExpectSameFind(*pooled, oracle, 3);
  EXPECT_EQ(pooled->total_resting_orders(), oracle.total_resting_orders());
}

TEST(E2St3Fifo, Ac16RejectedAddLeavesTheHeadInPlace) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;
  RestThreeBuys(*pooled, oracle);

  const lob::CommandResult pooled_reject =
      pooled->add(4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_reject =
      oracle.add(4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_reject, oracle_reject);
  ExpectOnlyRejected(pooled_reject, 4, 4, lob::RejectReason::InvalidQuantity);

  const lob::CommandResult pooled_sell =
      pooled->add(5, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_sell =
      oracle.add(5, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_sell, oracle_sell);
  ASSERT_GE(pooled_sell.events.size(), 2u);
  const auto* trade = std::get_if<lob::Trade>(&pooled_sell.events[1]);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 1u);
  EXPECT_EQ(trade->qty, 10u);
  EXPECT_EQ(trade->price, 100);
  ExpectSameFind(*pooled, oracle, 1);
  ExpectSameFind(*pooled, oracle, 2);
  ExpectSameFind(*pooled, oracle, 3);
  EXPECT_EQ(pooled->total_resting_orders(), oracle.total_resting_orders());
}
