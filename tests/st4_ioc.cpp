#include "lob/order_book.hpp"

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

void ExpectAccepted(const lob::Event& event, lob::OrderId id, lob::Side side, lob::Price price,
                    lob::Quantity qty, lob::TimeInForce tif) {
  const auto* accepted = std::get_if<lob::Accepted>(&event);
  ASSERT_NE(accepted, nullptr);
  EXPECT_EQ(accepted->order_id, id);
  EXPECT_EQ(accepted->side, side);
  EXPECT_EQ(accepted->price, price);
  EXPECT_EQ(accepted->qty, qty);
  EXPECT_EQ(accepted->time_in_force, tif);
}

void ExpectTrade(const lob::Event& event, lob::OrderId maker, lob::OrderId taker, lob::Side taker_side,
                 lob::Price price, lob::Quantity qty, lob::Quantity maker_remaining,
                 lob::Quantity taker_remaining) {
  const auto* trade = std::get_if<lob::Trade>(&event);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, maker);
  EXPECT_EQ(trade->taker_id, taker);
  EXPECT_EQ(trade->taker_side, taker_side);
  EXPECT_EQ(trade->price, price);
  EXPECT_EQ(trade->qty, qty);
  EXPECT_EQ(trade->maker_remaining, maker_remaining);
  EXPECT_EQ(trade->taker_remaining, taker_remaining);
}

void ExpectCancelled(const lob::Event& event, lob::OrderId id, lob::Quantity cancelled_qty) {
  const auto* cancelled = std::get_if<lob::Cancelled>(&event);
  ASSERT_NE(cancelled, nullptr);
  EXPECT_EQ(cancelled->order_id, id);
  EXPECT_EQ(cancelled->cancelled_qty, cancelled_qty);
}

void ExpectAbsent(const lob::OrderBook& book, lob::Side side, lob::Price price) {
  const lob::OrderBook::LevelView level = book.level_at(side, price);
  EXPECT_TRUE(level.orders.empty());
  EXPECT_EQ(level.total, 0u);
  EXPECT_EQ(level.count, 0u);
}

bool Contains(const lob::OrderBook& book, lob::Side side, lob::Price price, lob::OrderId id) {
  for (const lob::OrderBook::OrderView& order : book.level_at(side, price).orders) {
    if (order.id == id) {
      return true;
    }
  }
  return false;
}

}  // namespace

TEST(St4Ioc, Ac13PartialIocCancelsTheRemainder) {
  lob::OrderBook book;
  const lob::CommandResult first = book.add(1, lob::Side::Sell, 100, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult second = book.add(2, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(first.sequence, 1u);
  EXPECT_EQ(second.sequence, 2u);
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_EQ(book.best_ask()->price, 100);

  const lob::CommandResult ioc = book.add(3, lob::Side::Buy, 100, 50, lob::TimeInForce::Ioc);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(ioc.sequence, 3u);
  ASSERT_EQ(ioc.events.size(), 3u);
  ExpectAccepted(ioc.events[0], 3, lob::Side::Buy, 100, 50, lob::TimeInForce::Ioc);
  ExpectTrade(ioc.events[1], 1, 3, lob::Side::Buy, 100, 20, 0, 30);
  ExpectCancelled(ioc.events[2], 3, 30);

  const auto* trade = std::get_if<lob::Trade>(&ioc.events[1]);
  const auto* cancelled = std::get_if<lob::Cancelled>(&ioc.events[2]);
  ASSERT_NE(trade, nullptr);
  ASSERT_NE(cancelled, nullptr);
  EXPECT_EQ(trade->qty + 0u + cancelled->cancelled_qty, 50u);

  ExpectAbsent(book, lob::Side::Sell, 100);
  ExpectAbsent(book, lob::Side::Buy, 100);
  EXPECT_FALSE(Contains(book, lob::Side::Sell, 105, 3));
  EXPECT_FALSE(book.best_bid().has_value());

  const lob::OrderBook::LevelView ask_105 = book.level_at(lob::Side::Sell, 105);
  ASSERT_EQ(ask_105.orders.size(), 1u);
  EXPECT_EQ(ask_105.orders[0].id, 2u);
  EXPECT_EQ(ask_105.orders[0].remaining, 40u);
  EXPECT_EQ(ask_105.orders[0].filled, 0u);
  EXPECT_EQ(ask_105.orders[0].cancelled, 0u);
  EXPECT_EQ(ask_105.total, 40u);
  EXPECT_EQ(ask_105.count, 1u);
}

TEST(St4Ioc, Ac19CompleteFillEmitsNoCancelled) {
  lob::OrderBook book;
  book.add(1, lob::Side::Sell, 100, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult ioc = book.add(2, lob::Side::Buy, 100, 20, lob::TimeInForce::Ioc);
  EXPECT_TRUE(book.check_invariants());

  EXPECT_EQ(ioc.sequence, 2u);
  ASSERT_EQ(ioc.events.size(), 2u);
  ExpectAccepted(ioc.events[0], 2, lob::Side::Buy, 100, 20, lob::TimeInForce::Ioc);
  ExpectTrade(ioc.events[1], 1, 2, lob::Side::Buy, 100, 20, 0, 0);
  ExpectAbsent(book, lob::Side::Sell, 100);
  ExpectAbsent(book, lob::Side::Buy, 100);
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
}

TEST(St4Ioc, Ac20SweepTwoAsksThenCancel) {
  lob::OrderBook book;
  book.add(1, lob::Side::Sell, 100, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(2, lob::Side::Sell, 101, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult ioc = book.add(3, lob::Side::Buy, 101, 50, lob::TimeInForce::Ioc);
  EXPECT_TRUE(book.check_invariants());

  ASSERT_EQ(ioc.events.size(), 4u);
  ExpectAccepted(ioc.events[0], 3, lob::Side::Buy, 101, 50, lob::TimeInForce::Ioc);
  ExpectTrade(ioc.events[1], 1, 3, lob::Side::Buy, 100, 20, 0, 30);
  ExpectTrade(ioc.events[2], 2, 3, lob::Side::Buy, 101, 20, 0, 10);
  ExpectCancelled(ioc.events[3], 3, 10);
  ExpectAbsent(book, lob::Side::Sell, 100);
  ExpectAbsent(book, lob::Side::Sell, 101);
  ExpectAbsent(book, lob::Side::Buy, 101);
  EXPECT_FALSE(book.best_ask().has_value());
  EXPECT_FALSE(book.best_bid().has_value());
}

TEST(St4Ioc, Ac25IocSellCancelsTheRemainder) {
  lob::OrderBook book;
  book.add(1, lob::Side::Buy, 100, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult ioc = book.add(2, lob::Side::Sell, 100, 50, lob::TimeInForce::Ioc);
  EXPECT_TRUE(book.check_invariants());

  ASSERT_EQ(ioc.events.size(), 3u);
  ExpectAccepted(ioc.events[0], 2, lob::Side::Sell, 100, 50, lob::TimeInForce::Ioc);
  ExpectTrade(ioc.events[1], 1, 2, lob::Side::Sell, 100, 20, 0, 30);
  ExpectCancelled(ioc.events[2], 2, 30);
  ExpectAbsent(book, lob::Side::Buy, 100);
  ExpectAbsent(book, lob::Side::Sell, 100);
  EXPECT_FALSE(book.best_bid().has_value());
}

TEST(St4Ioc, Ac18ZeroFillIocIsAcceptedThenCancelled) {
  lob::OrderBook book;
  book.add(6, lob::Side::Sell, 110, 15, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult ioc = book.add(8, lob::Side::Buy, 100, 12, lob::TimeInForce::Ioc);
  EXPECT_TRUE(book.check_invariants());

  ASSERT_EQ(ioc.events.size(), 2u);
  ExpectAccepted(ioc.events[0], 8, lob::Side::Buy, 100, 12, lob::TimeInForce::Ioc);
  ExpectCancelled(ioc.events[1], 8, 12);
  ExpectAbsent(book, lob::Side::Buy, 100);
  EXPECT_FALSE(Contains(book, lob::Side::Sell, 110, 8));

  const lob::OrderBook::LevelView ask_110 = book.level_at(lob::Side::Sell, 110);
  ASSERT_EQ(ask_110.orders.size(), 1u);
  EXPECT_EQ(ask_110.orders[0].id, 6u);
  EXPECT_EQ(ask_110.orders[0].remaining, 15u);
  EXPECT_EQ(ask_110.orders[0].filled, 0u);
  EXPECT_EQ(ask_110.orders[0].cancelled, 0u);
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_EQ(book.best_ask()->price, 110);
}

TEST(St4Ioc, Ac26IocRejectsComeFirst) {
  lob::OrderBook book;
  ExpectOnlyRejected(book.add(1, lob::Side::Buy, 100, 0, lob::TimeInForce::Ioc), 1, 1,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(book.add(2, lob::Side::Buy, 0, 10, lob::TimeInForce::Ioc), 2, 2,
                     lob::RejectReason::InvalidPrice);
  EXPECT_TRUE(book.check_invariants());

  const lob::CommandResult reused = book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Ioc);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(reused.sequence, 3u);
  ASSERT_EQ(reused.events.size(), 2u);
  ExpectAccepted(reused.events[0], 1, lob::Side::Buy, 100, 10, lob::TimeInForce::Ioc);
  ExpectCancelled(reused.events[1], 1, 10);
  EXPECT_FALSE(book.best_bid().has_value());

  const lob::CommandResult reused_price = book.add(2, lob::Side::Buy, 100, 5, lob::TimeInForce::Ioc);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(reused_price.sequence, 4u);
  ASSERT_EQ(reused_price.events.size(), 2u);
  ExpectAccepted(reused_price.events[0], 2, lob::Side::Buy, 100, 5, lob::TimeInForce::Ioc);
  ExpectCancelled(reused_price.events[1], 2, 5);
}

TEST(St4Ioc, Ac26CancelledIocIdStaysDuplicate) {
  lob::OrderBook book;
  book.add(6, lob::Side::Sell, 110, 15, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(8, lob::Side::Buy, 100, 12, lob::TimeInForce::Ioc);
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyRejected(book.add(8, lob::Side::Buy, 100, 12, lob::TimeInForce::Ioc), 3, 8,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(book.check_invariants());

  const lob::OrderBook::LevelView ask_110 = book.level_at(lob::Side::Sell, 110);
  ASSERT_EQ(ask_110.orders.size(), 1u);
  EXPECT_EQ(ask_110.orders[0].id, 6u);
  EXPECT_EQ(ask_110.orders[0].remaining, 15u);
  EXPECT_FALSE(Contains(book, lob::Side::Sell, 110, 8));
  ExpectAbsent(book, lob::Side::Buy, 100);
}
