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

void ExpectOnlyModified(const lob::CommandResult& result, std::uint64_t sequence, lob::OrderId id,
                        lob::Price old_price, lob::Price new_price, lob::Quantity old_qty,
                        lob::Quantity new_qty) {
  EXPECT_EQ(result.sequence, sequence);
  ASSERT_EQ(result.events.size(), 1u);
  const auto* modified = std::get_if<lob::Modified>(&result.events.front());
  ASSERT_NE(modified, nullptr);
  EXPECT_EQ(modified->order_id, id);
  EXPECT_EQ(modified->old_price, old_price);
  EXPECT_EQ(modified->new_price, new_price);
  EXPECT_EQ(modified->old_qty, old_qty);
  EXPECT_EQ(modified->new_qty, new_qty);
  EXPECT_TRUE(modified->priority_preserved);
}

void ExpectLevel(const lob::OrderBook::LevelView& level,
                 const std::vector<std::pair<lob::OrderId, lob::Quantity>>& expected) {
  ASSERT_EQ(level.orders.size(), expected.size());
  for (std::size_t i = 0; i < expected.size(); ++i) {
    EXPECT_EQ(level.orders[i].id, expected[i].first);
    EXPECT_EQ(level.orders[i].remaining, expected[i].second);
  }
}

void ExpectQuote(const lob::OrderBook::Quote& quote, lob::Price price, lob::Quantity total,
                 std::uint64_t count) {
  EXPECT_EQ(quote.price, price);
  EXPECT_EQ(quote.total, total);
  EXPECT_EQ(quote.count, count);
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

}  // namespace

TEST(St13Find, Ac46AndAc47Find) {
  lob::OrderBook book;
  EXPECT_FALSE(book.find_order(1).has_value());

  ExpectOnlyAccepted(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc), 1, 1, lob::Side::Buy, 100,
                     50);
  EXPECT_TRUE(book.check_invariants());
  ExpectDetail(book.find_order(1), lob::Side::Buy, 100, 50, 50, 0);

  ExpectOnlyRejected(book.add(9, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 2, 9,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.find_order(9).has_value());
  ExpectDetail(book.find_order(1), lob::Side::Buy, 100, 50, 50, 0);
  ExpectLevel(book.level_at(lob::Side::Buy, 100), {{1, 50}});
}

TEST(St13Find, Ac49FindOmitsCancelled) {
  lob::OrderBook book;
  ExpectOnlyAccepted(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc), 1, 1, lob::Side::Buy, 100,
                     50);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc), 2, 2, lob::Side::Buy, 100,
                     30);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(book.add(3, lob::Side::Buy, 102, 20, lob::TimeInForce::Gtc), 3, 3, lob::Side::Buy, 102,
                     20);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(book.add(4, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc), 4, 4, lob::Side::Sell,
                     105, 40);
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyModified(book.modify(1, 100, 40), 5, 1, 100, 100, 50, 40);
  EXPECT_TRUE(book.check_invariants());
  ExpectDetail(book.find_order(1), lob::Side::Buy, 100, 50, 40, 0);

  const lob::OrderBook::LevelView bid100 = book.level_at(lob::Side::Buy, 100);
  ASSERT_GE(bid100.orders.size(), 1u);
  EXPECT_EQ(bid100.orders[0].id, 1);
  EXPECT_EQ(bid100.orders[0].original, 50);
  EXPECT_EQ(bid100.orders[0].cancelled, 10);

  const std::optional<lob::OrderBook::Quote> bid = book.best_bid();
  ASSERT_TRUE(bid.has_value());
  ExpectQuote(*bid, 102, 20, 1);

  const std::vector<lob::OrderBook::Quote> two_bids = book.depth(lob::Side::Buy, 2);
  ASSERT_EQ(two_bids.size(), 2u);
  ExpectQuote(two_bids[0], 102, 20, 1);
  ExpectQuote(two_bids[1], 100, 70, 2);

  ExpectOnlyRejected(book.add(9, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 6, 9,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
}

TEST(St13Find, Ac54CancelledIdIsNotFound) {
  lob::OrderBook book;
  ExpectOnlyAccepted(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc), 1, 1, lob::Side::Buy, 100,
                     50);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc), 2, 2, lob::Side::Buy, 100,
                     30);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(book.add(3, lob::Side::Buy, 102, 20, lob::TimeInForce::Gtc), 3, 3, lob::Side::Buy, 102,
                     20);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(book.add(4, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc), 4, 4, lob::Side::Sell,
                     105, 40);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyModified(book.modify(1, 100, 40), 5, 1, 100, 100, 50, 40);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyAccepted(book.add(8, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 6, 8, lob::Side::Buy, 100,
                     10);
  EXPECT_TRUE(book.check_invariants());

  ExpectOnlyCancelled(book.cancel(2), 7, 2, 30);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.find_order(2).has_value());
  const lob::OrderBook::LevelView bid100 = book.level_at(lob::Side::Buy, 100);
  ExpectLevel(bid100, {{1, 40}, {8, 10}});
  EXPECT_EQ(bid100.total, 50);
  EXPECT_EQ(bid100.count, 2u);

  ExpectOnlyRejected(book.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 8, 2,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_FALSE(book.find_order(2).has_value());
  EXPECT_EQ(book.total_resting_orders(), 4u);
  EXPECT_EQ(book.bid_level_count(), 2u);
  EXPECT_EQ(book.ask_level_count(), 1u);
  ASSERT_TRUE(book.spread().has_value());
  EXPECT_EQ(*book.spread(), 3);
}

TEST(St13Find, Ac55FilledIdIsNotFound) {
  lob::OrderBook book;
  ExpectOnlyAccepted(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 1, 1, lob::Side::Buy, 100,
                     10);
  EXPECT_TRUE(book.check_invariants());

  const lob::CommandResult crossed = book.add(2, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(crossed.sequence, 2u);
  EXPECT_EQ(book.total_resting_orders(), 0u);
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_FALSE(book.find_order(2).has_value());

  ExpectOnlyRejected(book.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 3, 1,
                     lob::RejectReason::DuplicateOrderId);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(book.total_resting_orders(), 0u);
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_FALSE(book.find_order(2).has_value());
}
