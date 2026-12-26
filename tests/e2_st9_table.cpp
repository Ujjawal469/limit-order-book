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
    } else if (const auto* cancelled = std::get_if<lob::Cancelled>(&a)) {
      const auto* other = std::get_if<lob::Cancelled>(&b);
      ASSERT_NE(other, nullptr);
      EXPECT_EQ(cancelled->order_id, other->order_id);
      EXPECT_EQ(cancelled->cancelled_qty, other->cancelled_qty);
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

lob::PooledOrderBook MakeBook(lob::PooledOrderBook::LadderKind kind) {
  std::optional<lob::PooledOrderBook> book = lob::PooledOrderBook::create(4, 5, 90, 110, kind);
  EXPECT_TRUE(book.has_value());
  return std::move(*book);
}

void RunAc37(lob::PooledOrderBook& book) {
  ExpectAccepted(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 1);
  ExpectAccepted(book.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc), 2, 2);
  ExpectCancelled(book.cancel(1), 3, 1, 10);
  EXPECT_FALSE(book.find_order(1).has_value());
  ExpectOnlyRejected(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 4, 1,
                     lob::RejectReason::DuplicateOrderId);
  ExpectAccepted(book.add(6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 5, 6);
  const std::optional<lob::PooledOrderBook::OrderDetail> six = book.find_order(6);
  ASSERT_TRUE(six.has_value());
  EXPECT_EQ(six->price, 100);
  EXPECT_EQ(six->remaining, 10u);
  const std::optional<lob::PooledOrderBook::OrderDetail> two = book.find_order(2);
  ASSERT_TRUE(two.has_value());
  EXPECT_EQ(two->remaining, 10u);
}

void RunAc38(lob::PooledOrderBook& book) {
  ExpectAccepted(book.add(0, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 0);
  const std::optional<lob::PooledOrderBook::OrderDetail> found = book.find_order(0);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->price, 100);
  EXPECT_EQ(found->remaining, 10u);
  ExpectCancelled(book.cancel(0), 2, 0, 10);
  EXPECT_FALSE(book.find_order(0).has_value());
  ExpectOnlyRejected(book.add(0, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 3, 0,
                     lob::RejectReason::DuplicateOrderId);
}

}  // namespace

TEST(E2St9Table, Ac36ValidCreateReturnsABookAndSequenceStartsAtOne) {
  EXPECT_FALSE(
      lob::PooledOrderBook::create(4, 5, 0, 110, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
  EXPECT_FALSE(
      lob::PooledOrderBook::create(0, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct)
          .has_value());
  std::optional<lob::PooledOrderBook> book =
      lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  ExpectOnlyRejected(book->add(1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 1, 1,
                     lob::RejectReason::InvalidQuantity);
}

TEST(E2St9Table, Ac37CollidingIdIsFoundAndCancelledIdStaysAccepted) {
  lob::PooledOrderBook pooled = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::OrderBook oracle;

  const lob::CommandResult pooled_one =
      pooled.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_one =
      oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_one, oracle_one);
  EXPECT_EQ(pooled_one.sequence, 1u);

  const lob::CommandResult pooled_two =
      pooled.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_two =
      oracle.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_two, oracle_two);
  EXPECT_EQ(pooled_two.sequence, 2u);

  const lob::CommandResult pooled_cancel = pooled.cancel(1);
  const lob::CommandResult oracle_cancel = oracle.cancel(1);
  ExpectSameEvents(pooled_cancel, oracle_cancel);
  EXPECT_EQ(pooled_cancel.sequence, 3u);
  ExpectSameFind(pooled.find_order(1), oracle.find_order(1));
  EXPECT_FALSE(pooled.find_order(1).has_value());

  const lob::CommandResult pooled_dup =
      pooled.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_dup =
      oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_dup, oracle_dup);
  EXPECT_EQ(pooled_dup.sequence, 4u);

  const lob::CommandResult pooled_six =
      pooled.add(6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_six =
      oracle.add(6, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_six, oracle_six);
  EXPECT_EQ(pooled_six.sequence, 5u);

  ExpectSameFind(pooled.find_order(6), oracle.find_order(6));
  const std::optional<lob::PooledOrderBook::OrderDetail> six = pooled.find_order(6);
  ASSERT_TRUE(six.has_value());
  EXPECT_EQ(six->price, 100);
  EXPECT_EQ(six->remaining, 10u);
  ExpectSameFind(pooled.find_order(2), oracle.find_order(2));
  const std::optional<lob::PooledOrderBook::OrderDetail> two = pooled.find_order(2);
  ASSERT_TRUE(two.has_value());
  EXPECT_EQ(two->remaining, 10u);
}

TEST(E2St9Table, Ac38OrderIdZeroCanBeAcceptedFoundAndCancelled) {
  lob::PooledOrderBook pooled = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::OrderBook oracle;

  const lob::CommandResult pooled_add =
      pooled.add(0, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_add =
      oracle.add(0, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_add, oracle_add);
  ExpectSameFind(pooled.find_order(0), oracle.find_order(0));
  const std::optional<lob::PooledOrderBook::OrderDetail> found = pooled.find_order(0);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->price, 100);
  EXPECT_EQ(found->remaining, 10u);

  const lob::CommandResult pooled_cancel = pooled.cancel(0);
  const lob::CommandResult oracle_cancel = oracle.cancel(0);
  ExpectSameEvents(pooled_cancel, oracle_cancel);
  ExpectSameFind(pooled.find_order(0), oracle.find_order(0));
  EXPECT_FALSE(pooled.find_order(0).has_value());

  const lob::CommandResult pooled_dup =
      pooled.add(0, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_dup =
      oracle.add(0, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_dup, oracle_dup);
}

TEST(E2St9Table, Ac43RingMatchesDirectForAc36Ac37AndAc38) {
  EXPECT_FALSE(
      lob::PooledOrderBook::create(4, 5, 0, 110, lob::PooledOrderBook::LadderKind::Ring)
          .has_value());
  EXPECT_FALSE(
      lob::PooledOrderBook::create(0, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring)
          .has_value());

  std::optional<lob::PooledOrderBook> direct_create =
      lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  std::optional<lob::PooledOrderBook> ring_create =
      lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Ring);
  ASSERT_TRUE(direct_create.has_value());
  ASSERT_TRUE(ring_create.has_value());
  ExpectSameEvents(direct_create->add(1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc),
                   ring_create->add(1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc));

  lob::PooledOrderBook direct37 = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring37 = MakeBook(lob::PooledOrderBook::LadderKind::Ring);
  RunAc37(direct37);
  RunAc37(ring37);
  EXPECT_FALSE(direct37.find_order(1).has_value());
  EXPECT_FALSE(ring37.find_order(1).has_value());
  ExpectSamePooledFind(direct37.find_order(2), ring37.find_order(2));
  ExpectSamePooledFind(direct37.find_order(6), ring37.find_order(6));

  lob::PooledOrderBook direct38 = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring38 = MakeBook(lob::PooledOrderBook::LadderKind::Ring);
  RunAc38(direct38);
  RunAc38(ring38);
  ExpectSamePooledFind(direct38.find_order(0), ring38.find_order(0));
}
