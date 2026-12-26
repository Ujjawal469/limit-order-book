#include "lob/order_book.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <variant>
#include <vector>

namespace {

void ExpectSameEvents(const lob::CommandResult& pooled, const lob::CommandResult& oracle) {
  EXPECT_EQ(pooled.sequence, oracle.sequence);
  ASSERT_EQ(pooled.events.size(), oracle.events.size());
  for (std::size_t index = 0; index < pooled.events.size(); ++index) {
    const lob::Event& left = pooled.events[index];
    const lob::Event& right = oracle.events[index];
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
}

void ExpectQuote(const std::optional<lob::PooledOrderBook::Quote>& quote, lob::Price price,
                 lob::Quantity total, std::uint64_t count) {
  ASSERT_TRUE(quote.has_value());
  EXPECT_EQ(quote->price, price);
  EXPECT_EQ(quote->total, total);
  EXPECT_EQ(quote->count, count);
}

void ExpectSameQuote(const std::optional<lob::PooledOrderBook::Quote>& pooled,
                     const std::optional<lob::OrderBook::Quote>& oracle) {
  ASSERT_EQ(pooled.has_value(), oracle.has_value());
  if (!pooled.has_value()) {
    return;
  }
  EXPECT_EQ(pooled->price, oracle->price);
  EXPECT_EQ(pooled->total, oracle->total);
  EXPECT_EQ(pooled->count, oracle->count);
}

void ExpectSamePooledQuote(const std::optional<lob::PooledOrderBook::Quote>& left,
                           const std::optional<lob::PooledOrderBook::Quote>& right) {
  ASSERT_EQ(left.has_value(), right.has_value());
  if (!left.has_value()) {
    return;
  }
  EXPECT_EQ(left->price, right->price);
  EXPECT_EQ(left->total, right->total);
  EXPECT_EQ(left->count, right->count);
}

void ExpectSameDepth(const std::vector<lob::PooledOrderBook::Quote>& pooled,
                     const std::vector<lob::OrderBook::Quote>& oracle) {
  ASSERT_EQ(pooled.size(), oracle.size());
  for (std::size_t index = 0; index < pooled.size(); ++index) {
    EXPECT_EQ(pooled[index].price, oracle[index].price);
    EXPECT_EQ(pooled[index].total, oracle[index].total);
    EXPECT_EQ(pooled[index].count, oracle[index].count);
  }
}

void ExpectSamePooledDepth(const std::vector<lob::PooledOrderBook::Quote>& left,
                           const std::vector<lob::PooledOrderBook::Quote>& right) {
  ASSERT_EQ(left.size(), right.size());
  for (std::size_t index = 0; index < left.size(); ++index) {
    EXPECT_EQ(left[index].price, right[index].price);
    EXPECT_EQ(left[index].total, right[index].total);
    EXPECT_EQ(left[index].count, right[index].count);
  }
}

void ExpectSameLevel(const lob::PooledOrderBook::LevelView& pooled,
                     const lob::OrderBook::LevelView& oracle) {
  EXPECT_EQ(pooled.total, oracle.total);
  EXPECT_EQ(pooled.count, oracle.count);
  ASSERT_EQ(pooled.orders.size(), oracle.orders.size());
  for (std::size_t index = 0; index < pooled.orders.size(); ++index) {
    EXPECT_EQ(pooled.orders[index].id, oracle.orders[index].id);
    EXPECT_EQ(pooled.orders[index].original, oracle.orders[index].original);
    EXPECT_EQ(pooled.orders[index].remaining, oracle.orders[index].remaining);
    EXPECT_EQ(pooled.orders[index].filled, oracle.orders[index].filled);
    EXPECT_EQ(pooled.orders[index].cancelled, oracle.orders[index].cancelled);
  }
}

void ExpectSamePooledLevel(const lob::PooledOrderBook::LevelView& left,
                           const lob::PooledOrderBook::LevelView& right) {
  EXPECT_EQ(left.total, right.total);
  EXPECT_EQ(left.count, right.count);
  ASSERT_EQ(left.orders.size(), right.orders.size());
  for (std::size_t index = 0; index < left.orders.size(); ++index) {
    EXPECT_EQ(left.orders[index].id, right.orders[index].id);
    EXPECT_EQ(left.orders[index].original, right.orders[index].original);
    EXPECT_EQ(left.orders[index].remaining, right.orders[index].remaining);
    EXPECT_EQ(left.orders[index].filled, right.orders[index].filled);
    EXPECT_EQ(left.orders[index].cancelled, right.orders[index].cancelled);
  }
}

lob::PooledOrderBook MakeBook(lob::PooledOrderBook::LadderKind kind) {
  std::optional<lob::PooledOrderBook> book = lob::PooledOrderBook::create(4, 5, 90, 110, kind);
  EXPECT_TRUE(book.has_value());
  return std::move(*book);
}

void RunAc27(lob::PooledOrderBook& pooled, lob::OrderBook& oracle) {
  const lob::CommandResult pooled_buy =
      pooled.add(1, lob::Side::Buy, 90, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_buy =
      oracle.add(1, lob::Side::Buy, 90, 10, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_buy, oracle_buy);
  const lob::CommandResult pooled_sell =
      pooled.add(2, lob::Side::Sell, 110, 5, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_sell =
      oracle.add(2, lob::Side::Sell, 110, 5, lob::TimeInForce::Gtc);
  ExpectSameEvents(pooled_sell, oracle_sell);

  ExpectQuote(pooled.best_bid(), 90, 10, 1);
  ExpectQuote(pooled.best_ask(), 110, 5, 1);
  ASSERT_TRUE(pooled.spread().has_value());
  EXPECT_EQ(*pooled.spread(), 20);
  ExpectSameQuote(pooled.best_bid(), oracle.best_bid());
  ExpectSameQuote(pooled.best_ask(), oracle.best_ask());
  ASSERT_EQ(pooled.spread().has_value(), oracle.spread().has_value());
  EXPECT_EQ(*pooled.spread(), *oracle.spread());
}

void RunAc31(lob::PooledOrderBook& pooled, lob::OrderBook& oracle) {
  ExpectSameEvents(pooled.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc),
                   oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc));
  ExpectSameEvents(pooled.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc),
                   oracle.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc));
  ExpectSameEvents(pooled.cancel(1), oracle.cancel(1));

  ExpectQuote(pooled.best_bid(), 99, 10, 1);
  const lob::PooledOrderBook::LevelView cleared = pooled.level_at(lob::Side::Buy, 100);
  EXPECT_TRUE(cleared.orders.empty());
  EXPECT_EQ(cleared.total, 0u);
  EXPECT_EQ(cleared.count, 0u);
  EXPECT_EQ(pooled.bid_level_count(), 1u);
  ExpectSameQuote(pooled.best_bid(), oracle.best_bid());
  ExpectSameLevel(pooled.level_at(lob::Side::Buy, 100), oracle.level_at(lob::Side::Buy, 100));
  EXPECT_EQ(pooled.bid_level_count(), oracle.bid_level_count());
}

void RunAc32(lob::PooledOrderBook& pooled, lob::OrderBook& oracle) {
  const lob::CommandResult first = pooled.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult second = pooled.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult third = pooled.add(3, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc);
  ExpectSameEvents(first, oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc));
  ExpectSameEvents(second, oracle.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc));
  ExpectSameEvents(third, oracle.add(3, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc));
  EXPECT_EQ(first.sequence, 1u);
  EXPECT_EQ(second.sequence, 2u);
  EXPECT_EQ(third.sequence, 3u);

  ExpectQuote(pooled.best_bid(), 100, 10, 1);
  ExpectQuote(pooled.best_ask(), 101, 5, 1);
  ASSERT_TRUE(pooled.spread().has_value());
  EXPECT_EQ(*pooled.spread(), 1);
  const std::vector<lob::PooledOrderBook::Quote> depth = pooled.depth(lob::Side::Buy, 2);
  ASSERT_EQ(depth.size(), 2u);
  EXPECT_EQ(depth[0].price, 100);
  EXPECT_EQ(depth[1].price, 99);
  const lob::PooledOrderBook::LevelView inside = pooled.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(inside.orders.size(), 1u);
  EXPECT_EQ(inside.orders.front().id, 1u);
  const lob::PooledOrderBook::LevelView outside = pooled.level_at(lob::Side::Buy, 89);
  EXPECT_TRUE(outside.orders.empty());
  EXPECT_EQ(outside.total, 0u);
  EXPECT_EQ(outside.count, 0u);

  ExpectSameQuote(pooled.best_bid(), oracle.best_bid());
  ExpectSameQuote(pooled.best_ask(), oracle.best_ask());
  ExpectSameDepth(pooled.depth(lob::Side::Buy, 2), oracle.depth(lob::Side::Buy, 2));
  ExpectSameLevel(pooled.level_at(lob::Side::Buy, 100), oracle.level_at(lob::Side::Buy, 100));
  ExpectSameLevel(pooled.level_at(lob::Side::Buy, 89), oracle.level_at(lob::Side::Buy, 89));

  const lob::CommandResult next = pooled.add(4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);
  EXPECT_EQ(next.sequence, 4u);
}

void ExpectSameBooks(const lob::PooledOrderBook& left, const lob::PooledOrderBook& right) {
  ExpectSamePooledQuote(left.best_bid(), right.best_bid());
  ExpectSamePooledQuote(left.best_ask(), right.best_ask());
  ASSERT_EQ(left.spread().has_value(), right.spread().has_value());
  if (left.spread().has_value()) {
    EXPECT_EQ(*left.spread(), *right.spread());
  }
  EXPECT_EQ(left.bid_level_count(), right.bid_level_count());
  EXPECT_EQ(left.ask_level_count(), right.ask_level_count());
  ExpectSamePooledDepth(left.depth(lob::Side::Buy, 2), right.depth(lob::Side::Buy, 2));
  ExpectSamePooledLevel(left.level_at(lob::Side::Buy, 100), right.level_at(lob::Side::Buy, 100));
  ExpectSamePooledLevel(left.level_at(lob::Side::Buy, 99), right.level_at(lob::Side::Buy, 99));
  ExpectSamePooledLevel(left.level_at(lob::Side::Buy, 90), right.level_at(lob::Side::Buy, 90));
  ExpectSamePooledLevel(left.level_at(lob::Side::Sell, 110), right.level_at(lob::Side::Sell, 110));
  ExpectSamePooledLevel(left.level_at(lob::Side::Buy, 89), right.level_at(lob::Side::Buy, 89));
}

}  // namespace

TEST(E2St7Ladder, Ac27InclusiveWindowBoundsCanRest) {
  lob::PooledOrderBook pooled = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::OrderBook oracle;
  RunAc27(pooled, oracle);
}

TEST(E2St7Ladder, Ac31ClearingTheBestLevelMovesTheBestPrice) {
  lob::PooledOrderBook pooled = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::OrderBook oracle;
  RunAc31(pooled, oracle);
}

TEST(E2St7Ladder, Ac32QueriesInsideTheWindowMatchOrderBook) {
  lob::PooledOrderBook pooled = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::OrderBook oracle;
  RunAc32(pooled, oracle);
}

TEST(E2St7Ladder, Ac33RingMatchesDirectForAc27Ac31AndAc32) {
  lob::OrderBook oracle27;
  lob::PooledOrderBook direct27 = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring27 = MakeBook(lob::PooledOrderBook::LadderKind::Ring);
  RunAc27(direct27, oracle27);
  lob::OrderBook ring_oracle27;
  RunAc27(ring27, ring_oracle27);
  ExpectSameBooks(direct27, ring27);
  const lob::PooledOrderBook::LevelView ring_outside = ring27.level_at(lob::Side::Buy, 89);
  EXPECT_TRUE(ring_outside.orders.empty());
  ExpectQuote(ring27.best_bid(), 90, 10, 1);
  ExpectQuote(ring27.best_ask(), 110, 5, 1);

  lob::OrderBook oracle31;
  lob::PooledOrderBook direct31 = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring31 = MakeBook(lob::PooledOrderBook::LadderKind::Ring);
  RunAc31(direct31, oracle31);
  lob::OrderBook ring_oracle31;
  RunAc31(ring31, ring_oracle31);
  ExpectSameBooks(direct31, ring31);

  lob::OrderBook oracle32;
  lob::PooledOrderBook direct32 = MakeBook(lob::PooledOrderBook::LadderKind::Direct);
  lob::PooledOrderBook ring32 = MakeBook(lob::PooledOrderBook::LadderKind::Ring);
  RunAc32(direct32, oracle32);
  lob::OrderBook ring_oracle32;
  RunAc32(ring32, ring_oracle32);
  ExpectSameBooks(direct32, ring32);
  EXPECT_TRUE(ring32.level_at(lob::Side::Buy, 89).orders.empty());
  ExpectQuote(ring32.best_bid(), 100, 10, 1);
  ExpectQuote(ring32.best_ask(), 101, 5, 1);
}

TEST(E2St7Ladder, Ac34OrderBookStillRestsTheWindowBounds) {
  lob::OrderBook oracle;
  const lob::CommandResult buy = oracle.add(1, lob::Side::Buy, 90, 10, lob::TimeInForce::Gtc);
  const lob::CommandResult sell = oracle.add(2, lob::Side::Sell, 110, 5, lob::TimeInForce::Gtc);
  EXPECT_EQ(buy.sequence, 1u);
  EXPECT_EQ(sell.sequence, 2u);
  ASSERT_TRUE(oracle.best_bid().has_value());
  EXPECT_EQ(oracle.best_bid()->price, 90);
  ASSERT_TRUE(oracle.best_ask().has_value());
  EXPECT_EQ(oracle.best_ask()->price, 110);
  ASSERT_TRUE(oracle.find_order(1).has_value());
  EXPECT_EQ(oracle.find_order(1)->price, 90);
  ASSERT_TRUE(oracle.find_order(2).has_value());
  EXPECT_EQ(oracle.find_order(2)->price, 110);
}
