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

void ExpectQuote(const std::optional<lob::PooledOrderBook::Quote>& quote, lob::Price price,
                 lob::Quantity total, std::uint64_t count) {
  ASSERT_TRUE(quote.has_value());
  EXPECT_EQ(quote->price, price);
  EXPECT_EQ(quote->total, total);
  EXPECT_EQ(quote->count, count);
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

lob::PooledOrderBook MakeBook(lob::PooledOrderBook::LadderKind kind) {
  std::optional<lob::PooledOrderBook> book = lob::PooledOrderBook::create(4, 5, 90, 110, kind);
  EXPECT_TRUE(book.has_value());
  return std::move(*book);
}

void RunAc27(lob::PooledOrderBook& book) {
  ExpectAccepted(book.add(1, lob::Side::Buy, 90, 10, lob::TimeInForce::Gtc), 1, 1);
  ExpectAccepted(book.add(2, lob::Side::Sell, 110, 5, lob::TimeInForce::Gtc), 2, 2);
  ExpectQuote(book.best_bid(), 90, 10, 1);
  ExpectQuote(book.best_ask(), 110, 5, 1);
  ASSERT_TRUE(book.spread().has_value());
  EXPECT_EQ(*book.spread(), 20);
}

void RunAc28(lob::PooledOrderBook& book) {
  ExpectAccepted(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 1);
  ExpectAccepted(book.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc), 2, 2);
  ExpectOnlyRejected(book.add(3, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 3, 3,
                     lob::RejectReason::PriceOutsideWindow);
  ExpectQuote(book.best_bid(), 100, 10, 1);
  EXPECT_EQ(book.bid_level_count(), 2u);
  EXPECT_FALSE(book.find_order(3).has_value());
  ExpectOnlyRejected(book.add(3, lob::Side::Buy, 111, 10, lob::TimeInForce::Gtc), 4, 3,
                     lob::RejectReason::PriceOutsideWindow);
  ExpectOnlyRejected(book.add(4, lob::Side::Buy, 89, 0, lob::TimeInForce::Gtc), 5, 4,
                     lob::RejectReason::InvalidQuantity);
  ExpectOnlyRejected(book.add(1, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 6, 1,
                     lob::RejectReason::DuplicateOrderId);
}

void RunAc31(lob::PooledOrderBook& book) {
  ExpectAccepted(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 1);
  ExpectAccepted(book.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc), 2, 2);
  const lob::CommandResult cancelled = book.cancel(1);
  EXPECT_EQ(cancelled.sequence, 3u);
  ExpectQuote(book.best_bid(), 99, 10, 1);
  const lob::PooledOrderBook::LevelView cleared = book.level_at(lob::Side::Buy, 100);
  EXPECT_TRUE(cleared.orders.empty());
  EXPECT_EQ(cleared.total, 0u);
  EXPECT_EQ(cleared.count, 0u);
  EXPECT_EQ(book.bid_level_count(), 1u);
}

void RunAc32(lob::PooledOrderBook& book) {
  ExpectAccepted(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 1);
  ExpectAccepted(book.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc), 2, 2);
  ExpectAccepted(book.add(3, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc), 3, 3);
  ExpectQuote(book.best_bid(), 100, 10, 1);
  ExpectQuote(book.best_ask(), 101, 5, 1);
  ASSERT_TRUE(book.spread().has_value());
  EXPECT_EQ(*book.spread(), 1);
  const auto depth = book.depth(lob::Side::Buy, 2);
  ASSERT_EQ(depth.size(), 2u);
  EXPECT_EQ(depth[0].price, 100);
  EXPECT_EQ(depth[1].price, 99);
  const lob::PooledOrderBook::LevelView inside = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(inside.orders.size(), 1u);
  EXPECT_EQ(inside.orders.front().id, 1u);
  const lob::PooledOrderBook::LevelView outside = book.level_at(lob::Side::Buy, 89);
  EXPECT_TRUE(outside.orders.empty());
  EXPECT_EQ(outside.total, 0u);
  EXPECT_EQ(outside.count, 0u);
  const lob::CommandResult next = book.add(4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  EXPECT_EQ(next.sequence, 4u);
}

void ExpectSameWindowBooks(const lob::PooledOrderBook& left, const lob::PooledOrderBook& right) {
  ExpectSameQuote(left.best_bid(), right.best_bid());
  ExpectSameQuote(left.best_ask(), right.best_ask());
  ASSERT_EQ(left.spread().has_value(), right.spread().has_value());
  if (left.spread().has_value()) {
    EXPECT_EQ(*left.spread(), *right.spread());
  }
  EXPECT_EQ(left.bid_level_count(), right.bid_level_count());
  EXPECT_EQ(left.ask_level_count(), right.ask_level_count());
}

}  // namespace

TEST(E2St8Window, Ac28OutsideWindowAddIsPriceOutsideWindowAndExistingRejectWins) {
  lob::PooledOrderBook book = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  RunAc28(book);
  const lob::PooledOrderBook::LevelView outside = book.level_at(lob::Side::Buy, 89);
  EXPECT_TRUE(outside.orders.empty());
  EXPECT_EQ(outside.total, 0u);
  EXPECT_EQ(outside.count, 0u);

  lob::PooledOrderBook fok = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  ExpectOnlyRejected(fok.add(1, lob::Side::Buy, 89, 10, lob::TimeInForce::Fok), 1, 1,
                     lob::RejectReason::FokInsufficientLiquidity);
}

TEST(E2St8Window, Ac29OutsideWindowPriceWinsOverCapacityExhausted) {
  std::optional<lob::PooledOrderBook> created =
      lob::PooledOrderBook::create(1, 3, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(created.has_value());
  lob::PooledOrderBook& book = *created;
  ExpectAccepted(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 1);
  const std::optional<lob::PooledOrderBook::OrderDetail> before = book.find_order(1);
  ASSERT_TRUE(before.has_value());
  ExpectOnlyRejected(book.add(2, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 2, 2,
                     lob::RejectReason::PriceOutsideWindow);
  const std::optional<lob::PooledOrderBook::OrderDetail> after = book.find_order(1);
  ASSERT_TRUE(after.has_value());
  EXPECT_EQ(after->price, before->price);
  EXPECT_EQ(after->remaining, before->remaining);
  EXPECT_FALSE(book.find_order(2).has_value());
  ExpectOnlyRejected(book.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc), 3, 2,
                     lob::RejectReason::CapacityExhausted);
}

TEST(E2St8Window, Ac30OutsideWindowModifyIsPriceOutsideWindowAndExistingModifyRejectWins) {
  lob::PooledOrderBook book = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  ExpectAccepted(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 1);
  ExpectOnlyRejected(book.modify(1, 89, 10), 2, 1, lob::RejectReason::PriceOutsideWindow);
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->price, 100);
  EXPECT_EQ(book.find_order(1)->remaining, 10u);
  ExpectOnlyRejected(book.modify(1, 89, 0), 3, 1, lob::RejectReason::InvalidQuantity);
  ExpectOnlyRejected(book.modify(1, 0, 10), 4, 1, lob::RejectReason::InvalidPrice);
  ExpectOnlyRejected(book.modify(2, 89, 10), 5, 2, lob::RejectReason::UnknownOrderId);
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->price, 100);
  EXPECT_EQ(book.find_order(1)->remaining, 10u);
  const lob::PooledOrderBook::LevelView level = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(level.orders.size(), 1u);
  EXPECT_EQ(level.orders.front().id, 1u);
  ExpectOnlyRejected(book.modify(1, 111, 10), 6, 1, lob::RejectReason::PriceOutsideWindow);
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->price, 100);
  ExpectOnlyRejected(book.cancel(9), 7, 9, lob::RejectReason::UnknownOrderId);
}

TEST(E2St8Window, ExistingAddRejectsWinAndFirstOutsideCommandUsesSequenceOne) {
  lob::PooledOrderBook book = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  ExpectOnlyRejected(book.add(1, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 1, 1,
                     lob::RejectReason::PriceOutsideWindow);
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_EQ(book.bid_level_count(), 0u);
  EXPECT_EQ(book.total_resting_orders(), 0u);
  ExpectOnlyRejected(book.add(2, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 2, 2,
                     lob::RejectReason::InvalidQuantity);

  lob::PooledOrderBook checks = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  ExpectOnlyRejected(checks.add(1, lob::Side::Buy, 0, 10, lob::TimeInForce::Gtc), 1, 1,
                     lob::RejectReason::InvalidPrice);
  ExpectOnlyRejected(checks.add(2, lob::Side::Buy, -1, 10, lob::TimeInForce::Gtc), 2, 2,
                     lob::RejectReason::InvalidPrice);
  ExpectOnlyRejected(
      checks.add(3, lob::Side::Buy, 89, 10, static_cast<lob::TimeInForce>(4)), 3, 3,
      lob::RejectReason::InvalidTimeInForce);
  ExpectAccepted(checks.add(4, lob::Side::Sell, 110, 5, lob::TimeInForce::Gtc), 4, 4);
  ExpectOnlyRejected(checks.add(5, lob::Side::Buy, 111, 5, lob::TimeInForce::PostOnly), 5, 5,
                     lob::RejectReason::PostOnlyWouldCross);
}

TEST(E2St8Window, Ac33RingMatchesDirectIncludingPriceOutsideWindow) {
  lob::PooledOrderBook direct27 = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring27 = MakeBook(lob::PooledOrderBook::LadderKind::Ring);
  RunAc27(direct27);
  RunAc27(ring27);
  ExpectSameWindowBooks(direct27, ring27);
  ExpectOnlyRejected(direct27.add(3, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 3, 3,
                     lob::RejectReason::PriceOutsideWindow);
  ExpectOnlyRejected(ring27.add(3, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 3, 3,
                     lob::RejectReason::PriceOutsideWindow);
  ExpectQuote(ring27.best_bid(), 90, 10, 1);
  ExpectQuote(ring27.best_ask(), 110, 5, 1);

  lob::PooledOrderBook direct28 = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring28 = MakeBook(lob::PooledOrderBook::LadderKind::Ring);
  RunAc28(direct28);
  RunAc28(ring28);
  ExpectSameWindowBooks(direct28, ring28);
  EXPECT_FALSE(direct28.find_order(3).has_value());
  EXPECT_FALSE(ring28.find_order(3).has_value());
  ExpectOnlyRejected(direct28.add(5, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 7, 5,
                     lob::RejectReason::PriceOutsideWindow);
  ExpectOnlyRejected(ring28.add(5, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 7, 5,
                     lob::RejectReason::PriceOutsideWindow);
  ExpectQuote(ring28.best_bid(), 100, 10, 1);
  EXPECT_EQ(ring28.bid_level_count(), 2u);

  lob::PooledOrderBook direct_fok = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring_fok = MakeBook(lob::PooledOrderBook::LadderKind::Ring);
  ExpectSameEvents(direct_fok.add(1, lob::Side::Buy, 89, 10, lob::TimeInForce::Fok),
                   ring_fok.add(1, lob::Side::Buy, 89, 10, lob::TimeInForce::Fok));
  ExpectOnlyRejected(ring_fok.add(2, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 2, 2,
                     lob::RejectReason::PriceOutsideWindow);

  lob::PooledOrderBook direct31 = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring31 = MakeBook(lob::PooledOrderBook::LadderKind::Ring);
  RunAc31(direct31);
  RunAc31(ring31);
  ExpectSameWindowBooks(direct31, ring31);
  ExpectOnlyRejected(direct31.add(3, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 4, 3,
                     lob::RejectReason::PriceOutsideWindow);
  ExpectOnlyRejected(ring31.add(3, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 4, 3,
                     lob::RejectReason::PriceOutsideWindow);
  ExpectQuote(ring31.best_bid(), 99, 10, 1);

  lob::PooledOrderBook direct32 = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring32 = MakeBook(lob::PooledOrderBook::LadderKind::Ring);
  RunAc32(direct32);
  RunAc32(ring32);
  ExpectSameWindowBooks(direct32, ring32);
  ExpectOnlyRejected(direct32.add(5, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 5, 5,
                     lob::RejectReason::PriceOutsideWindow);
  ExpectOnlyRejected(ring32.add(5, lob::Side::Buy, 89, 10, lob::TimeInForce::Gtc), 5, 5,
                     lob::RejectReason::PriceOutsideWindow);
  ExpectQuote(ring32.best_bid(), 100, 10, 1);
  ExpectQuote(ring32.best_ask(), 101, 5, 1);
  EXPECT_TRUE(ring32.level_at(lob::Side::Buy, 89).orders.empty());
}
