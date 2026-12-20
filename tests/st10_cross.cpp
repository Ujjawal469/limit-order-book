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

void ExpectOnlyAccepted(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                        lob::Side side, lob::Price price, lob::Quantity qty) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 1u);
  const auto* accepted = std::get_if<lob::Accepted>(&result.events.front());
  ASSERT_NE(accepted, nullptr);
  EXPECT_EQ(accepted->order_id, id);
  EXPECT_EQ(accepted->side, side);
  EXPECT_EQ(accepted->price, price);
  EXPECT_EQ(accepted->qty, qty);
}

void ExpectOnlyCancelled(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                         lob::Quantity qty) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 1u);
  const auto* cancelled = std::get_if<lob::Cancelled>(&result.events.front());
  ASSERT_NE(cancelled, nullptr);
  EXPECT_EQ(cancelled->order_id, id);
  EXPECT_EQ(cancelled->cancelled_qty, qty);
}

void ExpectOnlyModified(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                        lob::Price old_price, lob::Price new_price, lob::Quantity old_qty,
                        lob::Quantity new_qty, bool priority_preserved) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 1u);
  const auto* modified = std::get_if<lob::Modified>(&result.events.front());
  ASSERT_NE(modified, nullptr);
  EXPECT_EQ(modified->order_id, id);
  EXPECT_EQ(modified->old_price, old_price);
  EXPECT_EQ(modified->new_price, new_price);
  EXPECT_EQ(modified->old_qty, old_qty);
  EXPECT_EQ(modified->new_qty, new_qty);
  EXPECT_EQ(modified->priority_preserved, priority_preserved);
}

void ExpectModifiedThenTrade(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                             lob::Side taker_side, lob::Price old_price, lob::Price new_price,
                             lob::Quantity old_qty, lob::Quantity new_qty, lob::OrderId maker,
                             lob::Quantity trade_qty, lob::Quantity maker_remaining,
                             lob::Quantity taker_remaining) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 2u);
  const auto* modified = std::get_if<lob::Modified>(&result.events[0]);
  ASSERT_NE(modified, nullptr);
  EXPECT_EQ(modified->order_id, id);
  EXPECT_EQ(modified->old_price, old_price);
  EXPECT_EQ(modified->new_price, new_price);
  EXPECT_EQ(modified->old_qty, old_qty);
  EXPECT_EQ(modified->new_qty, new_qty);
  EXPECT_FALSE(modified->priority_preserved);
  const auto* trade = std::get_if<lob::Trade>(&result.events[1]);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, maker);
  EXPECT_EQ(trade->taker_id, id);
  EXPECT_EQ(trade->taker_side, taker_side);
  EXPECT_EQ(trade->price, new_price);
  EXPECT_EQ(trade->qty, trade_qty);
  EXPECT_EQ(trade->maker_remaining, maker_remaining);
  EXPECT_EQ(trade->taker_remaining, taker_remaining);
}

void ExpectLevel(const lob::OrderBook::LevelView& level, std::initializer_list<lob::OrderId> ids,
                 lob::Quantity total) {
  ASSERT_EQ(level.orders.size(), ids.size());
  EXPECT_EQ(level.count, ids.size());
  EXPECT_EQ(level.total, total);
  std::size_t index = 0;
  for (lob::OrderId id : ids) {
    EXPECT_EQ(level.orders[index].id, id);
    ++index;
  }
}

void ExpectBestPrice(const std::optional<lob::OrderBook::Quote>& quote, lob::Price price) {
  ASSERT_TRUE(quote.has_value());
  EXPECT_EQ(quote->price, price);
}

void ExpectAsk6(const lob::OrderBook& book, lob::Quantity remaining, lob::Quantity filled) {
  const lob::OrderBook::LevelView ask = book.level_at(lob::Side::Sell, 105);
  ExpectLevel(ask, {6}, remaining);
  EXPECT_EQ(ask.orders.front().remaining, remaining);
  EXPECT_EQ(ask.orders.front().filled, filled);
  EXPECT_EQ(ask.orders.front().cancelled, 0u);
  EXPECT_EQ(ask.orders.front().original, 40u);
}

void AppendResult(std::ostream& out, const lob::CommandResult& result) {
  out << result.sequence << '/' << result.events.size();
  for (const lob::Event& event : result.events) {
    if (const auto* accepted = std::get_if<lob::Accepted>(&event)) {
      out << "|A," << accepted->order_id << ',' << static_cast<int>(accepted->side) << ','
          << accepted->price << ',' << accepted->qty;
    } else if (const auto* rejected = std::get_if<lob::Rejected>(&event)) {
      out << "|R," << rejected->order_id << ',' << static_cast<int>(rejected->reason);
    } else if (const auto* trade = std::get_if<lob::Trade>(&event)) {
      out << "|T," << trade->maker_id << ',' << trade->taker_id << ',' << trade->price << ','
          << trade->qty << ',' << trade->maker_remaining << ',' << trade->taker_remaining;
    } else if (const auto* cancelled = std::get_if<lob::Cancelled>(&event)) {
      out << "|C," << cancelled->order_id << ',' << cancelled->cancelled_qty;
    } else if (const auto* modified = std::get_if<lob::Modified>(&event)) {
      out << "|M," << modified->order_id << ',' << modified->old_price << ',' << modified->new_price
          << ',' << modified->old_qty << ',' << modified->new_qty << ','
          << (modified->priority_preserved ? 1 : 0);
    }
  }
  out << ';';
}

void AppendBook(std::ostream& out, const lob::OrderBook& book) {
  out << "#B" << (book.best_bid() ? std::to_string(book.best_bid()->price) : "-");
  out << "#A" << (book.best_ask() ? std::to_string(book.best_ask()->price) : "-");
  for (const lob::Price price : {lob::Price{99}, lob::Price{100}, lob::Price{105}, lob::Price{110}}) {
    for (const lob::Side side : {lob::Side::Buy, lob::Side::Sell}) {
      const lob::OrderBook::LevelView level = book.level_at(side, price);
      out << "#L," << static_cast<int>(side) << ',' << price << ',' << level.count << ',' << level.total;
      for (const lob::OrderBook::OrderView& order : level.orders) {
        out << ',' << order.id << ':' << order.remaining << ':' << order.filled << ':'
            << order.cancelled << ':' << order.original;
      }
    }
  }
}

std::string RunAc30ThroughAc42(lob::OrderBook& book) {
  std::ostringstream out;
  auto record = [&](const lob::CommandResult& result) {
    AppendResult(out, result);
    return result;
  };

  ExpectOnlyAccepted(record(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc)), 1, 1,
                     lob::Side::Buy, 100, 50);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(record(book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc)), 2, 2,
                     lob::Side::Buy, 100, 30);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(record(book.add(3, lob::Side::Buy, 100, 20, lob::TimeInForce::Gtc)), 3, 3,
                     lob::Side::Buy, 100, 20);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyCancelled(record(book.cancel(3)), 4, 3, 20);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(record(book.add(4, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc)), 5, 4,
                     lob::Side::Buy, 100, 10);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyCancelled(record(book.cancel(2)), 6, 2, 30);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyCancelled(record(book.cancel(1)), 7, 1, 50);
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyModified(record(book.modify(4, 100, 10)), 8, 4, 100, 100, 10, 10, true);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyModified(record(book.modify(4, 100, 6)), 9, 4, 100, 100, 10, 6, true);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(record(book.add(5, lob::Side::Buy, 100, 15, lob::TimeInForce::Gtc)), 10, 5,
                     lob::Side::Buy, 100, 15);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyModified(record(book.modify(4, 100, 9)), 11, 4, 100, 100, 6, 9, false);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyModified(record(book.modify(5, 99, 15)), 12, 5, 100, 99, 15, 15, false);
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyAccepted(record(book.add(6, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc)), 13, 6,
                     lob::Side::Sell, 105, 40);
  EXPECT_TRUE(book.check_invariants());
  ExpectBestPrice(book.best_bid(), 100);
  ExpectBestPrice(book.best_ask(), 105);

  ExpectModifiedThenTrade(record(book.modify(5, 105, 15)), 14, 5, lob::Side::Buy, 99, 105, 15, 15, 6, 15,
                         25, 0);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_TRUE(book.level_at(lob::Side::Buy, 99).orders.empty());
  ExpectLevel(book.level_at(lob::Side::Buy, 100), {4}, 9);
  EXPECT_EQ(book.level_at(lob::Side::Buy, 100).orders.front().remaining, 9u);
  ExpectAsk6(book, 25, 15);
  ExpectBestPrice(book.best_bid(), 100);
  ExpectBestPrice(book.best_ask(), 105);

  ExpectModifiedThenTrade(record(book.modify(4, 105, 4)), 15, 4, lob::Side::Buy, 100, 105, 9, 4, 6, 4, 21,
                         0);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_TRUE(book.level_at(lob::Side::Buy, 100).orders.empty());
  ExpectAsk6(book, 21, 19);

  ExpectOnlyRejected(record(book.modify(4, 100, 0)), 16, 4, lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
  ExpectAsk6(book, 21, 19);
  ExpectOnlyRejected(record(book.modify(4, 0, 5)), 17, 4, lob::RejectReason::InvalidPrice);
  EXPECT_TRUE(book.check_invariants());
  ExpectAsk6(book, 21, 19);
  ExpectOnlyRejected(record(book.modify(4, 100, 5)), 18, 4, lob::RejectReason::UnknownOrderId);
  EXPECT_TRUE(book.check_invariants());
  ExpectAsk6(book, 21, 19);
  ExpectOnlyRejected(record(book.cancel(4)), 19, 4, lob::RejectReason::UnknownOrderId);
  EXPECT_TRUE(book.check_invariants());
  ExpectAsk6(book, 21, 19);
  ExpectOnlyRejected(record(book.cancel(99)), 20, 99, lob::RejectReason::UnknownOrderId);
  EXPECT_TRUE(book.check_invariants());
  ExpectAsk6(book, 21, 19);

  ExpectOnlyAccepted(record(book.add(10, lob::Side::Sell, 110, 10, lob::TimeInForce::PostOnly)), 21, 10,
                     lob::Side::Sell, 110, 10);
  EXPECT_TRUE(book.check_invariants());
  ExpectAsk6(book, 21, 19);
  ExpectLevel(book.level_at(lob::Side::Sell, 110), {10}, 10);

  ExpectOnlyAccepted(record(book.add(11, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc)), 22, 11,
                     lob::Side::Buy, 100, 10);
  EXPECT_TRUE(book.check_invariants());
  ExpectLevel(book.level_at(lob::Side::Buy, 100), {11}, 10);
  ExpectBestPrice(book.best_ask(), 105);

  ExpectModifiedThenTrade(record(book.modify(10, 100, 10)), 23, 10, lob::Side::Sell, 110, 100, 10, 10, 11,
                         10, 0, 0);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_TRUE(book.level_at(lob::Side::Buy, 100).orders.empty());
  EXPECT_TRUE(book.level_at(lob::Side::Sell, 110).orders.empty());
  ExpectAsk6(book, 21, 19);
  ExpectBestPrice(book.best_ask(), 105);

  AppendBook(out, book);
  return out.str();
}

}  // namespace

TEST(St10Cross, Ac44RepeatsTheChainAndFilledIdStaysDuplicate) {
  lob::OrderBook first;
  const std::string first_trace = RunAc30ThroughAc42(first);
  lob::OrderBook second;
  const std::string second_trace = RunAc30ThroughAc42(second);
  EXPECT_EQ(first_trace, second_trace);

  ExpectOnlyRejected(first.add(5, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 24, 5,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(first.check_invariants());
  ExpectAsk6(first, 21, 19);
  EXPECT_FALSE(first.best_bid().has_value());
}

TEST(St10Cross, Ac43RemainderRestsAtTheNewPrice) {
  lob::OrderBook book;
  ExpectOnlyAccepted(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 1, lob::Side::Buy,
                     100, 10);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(book.add(2, lob::Side::Sell, 105, 10, lob::TimeInForce::Gtc), 2, 2, lob::Side::Sell,
                     105, 10);
  EXPECT_TRUE(book.check_invariants());
  ExpectModifiedThenTrade(book.modify(1, 105, 25), 3, 1, lob::Side::Buy, 100, 105, 10, 25, 2, 10, 0, 15);
  EXPECT_TRUE(book.check_invariants());

  EXPECT_TRUE(book.level_at(lob::Side::Buy, 100).orders.empty());
  EXPECT_TRUE(book.level_at(lob::Side::Sell, 105).orders.empty());
  EXPECT_FALSE(book.best_ask().has_value());
  ASSERT_TRUE(book.best_bid().has_value());
  EXPECT_EQ(book.best_bid()->price, 105);
  const lob::OrderBook::LevelView bid = book.level_at(lob::Side::Buy, 105);
  ExpectLevel(bid, {1}, 15);
  EXPECT_EQ(bid.orders.front().remaining, 15u);
  EXPECT_EQ(bid.orders.front().filled, 10u);
  EXPECT_EQ(bid.orders.front().cancelled, 0u);
  EXPECT_EQ(bid.orders.front().original, 25u);
}
