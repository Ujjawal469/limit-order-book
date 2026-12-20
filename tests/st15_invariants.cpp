#include "lob/order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <utility>
#include <vector>

namespace {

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
  EXPECT_EQ(accepted->time_in_force, lob::TimeInForce::Gtc);
}

void ExpectOnlyRejected(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                        lob::RejectReason reason) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 1u);
  const auto* rejected = std::get_if<lob::Rejected>(&result.events.front());
  ASSERT_NE(rejected, nullptr);
  EXPECT_EQ(rejected->order_id, id);
  EXPECT_EQ(rejected->reason, reason);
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

void ExpectLevel(const lob::OrderBook::LevelView& level,
                 const std::vector<std::pair<lob::OrderId, lob::Quantity>>& expected) {
  ASSERT_EQ(level.orders.size(), expected.size());
  for (std::size_t i = 0; i < expected.size(); ++i) {
    EXPECT_EQ(level.orders[i].id, expected[i].first);
    EXPECT_EQ(level.orders[i].remaining, expected[i].second);
  }
}

void ExpectDetail(const std::optional<lob::OrderBook::OrderDetail>& found, lob::Side side,
                  lob::Price price, lob::Quantity initial, lob::Quantity remaining,
                  lob::Quantity filled) {
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->side, side);
  EXPECT_EQ(found->price, price);
  EXPECT_EQ(found->initial, initial);
  EXPECT_EQ(found->remaining, remaining);
  EXPECT_EQ(found->filled, filled);
}

void ExpectRestingAccounting(const lob::OrderBook::OrderView& order, lob::OrderId id, lob::Quantity initial,
                             lob::Quantity remaining, lob::Quantity filled, lob::Quantity cancelled) {
  EXPECT_EQ(order.id, id);
  EXPECT_EQ(order.original, initial);
  EXPECT_EQ(order.remaining, remaining);
  EXPECT_EQ(order.filled, filled);
  EXPECT_EQ(order.cancelled, cancelled);
}


struct InvariantTrace {
  std::vector<lob::CommandResult> commands;
  std::vector<std::optional<lob::OrderBook::OrderDetail>> finds;
  std::vector<bool> checks;
};

void ExpectSameEvent(const lob::Event& left, const lob::Event& right) {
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

void ExpectSameResult(const lob::CommandResult& left, const lob::CommandResult& right) {
  EXPECT_EQ(left.sequence, right.sequence);
  ASSERT_EQ(left.events.size(), right.events.size());
  for (std::size_t i = 0; i < left.events.size(); ++i) {
    ExpectSameEvent(left.events[i], right.events[i]);
  }
}

void ExpectSameDetail(const std::optional<lob::OrderBook::OrderDetail>& left,
                      const std::optional<lob::OrderBook::OrderDetail>& right) {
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

void RecordCheck(InvariantTrace& trace, const lob::OrderBook& book) {
  const bool ok = book.check_invariants();
  EXPECT_TRUE(ok);
  trace.checks.push_back(ok);
}

InvariantTrace RunAc57ThroughAc62(lob::OrderBook& book) {
  InvariantTrace trace;
  RecordCheck(trace, book);
  RecordCheck(trace, book);

  trace.commands.push_back(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc));
  trace.finds.push_back(book.find_order(1));
  RecordCheck(trace, book);

  trace.commands.push_back(book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc));
  trace.finds.push_back(book.find_order(2));
  RecordCheck(trace, book);

  trace.commands.push_back(book.cancel(1));
  trace.finds.push_back(book.find_order(1));
  trace.finds.push_back(book.find_order(2));
  RecordCheck(trace, book);

  trace.commands.push_back(book.add(3, lob::Side::Sell, 100, 30, lob::TimeInForce::Gtc));
  trace.finds.push_back(book.find_order(2));
  trace.finds.push_back(book.find_order(3));
  RecordCheck(trace, book);

  trace.commands.push_back(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc));
  trace.finds.push_back(book.find_order(1));
  RecordCheck(trace, book);

  trace.commands.push_back(book.add(4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc));
  trace.finds.push_back(book.find_order(4));
  RecordCheck(trace, book);
  return trace;
}

}  // namespace

TEST(St15Invariants, Ac57ThroughAc62) {
  lob::OrderBook book;
  EXPECT_TRUE(book.check_invariants());
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyAccepted(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc), 1, 1, lob::Side::Buy, 100,
                     50);
  ExpectDetail(book.find_order(1), lob::Side::Buy, 100, 50, 50, 0);
  const lob::OrderBook::LevelView first = book.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(first.orders.size(), 1u);
  ExpectRestingAccounting(first.orders.front(), 1, 50, 50, 0, 0);
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyAccepted(book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc), 2, 2, lob::Side::Buy, 100,
                     30);
  const lob::OrderBook::LevelView both = book.level_at(lob::Side::Buy, 100);
  ExpectLevel(both, {{1, 50}, {2, 30}});
  ASSERT_EQ(both.orders.size(), 2u);
  ExpectRestingAccounting(both.orders[0], 1, 50, 50, 0, 0);
  ExpectRestingAccounting(both.orders[1], 2, 30, 30, 0, 0);
  ExpectDetail(book.find_order(2), lob::Side::Buy, 100, 30, 30, 0);
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyCancelled(book.cancel(1), 3, 1, 50);
  EXPECT_FALSE(book.find_order(1).has_value());
  ExpectDetail(book.find_order(2), lob::Side::Buy, 100, 30, 30, 0);
  ExpectLevel(book.level_at(lob::Side::Buy, 100), {{2, 30}});
  EXPECT_TRUE(book.check_invariants());

  const lob::CommandResult fill = book.add(3, lob::Side::Sell, 100, 30, lob::TimeInForce::Gtc);
  EXPECT_EQ(fill.sequence, 4u);
  ASSERT_EQ(fill.events.size(), 2u);
  const auto* accepted = std::get_if<lob::Accepted>(&fill.events.front());
  ASSERT_NE(accepted, nullptr);
  EXPECT_EQ(accepted->order_id, 3u);
  EXPECT_EQ(accepted->side, lob::Side::Sell);
  EXPECT_EQ(accepted->price, 100);
  EXPECT_EQ(accepted->qty, 30u);
  EXPECT_EQ(accepted->time_in_force, lob::TimeInForce::Gtc);
  ExpectTrade(fill.events[1], 2, 3, lob::Side::Sell, 100, 30, 0, 0);
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
  EXPECT_EQ(book.total_resting_orders(), 0u);
  EXPECT_FALSE(book.find_order(2).has_value());
  EXPECT_FALSE(book.find_order(3).has_value());
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyRejected(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 5, 1,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyRejected(book.add(4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 6, 4,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_FALSE(book.find_order(4).has_value());
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyAccepted(book.add(5, lob::Side::Buy, 99, 1, lob::TimeInForce::Gtc), 7, 5, lob::Side::Buy, 99, 1);
  EXPECT_TRUE(book.check_invariants());
}

TEST(St15Invariants, Ac63RepeatsAc57ThroughAc62) {
  lob::OrderBook first_book;
  lob::OrderBook second_book;
  const InvariantTrace first = RunAc57ThroughAc62(first_book);
  const InvariantTrace second = RunAc57ThroughAc62(second_book);

  ASSERT_EQ(first.commands.size(), 6u);
  ASSERT_EQ(second.commands.size(), first.commands.size());
  for (std::size_t i = 0; i < first.commands.size(); ++i) {
    ExpectSameResult(first.commands[i], second.commands[i]);
  }
  ASSERT_EQ(first.finds.size(), second.finds.size());
  for (std::size_t i = 0; i < first.finds.size(); ++i) {
    ExpectSameDetail(first.finds[i], second.finds[i]);
  }
  ASSERT_EQ(first.checks.size(), second.checks.size());
  EXPECT_EQ(first.checks, second.checks);
  for (bool ok : first.checks) {
    EXPECT_TRUE(ok);
  }
}
