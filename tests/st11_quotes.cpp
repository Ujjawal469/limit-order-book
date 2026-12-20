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

void ExpectLevel(const lob::OrderBook::LevelView& level,
                 const std::vector<std::pair<lob::OrderId, lob::Quantity>>& expected) {
  ASSERT_EQ(level.orders.size(), expected.size());
  for (std::size_t i = 0; i < expected.size(); ++i) {
    EXPECT_EQ(level.orders[i].id, expected[i].first);
    EXPECT_EQ(level.orders[i].remaining, expected[i].second);
  }
}

void ExpectEmptyQuotes(const lob::OrderBook& book) {
  EXPECT_FALSE(book.best_bid().has_value());
  EXPECT_FALSE(book.best_ask().has_value());
  EXPECT_FALSE(book.spread().has_value());
  EXPECT_EQ(book.total_resting_orders(), 0u);
  EXPECT_EQ(book.bid_level_count(), 0u);
  EXPECT_EQ(book.ask_level_count(), 0u);
}

void ExpectQuote(const std::optional<lob::OrderBook::Quote>& quote, lob::Price price, lob::Quantity total,
                 std::uint64_t count) {
  ASSERT_TRUE(quote.has_value());
  EXPECT_EQ(quote->price, price);
  EXPECT_EQ(quote->total, total);
  EXPECT_EQ(quote->count, count);
}

}  // namespace

TEST(St11Quotes, Ac46ThenAc47) {
  lob::OrderBook book;
  ExpectEmptyQuotes(book);

  ExpectOnlyAccepted(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc), 1, 1, lob::Side::Buy, 100,
                     50);
  EXPECT_TRUE(book.check_invariants());

  ExpectQuote(book.best_bid(), 100, 50, 1);
  EXPECT_FALSE(book.best_ask().has_value());
  EXPECT_FALSE(book.spread().has_value());
  EXPECT_EQ(book.total_resting_orders(), 1u);
  EXPECT_EQ(book.bid_level_count(), 1u);
  EXPECT_EQ(book.ask_level_count(), 0u);

  ExpectOnlyRejected(book.add(9, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 2, 9,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
  ExpectLevel(book.level_at(lob::Side::Buy, 100), {{1, 50}});
}

TEST(St11Quotes, Ac48BothSides) {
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

  ExpectQuote(book.best_bid(), 102, 20, 1);
  ExpectQuote(book.best_ask(), 105, 40, 1);
  ASSERT_TRUE(book.spread().has_value());
  EXPECT_EQ(book.spread(), 3);
  EXPECT_EQ(book.total_resting_orders(), 4u);
  EXPECT_EQ(book.bid_level_count(), 2u);
  EXPECT_EQ(book.ask_level_count(), 1u);

  ExpectOnlyRejected(book.add(9, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 5, 9,
                     lob::RejectReason::InvalidQuantity);
  EXPECT_TRUE(book.check_invariants());
  ExpectLevel(book.level_at(lob::Side::Buy, 102), {{3, 20}});
  ExpectLevel(book.level_at(lob::Side::Buy, 100), {{1, 50}, {2, 30}});
  ExpectLevel(book.level_at(lob::Side::Sell, 105), {{4, 40}});
}
