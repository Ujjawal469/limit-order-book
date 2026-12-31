#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <variant>

namespace {

lob::PooledOrderBook MakeBook() {
  std::optional<lob::PooledOrderBook> book =
      lob::PooledOrderBook::create(4, 8, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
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

const lob::Cancelled* FindCancel(const lob::CommandResult& result, lob::OrderId id) {
  for (const lob::Event& event : result.events) {
    const auto* cancelled = std::get_if<lob::Cancelled>(&event);
    if (cancelled != nullptr && cancelled->order_id == id) {
      return cancelled;
    }
  }
  return nullptr;
}

}  // namespace

TEST(E4St3Stp, Ac29ThroughAc30AndAc37WorkedTrace) {
  lob::PooledOrderBook book = MakeBook();
  const lob::CommandResult first =
      book.add(1, lob::Side::Sell, 100, 5, lob::TimeInForce::Gtc, 7);
  EXPECT_EQ(first.sequence, 1u);
  EXPECT_NE(std::get_if<lob::Accepted>(&first.events.front()), nullptr);
  auto depth = book.depth(lob::Side::Sell, 1);
  ASSERT_EQ(depth.size(), 1u);
  EXPECT_EQ(depth.front().total, 5u);

  book.add(2, lob::Side::Sell, 100, 3, lob::TimeInForce::Gtc, 8);
  const lob::CommandResult buy = book.add(3, lob::Side::Buy, 100, 4, lob::TimeInForce::Gtc, 7);
  EXPECT_EQ(buy.sequence, 3u);
  const lob::Cancelled* cancelled = FindCancel(buy, 1);
  ASSERT_NE(cancelled, nullptr);
  EXPECT_EQ(cancelled->cancelled_qty, 5u);
  bool traded_with_two = false;
  for (const lob::Event& event : buy.events) {
    const auto* trade = std::get_if<lob::Trade>(&event);
    if (trade != nullptr && trade->maker_id == 2 && trade->qty == 3) {
      traded_with_two = true;
    }
  }
  EXPECT_TRUE(traded_with_two);
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_FALSE(book.find_order(2).has_value());
  const auto rested = book.find_order(3);
  ASSERT_TRUE(rested.has_value());
  EXPECT_EQ(rested->remaining, 1u);
  EXPECT_EQ(rested->price, 100);

  const lob::CommandResult next = book.add(4, lob::Side::Buy, 99, 1, lob::TimeInForce::Gtc, 9);
  EXPECT_EQ(next.sequence, 4u);
}

TEST(E4St3Stp, Ac31MissingParticipantStillMatches) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Sell, 100, 2, lob::TimeInForce::Gtc, 7);
  const lob::CommandResult buy = book.add(2, lob::Side::Buy, 100, 2, lob::TimeInForce::Gtc);
  EXPECT_TRUE(HasTrade(buy));
  EXPECT_FALSE(book.find_order(1).has_value());
}

TEST(E4St3Stp, Ac32DifferentParticipantsMatch) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Sell, 100, 2, lob::TimeInForce::Gtc, 7);
  const lob::CommandResult buy = book.add(2, lob::Side::Buy, 100, 2, lob::TimeInForce::Gtc, 8);
  EXPECT_TRUE(HasTrade(buy));
  EXPECT_FALSE(book.find_order(1).has_value());
}

TEST(E4St3Stp, Ac33IcebergSelfTradeCancelsDisplayPlusHidden) {
  lob::PooledOrderBook book = MakeBook();
  book.add_iceberg(1, lob::Side::Sell, 100, 4, 10, lob::TimeInForce::Gtc, 7);
  const lob::CommandResult buy = book.add(2, lob::Side::Buy, 100, 4, lob::TimeInForce::Gtc, 7);
  EXPECT_FALSE(HasTrade(buy));
  const lob::Cancelled* cancelled = FindCancel(buy, 1);
  ASSERT_NE(cancelled, nullptr);
  EXPECT_EQ(cancelled->cancelled_qty, 10u);
  EXPECT_FALSE(book.find_order(1).has_value());
}

TEST(E4St3Stp, Ac34TriggeredStopCancelsSameParticipant) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Buy, 101, 2, lob::TimeInForce::Gtc, 7);
  book.add_stop(2, lob::Side::Sell, 101, 1, 7);
  const lob::CommandResult trigger = book.add(3, lob::Side::Sell, 101, 1, lob::TimeInForce::Gtc, 8);
  EXPECT_TRUE(HasTrade(trigger));
  const lob::Cancelled* cancelled = FindCancel(trigger, 1);
  ASSERT_NE(cancelled, nullptr);
  EXPECT_EQ(cancelled->cancelled_qty, 1u);
  EXPECT_FALSE(book.find_order(1).has_value());
  bool stop_traded_with_same = false;
  for (const lob::Event& event : trigger.events) {
    const auto* trade = std::get_if<lob::Trade>(&event);
    if (trade != nullptr && trade->taker_id == 2 && trade->maker_id == 1) {
      stop_traded_with_same = true;
    }
  }
  EXPECT_FALSE(stop_traded_with_same);
}

TEST(E4St3Stp, Ac35FokIgnoresSameParticipantQuantity) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Sell, 100, 5, lob::TimeInForce::Gtc, 7);
  ExpectRejected(book.add(2, lob::Side::Buy, 100, 1, lob::TimeInForce::Fok, 7),
                 lob::RejectReason::FokInsufficientLiquidity);
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 5u);
}

TEST(E4St3Stp, Ac36PostOnlyRejectsSameParticipantCross) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Sell, 100, 2, lob::TimeInForce::Gtc, 7);
  ExpectRejected(book.add(2, lob::Side::Buy, 100, 1, lob::TimeInForce::PostOnly, 7),
                 lob::RejectReason::PostOnlyWouldCross);
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 2u);
}

TEST(E4St3Stp, Ac38ModifyCancelsSameParticipantOpposite) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Buy, 100, 1, lob::TimeInForce::Gtc, 7);
  book.add(2, lob::Side::Sell, 101, 1, lob::TimeInForce::Gtc, 7);
  const lob::CommandResult modified = book.modify(2, 100, 1);
  const lob::Cancelled* cancelled = FindCancel(modified, 1);
  ASSERT_NE(cancelled, nullptr);
  EXPECT_FALSE(book.find_order(1).has_value());
  const auto rested = book.find_order(2);
  ASSERT_TRUE(rested.has_value());
  EXPECT_EQ(rested->price, 100);
  EXPECT_EQ(rested->remaining, 1u);
}
