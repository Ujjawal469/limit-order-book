#include "lob/order_book.hpp"

#include <gtest/gtest.h>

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

}  // namespace

TEST(St12Depth, Ac46DepthThenAc48AndAc49) {
  lob::OrderBook book;
  EXPECT_TRUE(book.depth(lob::Side::Buy, 1).empty());
  EXPECT_TRUE(book.depth(lob::Side::Sell, 1).empty());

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

  const std::vector<lob::OrderBook::Quote> two_bids = book.depth(lob::Side::Buy, 2);
  ASSERT_EQ(two_bids.size(), 2u);
  ExpectQuote(two_bids[0], 102, 20, 1);
  ExpectQuote(two_bids[1], 100, 80, 2);

  EXPECT_TRUE(book.depth(lob::Side::Buy, 0).empty());

  const std::vector<lob::OrderBook::Quote> five_bids = book.depth(lob::Side::Buy, 5);
  ASSERT_EQ(five_bids.size(), 2u);
  ExpectQuote(five_bids[0], 102, 20, 1);
  ExpectQuote(five_bids[1], 100, 80, 2);

  const std::vector<lob::OrderBook::Quote> five_asks = book.depth(lob::Side::Sell, 5);
  ASSERT_EQ(five_asks.size(), 1u);
  ExpectQuote(five_asks[0], 105, 40, 1);

  ExpectLevel(book.level_at(lob::Side::Buy, 102), {{3, 20}});
  ExpectLevel(book.level_at(lob::Side::Buy, 100), {{1, 50}, {2, 30}});
  ExpectLevel(book.level_at(lob::Side::Sell, 105), {{4, 40}});

  ExpectOnlyModified(book.modify(1, 100, 40), 5, 1, 100, 100, 50, 40);
  EXPECT_TRUE(book.check_invariants());
  const std::optional<lob::OrderBook::Quote> bid = book.best_bid();
  ASSERT_TRUE(bid.has_value());
  ExpectQuote(*bid, 102, 20, 1);

  const std::vector<lob::OrderBook::Quote> after_modify = book.depth(lob::Side::Buy, 2);
  ASSERT_EQ(after_modify.size(), 2u);
  ExpectQuote(after_modify[0], 102, 20, 1);
  ExpectQuote(after_modify[1], 100, 70, 2);
}
