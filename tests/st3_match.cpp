#include "lob/order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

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
                    lob::Quantity qty) {
  const auto* accepted = std::get_if<lob::Accepted>(&event);
  ASSERT_NE(accepted, nullptr);
  EXPECT_EQ(accepted->order_id, id);
  EXPECT_EQ(accepted->side, side);
  EXPECT_EQ(accepted->price, price);
  EXPECT_EQ(accepted->qty, qty);
  EXPECT_EQ(accepted->time_in_force, lob::TimeInForce::Gtc);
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

void ExpectResting(const lob::OrderBook::OrderView& order, lob::OrderId id, lob::Quantity original,
                   lob::Quantity remaining, lob::Quantity filled) {
  EXPECT_EQ(order.id, id);
  EXPECT_EQ(order.original, original);
  EXPECT_EQ(order.remaining, remaining);
  EXPECT_EQ(order.filled, filled);
  EXPECT_EQ(order.cancelled, 0u);
  EXPECT_GT(order.remaining, 0u);
  EXPECT_EQ(order.filled + order.remaining + order.cancelled, order.original);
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

void AddThroughAc4(lob::OrderBook& book) {
  book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(3, lob::Side::Buy, 102, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(4, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
}

std::string RunTrace(const std::vector<lob::CommandResult>& results, const lob::OrderBook& book) {
  std::ostringstream out;
  for (const lob::CommandResult& result : results) {
    out << result.sequence << '/' << result.events.size();
    for (const lob::Event& event : result.events) {
      if (const auto* accepted = std::get_if<lob::Accepted>(&event)) {
        out << "|A," << accepted->order_id << ',' << static_cast<int>(accepted->side) << ','
            << accepted->price << ',' << accepted->qty << ','
            << static_cast<int>(accepted->time_in_force);
      } else if (const auto* trade = std::get_if<lob::Trade>(&event)) {
        out << "|T," << trade->maker_id << ',' << trade->taker_id << ','
            << static_cast<int>(trade->taker_side) << ',' << trade->price << ',' << trade->qty << ','
            << trade->maker_remaining << ',' << trade->taker_remaining;
      } else if (const auto* rejected = std::get_if<lob::Rejected>(&event)) {
        out << "|R," << rejected->order_id << ',' << static_cast<int>(rejected->reason);
      }
    }
    out << ';';
  }
  for (const lob::Price price : {lob::Price{102}, lob::Price{100}, lob::Price{105}, lob::Price{99}}) {
    for (const lob::Side side : {lob::Side::Buy, lob::Side::Sell}) {
      const lob::OrderBook::LevelView level = book.level_at(side, price);
      out << "#L," << static_cast<int>(side) << ',' << price << ',' << level.count << ',' << level.total;
      for (const lob::OrderBook::OrderView& order : level.orders) {
        out << ',' << order.id << ':' << order.remaining << ':' << order.filled << ':' << order.cancelled;
      }
    }
  }
  out << "#B" << (book.best_bid() ? std::to_string(book.best_bid()->price) : "-");
  out << "#A" << (book.best_ask() ? std::to_string(book.best_ask()->price) : "-");
  return out.str();
}

std::vector<lob::CommandResult> RunAc1ThroughAc5(lob::OrderBook& book) {
  std::vector<lob::CommandResult> results;
  results.push_back(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc));
  EXPECT_TRUE(book.check_invariants());
  results.push_back(book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc));
  EXPECT_TRUE(book.check_invariants());
  results.push_back(book.add(3, lob::Side::Buy, 102, 20, lob::TimeInForce::Gtc));
  EXPECT_TRUE(book.check_invariants());
  results.push_back(book.add(4, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc));
  EXPECT_TRUE(book.check_invariants());
  results.push_back(book.add(5, lob::Side::Sell, 99, 60, lob::TimeInForce::Gtc));
  EXPECT_TRUE(book.check_invariants());
  return results;
}

}  // namespace

TEST(St3Match, Ac5SweepAndAc11Accounting) {
  lob::OrderBook book;
  const lob::CommandResult first = book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult second = book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult third = book.add(3, lob::Side::Buy, 102, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const lob::CommandResult fourth = book.add(4, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(first.sequence, 1u);
  EXPECT_EQ(second.sequence, 2u);
  EXPECT_EQ(third.sequence, 3u);
  EXPECT_EQ(fourth.sequence, 4u);

  const lob::CommandResult sweep = book.add(5, lob::Side::Sell, 99, 60, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(sweep.sequence, 5u);
  ASSERT_EQ(sweep.events.size(), 3u);
  ExpectAccepted(sweep.events[0], 5, lob::Side::Sell, 99, 60);
  ExpectTrade(sweep.events[1], 3, 5, lob::Side::Sell, 102, 20, 0, 40);
  ExpectTrade(sweep.events[2], 1, 5, lob::Side::Sell, 100, 40, 10, 0);

  ExpectAbsent(book, lob::Side::Buy, 102);
  ExpectAbsent(book, lob::Side::Sell, 99);
  ExpectAbsent(book, lob::Side::Buy, 99);
  EXPECT_FALSE(Contains(book, lob::Side::Buy, 100, 5));
  EXPECT_FALSE(Contains(book, lob::Side::Sell, 105, 5));

  const lob::OrderBook::LevelView bid_100 = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(bid_100.orders.size(), 2u);
  ExpectResting(bid_100.orders[0], 1, 50, 10, 40);
  ExpectResting(bid_100.orders[1], 2, 30, 30, 0);
  EXPECT_EQ(bid_100.total, 40u);
  EXPECT_EQ(bid_100.count, 2u);

  const lob::OrderBook::LevelView ask_105 = book.level_at(lob::Side::Sell, 105);
  ASSERT_EQ(ask_105.orders.size(), 1u);
  ExpectResting(ask_105.orders[0], 4, 40, 40, 0);
  EXPECT_EQ(ask_105.total, 40u);
  EXPECT_EQ(ask_105.count, 1u);

  ASSERT_TRUE(book.best_bid().has_value());
  EXPECT_EQ(book.best_bid()->price, 100);
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_EQ(book.best_ask()->price, 105);
  ASSERT_TRUE(book.best_bid().has_value());
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_LT(book.best_bid()->price, book.best_ask()->price);
}

TEST(St3Match, Ac6ZeroQuantityLeavesTheSweptBookUnchanged) {
  lob::OrderBook book;
  AddThroughAc4(book);
  book.add(5, lob::Side::Sell, 99, 60, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const std::string before = RunTrace({}, book);

  ExpectOnlyRejected(book.add(8, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 6, 8,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());

  EXPECT_EQ(RunTrace({}, book), before);
  ExpectAbsent(book, lob::Side::Buy, 102);
  const lob::OrderBook::LevelView bid_100 = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(bid_100.orders.size(), 2u);
  ExpectResting(bid_100.orders[0], 1, 50, 10, 40);
  ExpectResting(bid_100.orders[1], 2, 30, 30, 0);
}

TEST(St3Match, Ac9FilledIdStaysDuplicate) {
  lob::OrderBook book;
  AddThroughAc4(book);
  book.add(5, lob::Side::Sell, 99, 60, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  const std::string before = RunTrace({}, book);

  ExpectOnlyRejected(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 6, 1,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(RunTrace({}, book), before);

  ExpectOnlyRejected(book.add(5, lob::Side::Sell, 110, 10, lob::TimeInForce::Gtc), 7, 5,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(RunTrace({}, book), before);
  ExpectAbsent(book, lob::Side::Sell, 99);
  ExpectAbsent(book, lob::Side::Sell, 110);
  EXPECT_FALSE(Contains(book, lob::Side::Buy, 100, 5));
}

TEST(St3Match, Ac10AndAc12RepeatTheSameSweep) {
  lob::OrderBook first_book;
  lob::OrderBook second_book;
  const std::vector<lob::CommandResult> first = RunAc1ThroughAc5(first_book);
  const std::vector<lob::CommandResult> second = RunAc1ThroughAc5(second_book);
  ASSERT_EQ(first.size(), 5u);
  EXPECT_EQ(first[0].sequence, 1u);
  EXPECT_EQ(first[4].sequence, 5u);
  EXPECT_EQ(RunTrace(first, first_book), RunTrace(second, second_book));

  lob::OrderBook with_reject;
  RunAc1ThroughAc5(with_reject);
  const lob::CommandResult rejected =
      with_reject.add(8, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  EXPECT_TRUE(with_reject.check_invariants());
  EXPECT_EQ(rejected.sequence, 6u);
  ExpectOnlyRejected(rejected, 6, 8, lob::RejectReason::InvalidQuantity);
}

TEST(St3Match, BuySweepsTwoAsksAtMakerPrices) {
  lob::OrderBook book;
  book.add(1, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  book.add(2, lob::Side::Sell, 101, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());

  const lob::CommandResult buy = book.add(3, lob::Side::Buy, 101, 20, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(buy.sequence, 3u);
  ASSERT_EQ(buy.events.size(), 3u);
  ExpectAccepted(buy.events[0], 3, lob::Side::Buy, 101, 20);
  ExpectTrade(buy.events[1], 1, 3, lob::Side::Buy, 100, 10, 0, 10);
  ExpectTrade(buy.events[2], 2, 3, lob::Side::Buy, 101, 10, 0, 0);

  ExpectAbsent(book, lob::Side::Sell, 100);
  ExpectAbsent(book, lob::Side::Sell, 101);
  ExpectAbsent(book, lob::Side::Buy, 101);
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
}

TEST(St3Match, SellAtTheBestBidTradesAtThatPrice) {
  lob::OrderBook book;
  book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());

  const lob::CommandResult sell = book.add(2, lob::Side::Sell, 100, 4, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(sell.sequence, 2u);
  ASSERT_EQ(sell.events.size(), 2u);
  ExpectAccepted(sell.events[0], 2, lob::Side::Sell, 100, 4);
  ExpectTrade(sell.events[1], 1, 2, lob::Side::Sell, 100, 4, 6, 0);

  const lob::OrderBook::LevelView bid = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(bid.orders.size(), 1u);
  ExpectResting(bid.orders[0], 1, 10, 6, 4);
  EXPECT_EQ(bid.total, 6u);
  EXPECT_EQ(bid.count, 1u);
  ExpectAbsent(book, lob::Side::Sell, 100);
  ASSERT_TRUE(book.best_bid().has_value());
  EXPECT_EQ(book.best_bid()->price, 100);
  EXPECT_FALSE(book.best_ask().has_value());

  const std::string before = RunTrace({}, book);
  ExpectOnlyRejected(book.add(2, lob::Side::Sell, 110, 4, lob::TimeInForce::Gtc), 3, 2,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(RunTrace({}, book), before);
}

TEST(St3Match, TakerRemainderRestsAtItsOwnPrice) {
  lob::OrderBook book;
  book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());

  const lob::CommandResult sell = book.add(2, lob::Side::Sell, 99, 25, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(sell.sequence, 2u);
  ASSERT_EQ(sell.events.size(), 2u);
  ExpectAccepted(sell.events[0], 2, lob::Side::Sell, 99, 25);
  ExpectTrade(sell.events[1], 1, 2, lob::Side::Sell, 100, 10, 0, 15);

  ExpectAbsent(book, lob::Side::Buy, 100);
  const lob::OrderBook::LevelView ask = book.level_at(lob::Side::Sell, 99);
  ASSERT_EQ(ask.orders.size(), 1u);
  ExpectResting(ask.orders[0], 2, 25, 15, 10);
  EXPECT_EQ(ask.total, 15u);
  EXPECT_EQ(ask.count, 1u);
  EXPECT_FALSE(book.best_bid().has_value());
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_EQ(book.best_ask()->price, 99);
}
