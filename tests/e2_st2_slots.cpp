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

void RestAc3(lob::PooledOrderBook& pooled, lob::OrderBook& oracle) {
  const lob::CommandResult pooled_first =
      pooled.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_first =
      oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult pooled_second =
      pooled.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_second =
      oracle.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_first, oracle_first);
  ExpectSameEvents(pooled_second, oracle_second);
  EXPECT_EQ(pooled_first.sequence, 1u);
  EXPECT_EQ(pooled_second.sequence, 2u);
  ASSERT_EQ(pooled_first.events.size(), 1u);
  ASSERT_EQ(pooled_second.events.size(), 1u);
  EXPECT_NE(std::get_if<lob::Accepted>(&pooled_first.events.front()), nullptr);
  EXPECT_NE(std::get_if<lob::Accepted>(&pooled_second.events.front()), nullptr);
  ExpectSameFind(pooled, oracle, 1);
  ExpectSameFind(pooled, oracle, 2);
  ASSERT_TRUE(pooled.find_order(1).has_value());
  ASSERT_TRUE(pooled.find_order(2).has_value());
}

void BuildAc6Book(lob::PooledOrderBook& pooled) {
  ASSERT_EQ(pooled.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc).events.size(), 1u);
  ASSERT_EQ(pooled.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc).events.size(), 1u);
  const lob::CommandResult cancelled = pooled.cancel(1);
  ASSERT_EQ(cancelled.events.size(), 1u);
  EXPECT_NE(std::get_if<lob::Cancelled>(&cancelled.events.front()), nullptr);
  ASSERT_EQ(pooled.add(3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc).events.size(), 1u);
  const lob::CommandResult cancelled_two = pooled.cancel(2);
  ASSERT_EQ(cancelled_two.events.size(), 1u);
  EXPECT_NE(std::get_if<lob::Cancelled>(&cancelled_two.events.front()), nullptr);
}

}  // namespace

TEST(E2St2Slots, Ac3TwoRestingOrdersFillTheRestingCapacity) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(2, 3, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;
  RestAc3(*pooled, oracle);
  EXPECT_EQ(pooled->find_order(1)->price, 100);
  EXPECT_EQ(pooled->find_order(1)->remaining, 10u);
  EXPECT_EQ(pooled->find_order(2)->price, 99);
  EXPECT_EQ(pooled->find_order(2)->remaining, 10u);
}

TEST(E2St2Slots, Ac4ThirdRestingAddIsCapacityExhausted) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(2, 3, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;
  RestAc3(*pooled, oracle);
  const std::optional<lob::PooledOrderBook::OrderDetail> before_one = pooled->find_order(1);
  const std::optional<lob::PooledOrderBook::OrderDetail> before_two = pooled->find_order(2);

  const lob::CommandResult rejected =
      pooled->add(3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(rejected, 3, 3, lob::RejectReason::CapacityExhausted);

  const std::optional<lob::PooledOrderBook::OrderDetail> after_one = pooled->find_order(1);
  const std::optional<lob::PooledOrderBook::OrderDetail> after_two = pooled->find_order(2);
  ASSERT_TRUE(before_one.has_value());
  ASSERT_TRUE(before_two.has_value());
  ASSERT_TRUE(after_one.has_value());
  ASSERT_TRUE(after_two.has_value());
  EXPECT_EQ(after_one->price, before_one->price);
  EXPECT_EQ(after_one->remaining, before_one->remaining);
  EXPECT_EQ(after_two->price, before_two->price);
  EXPECT_EQ(after_two->remaining, before_two->remaining);
  EXPECT_FALSE(pooled->find_order(3).has_value());
}

TEST(E2St2Slots, Ac5CancelFreesARestingSlotAndKeepsTheIdAccepted) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(2, 3, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;
  RestAc3(*pooled, oracle);
  ExpectOnlyRejected(pooled->add(3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc), 3, 3,
                     lob::RejectReason::CapacityExhausted);

  const lob::CommandResult cancelled = pooled->cancel(1);
  EXPECT_EQ(cancelled.sequence, 4u);
  ASSERT_EQ(cancelled.events.size(), 1u);
  const auto* event = std::get_if<lob::Cancelled>(&cancelled.events.front());
  ASSERT_NE(event, nullptr);
  EXPECT_EQ(event->order_id, 1u);
  EXPECT_EQ(event->cancelled_qty, 10u);
  EXPECT_FALSE(pooled->find_order(1).has_value());

  const lob::CommandResult rested = pooled->add(3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc);
  EXPECT_EQ(rested.sequence, 5u);
  ASSERT_EQ(rested.events.size(), 1u);
  EXPECT_NE(std::get_if<lob::Accepted>(&rested.events.front()), nullptr);
  ASSERT_TRUE(pooled->find_order(3).has_value());
  EXPECT_EQ(pooled->find_order(3)->price, 98);
  EXPECT_EQ(pooled->find_order(3)->remaining, 10u);

  ExpectOnlyRejected(pooled->add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 6, 1,
                     lob::RejectReason::DuplicateOrderId);
}

TEST(E2St2Slots, Ac6FullAcceptedIdCapacityRejectsANewId) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(2, 3, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  BuildAc6Book(*pooled);
  const std::optional<lob::PooledOrderBook::OrderDetail> before = pooled->find_order(3);
  ASSERT_TRUE(before.has_value());

  const lob::CommandResult rejected =
      pooled->add(4, lob::Side::Buy, 97, 10, lob::TimeInForce::Gtc);
  ExpectOnlyRejected(rejected, 6, 4, lob::RejectReason::CapacityExhausted);

  const std::optional<lob::PooledOrderBook::OrderDetail> after = pooled->find_order(3);
  ASSERT_TRUE(after.has_value());
  EXPECT_EQ(after->price, before->price);
  EXPECT_EQ(after->remaining, before->remaining);
  EXPECT_FALSE(pooled->find_order(4).has_value());
  EXPECT_EQ(pooled->total_resting_orders(), 1u);
}

TEST(E2St2Slots, Ac7ExistingRejectWinsOverCapacityExhausted) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(2, 3, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  BuildAc6Book(*pooled);

  ExpectOnlyRejected(pooled->add(3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc), 6, 3,
                     lob::RejectReason::DuplicateOrderId);
  ExpectOnlyRejected(pooled->add(4, lob::Side::Buy, 97, 0, lob::TimeInForce::Gtc), 7, 4,
                     lob::RejectReason::InvalidQuantity);
}

TEST(E2St2Slots, Ac8NeverRestingAcceptUsesOnlyAnAcceptedIdRecord) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(1, 2, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;

  const lob::CommandResult pooled_sell =
      pooled->add(1, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_sell =
      oracle.add(1, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_sell, oracle_sell);

  const lob::CommandResult pooled_ioc =
      pooled->add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Ioc);
  const lob::CommandResult oracle_ioc =
      oracle.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Ioc);
  ExpectSameEvents(pooled_ioc, oracle_ioc);
  EXPECT_EQ(pooled->total_resting_orders(), 0u);
  EXPECT_EQ(oracle.total_resting_orders(), 0u);
  EXPECT_FALSE(pooled->find_order(1).has_value());
  EXPECT_FALSE(pooled->find_order(2).has_value());
  ExpectSameFind(*pooled, oracle, 1);
  ExpectSameFind(*pooled, oracle, 2);

  ExpectOnlyRejected(pooled->add(3, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc), 3, 3,
                     lob::RejectReason::CapacityExhausted);
  EXPECT_FALSE(pooled->find_order(3).has_value());
  EXPECT_EQ(pooled->total_resting_orders(), 0u);
}

TEST(E2St2Slots, ModifyKeepsThenFreesTheRestingSlot) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(1, 3, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;

  ExpectSameEvents(pooled->add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc),
                   oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc));
  ExpectSameEvents(pooled->modify(1, 100, 5), oracle.modify(1, 100, 5));
  ExpectSameFind(*pooled, oracle, 1);
  ASSERT_TRUE(pooled->find_order(1).has_value());
  EXPECT_EQ(pooled->find_order(1)->remaining, 5u);
  EXPECT_EQ(pooled->total_resting_orders(), 1u);

  ExpectSameEvents(pooled->add(2, lob::Side::Sell, 100, 5, lob::TimeInForce::Ioc),
                   oracle.add(2, lob::Side::Sell, 100, 5, lob::TimeInForce::Ioc));
  EXPECT_EQ(pooled->total_resting_orders(), 0u);
  EXPECT_FALSE(pooled->find_order(1).has_value());

  const lob::CommandResult rested = pooled->add(3, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  EXPECT_EQ(rested.sequence, 4u);
  ASSERT_EQ(rested.events.size(), 1u);
  EXPECT_NE(std::get_if<lob::Accepted>(&rested.events.front()), nullptr);
  ASSERT_TRUE(pooled->find_order(3).has_value());
  EXPECT_EQ(pooled->total_resting_orders(), 1u);
}
