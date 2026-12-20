#include "lob/order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <sstream>
#include <string>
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

lob::CommandResult AddStep(lob::OrderBook& book, int step) {
  switch (step) {
    case 1:
      return book.add(1, lob::Side::Sell, 100, 20, lob::TimeInForce::Gtc);
    case 2:
      return book.add(2, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc);
    case 3:
      return book.add(3, lob::Side::Buy, 100, 50, lob::TimeInForce::Ioc);
    case 4:
      return book.add(4, lob::Side::Buy, 105, 50, lob::TimeInForce::Fok);
    case 5:
      return book.add(5, lob::Side::Buy, 105, 40, lob::TimeInForce::Fok);
    case 6:
      return book.add(6, lob::Side::Sell, 110, 15, lob::TimeInForce::PostOnly);
    case 7:
      return book.add(7, lob::Side::Buy, 110, 10, lob::TimeInForce::PostOnly);
    case 8:
      return book.add(8, lob::Side::Buy, 100, 12, lob::TimeInForce::Ioc);
    default:
      ADD_FAILURE() << "step " << step;
      return {};
  }
}

void ExpectStep(int step, const lob::CommandResult& result) {
  EXPECT_EQ(result.sequence, static_cast<std::uint64_t>(step));
  switch (step) {
    case 1:
      ASSERT_EQ(result.events.size(), 1u);
      ExpectAccepted(result.events[0], 1, lob::Side::Sell, 100, 20, lob::TimeInForce::Gtc);
      break;
    case 2:
      ASSERT_EQ(result.events.size(), 1u);
      ExpectAccepted(result.events[0], 2, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc);
      break;
    case 3:
      ASSERT_EQ(result.events.size(), 3u);
      ExpectAccepted(result.events[0], 3, lob::Side::Buy, 100, 50, lob::TimeInForce::Ioc);
      ExpectTrade(result.events[1], 1, 3, lob::Side::Buy, 100, 20, 0, 30);
      ExpectCancelled(result.events[2], 3, 30);
      break;
    case 4:
      ExpectOnlyRejected(result, 4, 4, lob::RejectReason::FokInsufficientLiquidity);
      break;
    case 5:
      ASSERT_EQ(result.events.size(), 2u);
      ExpectAccepted(result.events[0], 5, lob::Side::Buy, 105, 40, lob::TimeInForce::Fok);
      ExpectTrade(result.events[1], 2, 5, lob::Side::Buy, 105, 40, 0, 0);
      break;
    case 6:
      ASSERT_EQ(result.events.size(), 1u);
      ExpectAccepted(result.events[0], 6, lob::Side::Sell, 110, 15, lob::TimeInForce::PostOnly);
      break;
    case 7:
      ExpectOnlyRejected(result, 7, 7, lob::RejectReason::PostOnlyWouldCross);
      break;
    case 8:
      ASSERT_EQ(result.events.size(), 2u);
      ExpectAccepted(result.events[0], 8, lob::Side::Buy, 100, 12, lob::TimeInForce::Ioc);
      ExpectCancelled(result.events[1], 8, 12);
      break;
    default:
      ADD_FAILURE() << "step " << step;
      break;
  }
}

void AppendResult(std::ostream& out, const lob::CommandResult& result) {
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
    } else if (const auto* cancelled = std::get_if<lob::Cancelled>(&event)) {
      out << "|C," << cancelled->order_id << ',' << cancelled->cancelled_qty;
    }
  }
  out << ';';
}

void AppendBook(std::ostream& out, const lob::OrderBook& book) {
  out << "#B" << (book.best_bid() ? std::to_string(book.best_bid()->price) : "-");
  out << "#A" << (book.best_ask() ? std::to_string(book.best_ask()->price) : "-");
  for (const lob::Price price : {lob::Price{100}, lob::Price{105}, lob::Price{110}}) {
    for (const lob::Side side : {lob::Side::Buy, lob::Side::Sell}) {
      const lob::OrderBook::LevelView level = book.level_at(side, price);
      out << "#L," << static_cast<int>(side) << ',' << price << ',' << level.count << ',' << level.total;
      for (const lob::OrderBook::OrderView& order : level.orders) {
        out << ',' << order.id << ':' << order.remaining << ':' << order.filled << ':' << order.cancelled;
      }
    }
  }
}

void ExpectFinalBook(const lob::OrderBook& book) {
  EXPECT_FALSE(book.best_bid().has_value());
  ASSERT_TRUE(book.best_ask().has_value());
  EXPECT_EQ(book.best_ask()->price, 110);
  const lob::OrderBook::LevelView ask_110 = book.level_at(lob::Side::Sell, 110);
  ASSERT_EQ(ask_110.orders.size(), 1u);
  EXPECT_EQ(ask_110.count, 1u);
  EXPECT_EQ(ask_110.total, 15u);
  EXPECT_EQ(ask_110.orders[0].id, 6u);
  EXPECT_EQ(ask_110.orders[0].remaining, 15u);
  EXPECT_EQ(ask_110.orders[0].filled, 0u);
  EXPECT_EQ(ask_110.orders[0].cancelled, 0u);
  EXPECT_TRUE(book.level_at(lob::Side::Buy, 100).orders.empty());
  EXPECT_TRUE(book.level_at(lob::Side::Sell, 100).orders.empty());
  EXPECT_TRUE(book.level_at(lob::Side::Sell, 105).orders.empty());
}

std::string RunSteps(lob::OrderBook& book, int count) {
  std::ostringstream out;
  for (int step = 1; step <= count; ++step) {
    const lob::CommandResult result = AddStep(book, step);
    EXPECT_TRUE(book.check_invariants());
    ExpectStep(step, result);
    AppendResult(out, result);
  }
  if (count == 8) {
    ExpectFinalBook(book);
  }
  AppendBook(out, book);
  return out.str();
}

}  // namespace

TEST(St7Trace, Ac28AndAc29RepeatTheEightAdds) {
  lob::OrderBook first;
  const std::string first_trace = RunSteps(first, 8);
  lob::OrderBook second;
  const std::string second_trace = RunSteps(second, 8);
  EXPECT_EQ(first_trace, second_trace);

  ExpectOnlyRejected(first.add(8, lob::Side::Buy, 100, 12, lob::TimeInForce::Ioc), 9, 8,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(first.check_invariants());
  ExpectFinalBook(first);

  const lob::CommandResult reused_fok = first.add(4, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(first.check_invariants());
  EXPECT_EQ(reused_fok.sequence, 10u);
  ASSERT_EQ(reused_fok.events.size(), 1u);
  ExpectAccepted(reused_fok.events[0], 4, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);

  const lob::CommandResult reused_post = first.add(7, lob::Side::Buy, 100, 5, lob::TimeInForce::Gtc);
  EXPECT_TRUE(first.check_invariants());
  EXPECT_EQ(reused_post.sequence, 11u);
  ASSERT_EQ(reused_post.events.size(), 1u);
  ExpectAccepted(reused_post.events[0], 7, lob::Side::Buy, 100, 5, lob::TimeInForce::Gtc);

  const lob::OrderBook::LevelView bid_100 = first.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(bid_100.orders.size(), 2u);
  EXPECT_EQ(bid_100.orders[0].id, 4u);
  EXPECT_EQ(bid_100.orders[1].id, 7u);
  EXPECT_EQ(first.level_at(lob::Side::Sell, 110).orders[0].remaining, 15u);
}

TEST(St7Trace, Ac27FilledFokIdStaysDuplicate) {
  lob::OrderBook book;
  RunSteps(book, 5);
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
  ExpectOnlyRejected(book.add(5, lob::Side::Buy, 105, 40, lob::TimeInForce::Fok), 6, 5,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
}
