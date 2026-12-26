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

void ExpectAccepted(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_FALSE(result.events.empty());
  const auto* accepted = std::get_if<lob::Accepted>(&result.events.front());
  ASSERT_NE(accepted, nullptr);
  EXPECT_EQ(accepted->order_id, id);
}

void ExpectCancelled(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                     lob::Quantity qty) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 1u);
  const auto* cancelled = std::get_if<lob::Cancelled>(&result.events.front());
  ASSERT_NE(cancelled, nullptr);
  EXPECT_EQ(cancelled->order_id, id);
  EXPECT_EQ(cancelled->cancelled_qty, qty);
}

void ExpectSameEvents(const lob::CommandResult& left, const lob::CommandResult& right) {
  EXPECT_EQ(left.sequence, right.sequence);
  ASSERT_EQ(left.events.size(), right.events.size());
  for (std::size_t index = 0; index < left.events.size(); ++index) {
    const lob::Event& a = left.events[index];
    const lob::Event& b = right.events[index];
    ASSERT_EQ(a.index(), b.index());
    if (const auto* accepted = std::get_if<lob::Accepted>(&a)) {
      const auto* other = std::get_if<lob::Accepted>(&b);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(accepted->order_id, other->order_id);
      EXPECT_EQ(accepted->side, other->side);
      EXPECT_EQ(accepted->price, other->price);
      EXPECT_EQ(accepted->qty, other->qty);
      EXPECT_EQ(accepted->time_in_force, other->time_in_force);
    } else if (const auto* rejected = std::get_if<lob::Rejected>(&a)) {
      const auto* other = std::get_if<lob::Rejected>(&b);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(rejected->order_id, other->order_id);
      EXPECT_EQ(rejected->reason, other->reason);
    } else if (const auto* trade = std::get_if<lob::Trade>(&a)) {
      const auto* other = std::get_if<lob::Trade>(&b);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(trade->maker_id, other->maker_id);
      EXPECT_EQ(trade->taker_id, other->taker_id);
      EXPECT_EQ(trade->taker_side, other->taker_side);
      EXPECT_EQ(trade->price, other->price);
      EXPECT_EQ(trade->qty, other->qty);
      EXPECT_EQ(trade->maker_remaining, other->maker_remaining);
      EXPECT_EQ(trade->taker_remaining, other->taker_remaining);
    } else if (const auto* cancelled = std::get_if<lob::Cancelled>(&a)) {
      const auto* other = std::get_if<lob::Cancelled>(&b);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(cancelled->order_id, other->order_id);
      EXPECT_EQ(cancelled->cancelled_qty, other->cancelled_qty);
    } else if (const auto* modified = std::get_if<lob::Modified>(&a)) {
      const auto* other = std::get_if<lob::Modified>(&b);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(modified->order_id, other->order_id);
      EXPECT_EQ(modified->old_price, other->old_price);
      EXPECT_EQ(modified->new_price, other->new_price);
      EXPECT_EQ(modified->old_qty, other->old_qty);
      EXPECT_EQ(modified->new_qty, other->new_qty);
      EXPECT_EQ(modified->priority_preserved, other->priority_preserved);
    } else {
      FAIL() << "unexpected event";
    }
  }
}

void ExpectSameFind(const std::optional<lob::PooledOrderBook::OrderDetail>& pooled,
                    const std::optional<lob::OrderBook::OrderDetail>& oracle) {
  ASSERT_EQ(pooled.has_value(), oracle.has_value());
  if (!pooled.has_value()) {
    return;
  }
  EXPECT_EQ(pooled->side, oracle->side);
  EXPECT_EQ(pooled->price, oracle->price);
  EXPECT_EQ(pooled->initial, oracle->initial);
  EXPECT_EQ(pooled->remaining, oracle->remaining);
  EXPECT_EQ(pooled->filled, oracle->filled);
}

void ExpectSamePooledFind(const std::optional<lob::PooledOrderBook::OrderDetail>& left,
                          const std::optional<lob::PooledOrderBook::OrderDetail>& right) {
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

void ExpectSameQuote(const std::optional<lob::PooledOrderBook::Quote>& left,
                     const std::optional<lob::PooledOrderBook::Quote>& right) {
  ASSERT_EQ(left.has_value(), right.has_value());
  if (!left.has_value()) {
    return;
  }
  EXPECT_EQ(left->price, right->price);
  EXPECT_EQ(left->total, right->total);
  EXPECT_EQ(left->count, right->count);
}

lob::PooledOrderBook MakeWindowBook(std::uint64_t max_resting, std::uint64_t max_accepted,
                                    lob::Price min_price, lob::Price max_price,
                                    lob::PooledOrderBook::LadderKind kind) {
  std::optional<lob::PooledOrderBook> book =
      lob::PooledOrderBook::create(max_resting, max_accepted, min_price, max_price, kind);
  EXPECT_TRUE(book.has_value());
  return std::move(*book);
}

lob::PooledOrderBook MakeAc39Book(lob::PooledOrderBook::LadderKind kind) {
  return MakeWindowBook(4, 5, 90, 110, kind);
}

void RunAc37(lob::PooledOrderBook& book) {
  ExpectAccepted(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 1);
  ExpectAccepted(book.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc), 2, 2);
  ExpectCancelled(book.cancel(1), 3, 1, 10);
  EXPECT_FALSE(book.find_order(1).has_value());
  ExpectOnlyRejected(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 4, 1,
                     lob::RejectReason::DuplicateOrderId);
  ExpectAccepted(book.add(6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 5, 6);
}

void PrepareAc39ThroughCancel(lob::PooledOrderBook& book) {
  ExpectAccepted(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 1);
  ExpectAccepted(book.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc), 2, 2);
  ExpectCancelled(book.cancel(1), 3, 1, 10);
  ExpectAccepted(book.add(6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 4, 6);
  ExpectAccepted(book.add(3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc), 5, 3);
  ExpectAccepted(book.add(4, lob::Side::Buy, 97, 10, lob::TimeInForce::Gtc), 6, 4);
  ExpectCancelled(book.cancel(2), 7, 2, 10);
  EXPECT_FALSE(book.find_order(2).has_value());
}

}  // namespace

TEST(E2St10Capacity, Ac39FullTableRejectsANewIdWithCapacityExhausted) {
  lob::PooledOrderBook book = MakeAc39Book(lob::PooledOrderBook::LadderKind::Direct);
  ExpectAccepted(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 1);
  ExpectAccepted(book.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc), 2, 2);
  ExpectCancelled(book.cancel(1), 3, 1, 10);
  ExpectAccepted(book.add(6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 4, 6);
  ExpectAccepted(book.add(3, lob::Side::Buy, 98, 10, lob::TimeInForce::Gtc), 5, 3);
  ExpectAccepted(book.add(4, lob::Side::Buy, 97, 10, lob::TimeInForce::Gtc), 6, 4);
  ExpectCancelled(book.cancel(2), 7, 2, 10);
  EXPECT_FALSE(book.find_order(2).has_value());

  const std::optional<lob::PooledOrderBook::OrderDetail> before = book.find_order(6);
  ASSERT_TRUE(before.has_value());
  EXPECT_EQ(before->price, 100);
  EXPECT_EQ(before->remaining, 10u);

  ExpectOnlyRejected(book.add(7, lob::Side::Buy, 96, 10, lob::TimeInForce::Gtc), 8, 7,
                     lob::RejectReason::CapacityExhausted);

  const std::optional<lob::PooledOrderBook::OrderDetail> after = book.find_order(6);
  ASSERT_TRUE(after.has_value());
  EXPECT_EQ(after->price, before->price);
  EXPECT_EQ(after->remaining, before->remaining);
  EXPECT_EQ(after->filled, before->filled);
  EXPECT_FALSE(book.find_order(7).has_value());
  ExpectOnlyRejected(book.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc), 9, 2,
                     lob::RejectReason::DuplicateOrderId);
}

TEST(E2St10Capacity, Ac40ExistingRejectAndPriceOutsideWindowWinOverAFullTable) {
  lob::PooledOrderBook duplicate = MakeAc39Book(lob::PooledOrderBook::LadderKind::Direct);
  PrepareAc39ThroughCancel(duplicate);
  ExpectOnlyRejected(duplicate.add(6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 8, 6,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(duplicate.find_order(6).has_value());

  lob::PooledOrderBook quantity = MakeAc39Book(lob::PooledOrderBook::LadderKind::Direct);
  PrepareAc39ThroughCancel(quantity);
  ExpectOnlyRejected(quantity.add(7, lob::Side::Buy, 96, 0, lob::TimeInForce::Gtc), 8, 7,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_FALSE(quantity.find_order(7).has_value());

  lob::PooledOrderBook outside = MakeAc39Book(lob::PooledOrderBook::LadderKind::Direct);
  PrepareAc39ThroughCancel(outside);
  ExpectOnlyRejected(outside.add(7, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 8, 7,
                     lob::RejectReason::PriceOutsideWindow);
  EXPECT_FALSE(outside.find_order(7).has_value());
}

TEST(E2St10Capacity, Ac41CancelAndModifyOfACollidingIdKeepTheOracleResult) {
  lob::PooledOrderBook pooled = MakeAc39Book(lob::PooledOrderBook::LadderKind::Direct);
  lob::OrderBook oracle;

  ExpectSameEvents(pooled.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc),
                   oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc));
  ExpectSameEvents(pooled.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc),
                   oracle.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc));
  ExpectSameEvents(pooled.cancel(1), oracle.cancel(1));
  ExpectSameEvents(pooled.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc),
                   oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc));
  ExpectSameEvents(pooled.add(6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc),
                   oracle.add(6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc));

  const lob::CommandResult pooled_modify = pooled.modify(6, 100, 4);
  const lob::CommandResult oracle_modify = oracle.modify(6, 100, 4);
  ExpectSameEvents(pooled_modify, oracle_modify);
  EXPECT_EQ(pooled_modify.sequence, 6u);
  ExpectSameFind(pooled.find_order(6), oracle.find_order(6));
  const std::optional<lob::PooledOrderBook::OrderDetail> six = pooled.find_order(6);
  ASSERT_TRUE(six.has_value());
  EXPECT_EQ(six->remaining, 4u);

  const lob::CommandResult pooled_cancel = pooled.cancel(6);
  const lob::CommandResult oracle_cancel = oracle.cancel(6);
  ExpectSameEvents(pooled_cancel, oracle_cancel);
  EXPECT_EQ(pooled_cancel.sequence, 7u);
  ExpectCancelled(pooled_cancel, 7, 6, 4);
  ExpectSameFind(pooled.find_order(6), oracle.find_order(6));
  EXPECT_FALSE(pooled.find_order(6).has_value());

  const lob::CommandResult pooled_missing = pooled.modify(1, 100, 10);
  const lob::CommandResult oracle_missing = oracle.modify(1, 100, 10);
  ExpectSameEvents(pooled_missing, oracle_missing);
  EXPECT_EQ(pooled_missing.sequence, 8u);
  ExpectOnlyRejected(pooled_missing, 8, 1, lob::RejectReason::UnknownOrderId);
}

TEST(E2St10Capacity, Ac42NeverRestingAcceptOccupiesATableEntry) {
  lob::PooledOrderBook pooled =
      MakeWindowBook(1, 2, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  lob::OrderBook oracle;

  ExpectSameEvents(pooled.add(1, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc),
                   oracle.add(1, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc));
  ExpectSameEvents(pooled.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Ioc),
                   oracle.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Ioc));
  EXPECT_EQ(pooled.total_resting_orders(), 0u);
  EXPECT_EQ(oracle.total_resting_orders(), 0u);
  EXPECT_FALSE(pooled.find_order(1).has_value());
  EXPECT_FALSE(pooled.find_order(2).has_value());
  ExpectSameFind(pooled.find_order(1), oracle.find_order(1));
  ExpectSameFind(pooled.find_order(2), oracle.find_order(2));

  ExpectOnlyRejected(pooled.add(3, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc), 3, 3,
                     lob::RejectReason::CapacityExhausted);
  EXPECT_FALSE(pooled.find_order(3).has_value());
  EXPECT_EQ(pooled.total_resting_orders(), 0u);
}

TEST(E2St10Capacity, Ac44OrderBookIsUnchangedByTheIdTableStory) {
  lob::OrderBook oracle;
  ExpectAccepted(oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 1);
  ExpectAccepted(oracle.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc), 2, 2);
  ExpectCancelled(oracle.cancel(1), 3, 1, 10);
  ExpectOnlyRejected(oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 4, 1,
                     lob::RejectReason::DuplicateOrderId);
  ExpectAccepted(oracle.add(6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 5, 6);

  const std::optional<lob::OrderBook::OrderDetail> two = oracle.find_order(2);
  ASSERT_TRUE(two.has_value());
  EXPECT_EQ(two->price, 99);
  EXPECT_EQ(two->remaining, 10u);
  const std::optional<lob::OrderBook::OrderDetail> six = oracle.find_order(6);
  ASSERT_TRUE(six.has_value());
  EXPECT_EQ(six->price, 100);
  EXPECT_EQ(six->remaining, 10u);
  EXPECT_FALSE(oracle.find_order(1).has_value());
}

TEST(E2St10Capacity, Ac43RingMatchesDirectForAc39ThroughAc42) {
  lob::PooledOrderBook direct39 = MakeAc39Book(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring39 = MakeAc39Book(lob::PooledOrderBook::LadderKind::Ring);
  PrepareAc39ThroughCancel(direct39);
  PrepareAc39ThroughCancel(ring39);
  ExpectSameEvents(direct39.add(7, lob::Side::Buy, 96, 10, lob::TimeInForce::Gtc),
                   ring39.add(7, lob::Side::Buy, 96, 10, lob::TimeInForce::Gtc));
  ExpectSamePooledFind(direct39.find_order(6), ring39.find_order(6));
  ExpectSamePooledFind(direct39.find_order(7), ring39.find_order(7));
  ExpectSameQuote(direct39.best_bid(), ring39.best_bid());
  ExpectSameEvents(direct39.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc),
                   ring39.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc));

  lob::PooledOrderBook direct_dup = MakeAc39Book(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring_dup = MakeAc39Book(lob::PooledOrderBook::LadderKind::Ring);
  PrepareAc39ThroughCancel(direct_dup);
  PrepareAc39ThroughCancel(ring_dup);
  ExpectSameEvents(direct_dup.add(6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc),
                   ring_dup.add(6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc));

  lob::PooledOrderBook direct_qty = MakeAc39Book(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring_qty = MakeAc39Book(lob::PooledOrderBook::LadderKind::Ring);
  PrepareAc39ThroughCancel(direct_qty);
  PrepareAc39ThroughCancel(ring_qty);
  ExpectSameEvents(direct_qty.add(7, lob::Side::Buy, 96, 0, lob::TimeInForce::Gtc),
                   ring_qty.add(7, lob::Side::Buy, 96, 0, lob::TimeInForce::Gtc));
  ExpectSamePooledFind(direct_qty.find_order(7), ring_qty.find_order(7));

  lob::PooledOrderBook direct_out = MakeAc39Book(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring_out = MakeAc39Book(lob::PooledOrderBook::LadderKind::Ring);
  PrepareAc39ThroughCancel(direct_out);
  PrepareAc39ThroughCancel(ring_out);
  ExpectSameEvents(direct_out.add(7, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc),
                   ring_out.add(7, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc));
  ExpectSamePooledFind(direct_out.find_order(7), ring_out.find_order(7));

  lob::PooledOrderBook direct41 = MakeAc39Book(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring41 = MakeAc39Book(lob::PooledOrderBook::LadderKind::Ring);
  RunAc37(direct41);
  RunAc37(ring41);
  ExpectSameEvents(direct41.modify(6, 100, 4), ring41.modify(6, 100, 4));
  ExpectSamePooledFind(direct41.find_order(6), ring41.find_order(6));
  ExpectSameEvents(direct41.cancel(6), ring41.cancel(6));
  ExpectSamePooledFind(direct41.find_order(6), ring41.find_order(6));
  ExpectSameEvents(direct41.modify(1, 100, 10), ring41.modify(1, 100, 10));
  ExpectSameQuote(direct41.best_bid(), ring41.best_bid());

  lob::PooledOrderBook direct42 =
      MakeWindowBook(1, 2, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring42 =
      MakeWindowBook(1, 2, 1, 1000, lob::PooledOrderBook::LadderKind::Ring);
  ExpectSameEvents(direct42.add(1, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc),
                   ring42.add(1, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc));
  ExpectSameEvents(direct42.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Ioc),
                   ring42.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Ioc));
  EXPECT_EQ(direct42.total_resting_orders(), ring42.total_resting_orders());
  ExpectSamePooledFind(direct42.find_order(1), ring42.find_order(1));
  ExpectSamePooledFind(direct42.find_order(2), ring42.find_order(2));
  ExpectSameEvents(direct42.add(3, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc),
                   ring42.add(3, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc));
  ExpectSamePooledFind(direct42.find_order(3), ring42.find_order(3));
}

TEST(E2St10Capacity, ModifySucceedsWhileTheTableIsFull) {
  lob::PooledOrderBook book = MakeAc39Book(lob::PooledOrderBook::LadderKind::Direct);
  PrepareAc39ThroughCancel(book);
  const lob::CommandResult modified = book.modify(6, 100, 4);
  EXPECT_EQ(modified.sequence, 8u);
  ASSERT_EQ(modified.events.size(), 1u);
  const auto* event = std::get_if<lob::Modified>(&modified.events.front());
  ASSERT_NE(event, nullptr);
  EXPECT_EQ(event->order_id, 6u);
  EXPECT_EQ(event->new_qty, 4u);
  const std::optional<lob::PooledOrderBook::OrderDetail> six = book.find_order(6);
  ASSERT_TRUE(six.has_value());
  EXPECT_EQ(six->remaining, 4u);
}

TEST(E2St10Capacity, QueriesLeaveTheNextCommandSequenceUnchanged) {
  lob::PooledOrderBook book = MakeAc39Book(lob::PooledOrderBook::LadderKind::Direct);
  RunAc37(book);
  ASSERT_TRUE(book.find_order(6).has_value());
  ASSERT_TRUE(book.best_bid().has_value());
  const lob::CommandResult modified = book.modify(6, 100, 4);
  EXPECT_EQ(modified.sequence, 6u);
}
