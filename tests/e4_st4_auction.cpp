#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <variant>

namespace {

lob::PooledOrderBook MakeBook() {
  std::optional<lob::PooledOrderBook> book = lob::PooledOrderBook::create(
      8, 8, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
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

bool HasRejected(const lob::CommandResult& result) {
  for (const lob::Event& event : result.events) {
    if (std::get_if<lob::Rejected>(&event) != nullptr) {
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

void RestWorkedTrace(lob::PooledOrderBook& book) {
  const lob::CommandResult buy = book.add(1, lob::Side::Buy, 102, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult sell_two = book.add(2, lob::Side::Sell, 99, 6, lob::TimeInForce::Gtc);
  const lob::CommandResult sell_three = book.add(3, lob::Side::Sell, 101, 6, lob::TimeInForce::Gtc);
  EXPECT_FALSE(HasTrade(buy));
  EXPECT_FALSE(HasTrade(sell_two));
  EXPECT_FALSE(HasTrade(sell_three));
  ASSERT_TRUE(book.find_order(1).has_value());
  ASSERT_TRUE(book.find_order(2).has_value());
  ASSERT_TRUE(book.find_order(3).has_value());
  const auto bids = book.depth(lob::Side::Buy, 1);
  ASSERT_EQ(bids.size(), 1u);
  EXPECT_EQ(bids.front().price, 102);
  EXPECT_EQ(bids.front().total, 10u);
  const auto asks = book.depth(lob::Side::Sell, 2);
  ASSERT_EQ(asks.size(), 2u);
  EXPECT_EQ(asks[0].price, 99);
  EXPECT_EQ(asks[0].total, 6u);
  EXPECT_EQ(asks[1].price, 101);
  EXPECT_EQ(asks[1].total, 6u);
}

}  // namespace

TEST(E4St4Auction, Ac41ThroughAc44WorkedTrace) {
  lob::PooledOrderBook book = MakeBook();
  const lob::CommandResult started =
      book.start_auction(lob::PooledOrderBook::AuctionKind::Opening, 100);
  EXPECT_EQ(started.sequence, 1u);
  EXPECT_FALSE(HasRejected(started));

  RestWorkedTrace(book);

  const lob::CommandResult crossed = book.uncross();
  EXPECT_EQ(crossed.sequence, 5u);
  EXPECT_EQ(TradeQuantityAt(crossed, 101), 10u);
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_FALSE(book.find_order(2).has_value());
  const auto leftover = book.find_order(3);
  ASSERT_TRUE(leftover.has_value());
  EXPECT_EQ(leftover->remaining, 2u);
  EXPECT_EQ(leftover->price, 101);

  const lob::CommandResult later = book.add(4, lob::Side::Buy, 101, 2, lob::TimeInForce::Gtc);
  EXPECT_TRUE(HasTrade(later));
  EXPECT_EQ(TradeQuantityAt(later, 101), 2u);
  EXPECT_FALSE(book.find_order(3).has_value());
}

TEST(E4St4Auction, Ac45EmptyUncrossPrintsNoTrade) {
  lob::PooledOrderBook book = MakeBook();
  book.start_auction(lob::PooledOrderBook::AuctionKind::Opening, 100);
  book.add(1, lob::Side::Buy, 100, 2, lob::TimeInForce::Gtc);
  book.add(2, lob::Side::Sell, 101, 2, lob::TimeInForce::Gtc);
  const lob::CommandResult crossed = book.uncross();
  EXPECT_FALSE(HasTrade(crossed));
  ASSERT_TRUE(book.find_order(1).has_value());
  ASSERT_TRUE(book.find_order(2).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 2u);
  EXPECT_EQ(book.find_order(2)->remaining, 2u);

  const lob::CommandResult later = book.add(3, lob::Side::Buy, 101, 2, lob::TimeInForce::Gtc);
  EXPECT_TRUE(HasTrade(later));
  EXPECT_FALSE(book.find_order(2).has_value());
}

TEST(E4St4Auction, Ac46SecondStartIsRejected) {
  lob::PooledOrderBook book = MakeBook();
  book.start_auction(lob::PooledOrderBook::AuctionKind::Opening, 100);
  const lob::CommandResult second =
      book.start_auction(lob::PooledOrderBook::AuctionKind::Closing, 100);
  EXPECT_EQ(second.sequence, 2u);
  ExpectRejected(second, lob::RejectReason::AuctionAlreadyOpen);
  book.add(1, lob::Side::Buy, 102, 1, lob::TimeInForce::Gtc);
  EXPECT_FALSE(HasTrade(book.add(2, lob::Side::Sell, 99, 1, lob::TimeInForce::Gtc)));
  ASSERT_TRUE(book.find_order(1).has_value());
  ASSERT_TRUE(book.find_order(2).has_value());
}

TEST(E4St4Auction, Ac47UncrossWithoutAuctionIsRejected) {
  lob::PooledOrderBook book = MakeBook();
  book.add(1, lob::Side::Buy, 100, 1, lob::TimeInForce::Gtc);
  const lob::CommandResult crossed = book.uncross();
  EXPECT_EQ(crossed.sequence, 2u);
  ExpectRejected(crossed, lob::RejectReason::NoAuctionOpen);
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 1u);
}

TEST(E4St4Auction, Ac48NonPositiveReferenceIsInvalidPrice) {
  lob::PooledOrderBook book = MakeBook();
  const lob::CommandResult started =
      book.start_auction(lob::PooledOrderBook::AuctionKind::Opening, 0);
  EXPECT_EQ(started.sequence, 1u);
  ExpectRejected(started, lob::RejectReason::InvalidPrice);
  const lob::CommandResult crossed = book.uncross();
  ExpectRejected(crossed, lob::RejectReason::NoAuctionOpen);
}

TEST(E4St4Auction, Ac49IocIsRejectedDuringAuction) {
  lob::PooledOrderBook book = MakeBook();
  book.start_auction(lob::PooledOrderBook::AuctionKind::Opening, 100);
  book.add(1, lob::Side::Sell, 100, 2, lob::TimeInForce::Gtc);
  ExpectRejected(book.add(2, lob::Side::Buy, 100, 1, lob::TimeInForce::Ioc),
                 lob::RejectReason::InvalidTimeInForce);
  ExpectRejected(book.add(3, lob::Side::Buy, 100, 1, lob::TimeInForce::Fok),
                 lob::RejectReason::InvalidTimeInForce);
  ExpectRejected(book.add(4, lob::Side::Buy, 100, 1, lob::TimeInForce::PostOnly),
                 lob::RejectReason::InvalidTimeInForce);
  ASSERT_TRUE(book.find_order(1).has_value());
  EXPECT_EQ(book.find_order(1)->remaining, 2u);
  EXPECT_FALSE(book.find_order(2).has_value());
}

TEST(E4St4Auction, Ac50IcebergUncrossUsesFullRemainder) {
  lob::PooledOrderBook book = MakeBook();
  book.start_auction(lob::PooledOrderBook::AuctionKind::Opening, 100);
  book.add_iceberg(1, lob::Side::Sell, 100, 4, 10, lob::TimeInForce::Gtc);
  const auto display = book.find_order(1);
  ASSERT_TRUE(display.has_value());
  EXPECT_EQ(display->remaining, 4u);
  book.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult crossed = book.uncross();
  EXPECT_EQ(TradeQuantityAt(crossed, 100), 10u);
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_FALSE(book.find_order(2).has_value());
}

TEST(E4St4Auction, Ac51UncrossDoesNotTriggerStop) {
  lob::PooledOrderBook book = MakeBook();
  book.start_auction(lob::PooledOrderBook::AuctionKind::Opening, 100);
  book.add_stop(4, lob::Side::Buy, 101, 1);
  RestWorkedTrace(book);
  const lob::CommandResult crossed = book.uncross();
  EXPECT_EQ(TradeQuantityAt(crossed, 101), 10u);
  EXPECT_FALSE(book.find_order(4).has_value());
  const lob::CommandResult cancelled = book.cancel(4);
  ASSERT_EQ(cancelled.events.size(), 1u);
  const auto* event = std::get_if<lob::Cancelled>(&cancelled.events.front());
  ASSERT_NE(event, nullptr);
  EXPECT_EQ(event->order_id, 4u);
  EXPECT_EQ(event->cancelled_qty, 1u);
}

TEST(E4St4Auction, Ac52ClosingAuctionUsesSameRule) {
  lob::PooledOrderBook book = MakeBook();
  const lob::CommandResult started =
      book.start_auction(lob::PooledOrderBook::AuctionKind::Closing, 100);
  EXPECT_FALSE(HasRejected(started));
  RestWorkedTrace(book);
  const lob::CommandResult crossed = book.uncross();
  EXPECT_EQ(TradeQuantityAt(crossed, 101), 10u);
}

TEST(E4St4Auction, Ac53CancelDuringAuction) {
  lob::PooledOrderBook book = MakeBook();
  book.start_auction(lob::PooledOrderBook::AuctionKind::Opening, 100);
  book.add(1, lob::Side::Buy, 102, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult cancelled = book.cancel(1);
  ASSERT_EQ(cancelled.events.size(), 1u);
  const auto* event = std::get_if<lob::Cancelled>(&cancelled.events.front());
  ASSERT_NE(event, nullptr);
  EXPECT_EQ(event->cancelled_qty, 10u);
  EXPECT_FALSE(book.find_order(1).has_value());
}

TEST(E4St4Auction, SameParticipantPairIsSkipped) {
  lob::PooledOrderBook book = MakeBook();
  book.start_auction(lob::PooledOrderBook::AuctionKind::Opening, 100);
  book.add(1, lob::Side::Buy, 100, 4, lob::TimeInForce::Gtc, 7);
  book.add(2, lob::Side::Sell, 100, 4, lob::TimeInForce::Gtc, 7);
  book.add(3, lob::Side::Sell, 100, 4, lob::TimeInForce::Gtc, 8);
  const lob::CommandResult crossed = book.uncross();
  EXPECT_EQ(TradeQuantityAt(crossed, 100), 4u);
  bool traded_same = false;
  bool traded_other = false;
  for (const lob::Event& event : crossed.events) {
    const auto* trade = std::get_if<lob::Trade>(&event);
    if (trade == nullptr) {
      continue;
    }
    if (trade->maker_id == 2) {
      traded_same = true;
    }
    if (trade->maker_id == 3 && trade->taker_id == 1 && trade->qty == 4) {
      traded_other = true;
    }
  }
  EXPECT_FALSE(traded_same);
  EXPECT_TRUE(traded_other);
  ASSERT_TRUE(book.find_order(2).has_value());
  EXPECT_EQ(book.find_order(2)->remaining, 4u);
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_FALSE(book.find_order(3).has_value());
}
