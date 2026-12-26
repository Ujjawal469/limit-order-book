#include "lob/order_book.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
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

void ExpectQuote(const std::optional<lob::PooledOrderBook::Quote>& quote, lob::Price price,
                 lob::Quantity total, std::uint64_t count) {
  ASSERT_TRUE(quote.has_value());
  EXPECT_EQ(quote->price, price);
  EXPECT_EQ(quote->total, total);
  EXPECT_EQ(quote->count, count);
}

void ExpectOracleQuote(const std::optional<lob::OrderBook::Quote>& quote, lob::Price price,
                       lob::Quantity total, std::uint64_t count) {
  ASSERT_TRUE(quote.has_value());
  EXPECT_EQ(quote->price, price);
  EXPECT_EQ(quote->total, total);
  EXPECT_EQ(quote->count, count);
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

void ExpectSamePooledDepth(const std::vector<lob::PooledOrderBook::Quote>& left,
                           const std::vector<lob::PooledOrderBook::Quote>& right) {
  ASSERT_EQ(left.size(), right.size());
  for (std::size_t index = 0; index < left.size(); ++index) {
    EXPECT_EQ(left[index].price, right[index].price);
    EXPECT_EQ(left[index].total, right[index].total);
    EXPECT_EQ(left[index].count, right[index].count);
  }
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

void ExpectSameDepth(const std::vector<lob::PooledOrderBook::Quote>& pooled,
                     const std::vector<lob::OrderBook::Quote>& oracle) {
  ASSERT_EQ(pooled.size(), oracle.size());
  for (std::size_t index = 0; index < pooled.size(); ++index) {
    EXPECT_EQ(pooled[index].price, oracle[index].price);
    EXPECT_EQ(pooled[index].total, oracle[index].total);
    EXPECT_EQ(pooled[index].count, oracle[index].count);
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

void ExpectSameQueries(const lob::PooledOrderBook& pooled, const lob::OrderBook& oracle) {
  ExpectSameQuote(pooled.best_bid(), oracle.best_bid());
  ExpectSameQuote(pooled.best_ask(), oracle.best_ask());
  ASSERT_EQ(pooled.spread().has_value(), oracle.spread().has_value());
  if (pooled.spread().has_value()) {
    EXPECT_EQ(*pooled.spread(), *oracle.spread());
  }
  EXPECT_EQ(pooled.bid_level_count(), oracle.bid_level_count());
  EXPECT_EQ(pooled.ask_level_count(), oracle.ask_level_count());
  EXPECT_EQ(pooled.total_resting_orders(), oracle.total_resting_orders());
  ExpectSameDepth(pooled.depth(lob::Side::Buy, 0), oracle.depth(lob::Side::Buy, 0));
  ExpectSameDepth(pooled.depth(lob::Side::Buy, 5), oracle.depth(lob::Side::Buy, 5));
  ExpectSameDepth(pooled.depth(lob::Side::Sell, 1), oracle.depth(lob::Side::Sell, 1));
  ExpectSameDepth(pooled.depth(lob::Side::Buy, 2), oracle.depth(lob::Side::Buy, 2));
  ExpectSameLevel(pooled.level_at(lob::Side::Buy, 100), oracle.level_at(lob::Side::Buy, 100));
  ExpectSameLevel(pooled.level_at(lob::Side::Buy, 99), oracle.level_at(lob::Side::Buy, 99));
  ExpectSameLevel(pooled.level_at(lob::Side::Sell, 100), oracle.level_at(lob::Side::Sell, 100));
  ExpectSameLevel(pooled.level_at(lob::Side::Sell, 101), oracle.level_at(lob::Side::Sell, 101));
  for (lob::OrderId id = 1; id <= 5; ++id) {
    const std::optional<lob::PooledOrderBook::OrderDetail> left = pooled.find_order(id);
    const std::optional<lob::OrderBook::OrderDetail> right = oracle.find_order(id);
    ASSERT_EQ(left.has_value(), right.has_value());
    if (!left.has_value()) {
      continue;
    }
    EXPECT_EQ(left->side, right->side);
    EXPECT_EQ(left->price, right->price);
    EXPECT_EQ(left->initial, right->initial);
    EXPECT_EQ(left->remaining, right->remaining);
    EXPECT_EQ(left->filled, right->filled);
  }
}

void RestThreeBuys(lob::PooledOrderBook& pooled, lob::OrderBook& oracle) {
  for (lob::OrderId id = 1; id <= 3; ++id) {
    const lob::CommandResult pooled_add =
        pooled.add(id, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
    const lob::CommandResult oracle_add =
        oracle.add(id, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
    EXPECT_EQ(pooled_add.sequence, id);
    EXPECT_EQ(oracle_add.sequence, id);
  }
}

void ApplyAc22(lob::PooledOrderBook& pooled, lob::OrderBook& oracle) {
  pooled.modify(2, 100, 4);
  oracle.modify(2, 100, 4);
  pooled.modify(1, 100, 12);
  oracle.modify(1, 100, 12);
}

void ApplyAc23Sell(lob::PooledOrderBook& pooled, lob::OrderBook& oracle) {
  const lob::CommandResult pooled_sell =
      pooled.add(4, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc);
  const lob::CommandResult oracle_sell =
      oracle.add(4, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc);
  EXPECT_EQ(pooled_sell.sequence, 6u);
  EXPECT_EQ(oracle_sell.sequence, 6u);
}

}  // namespace

TEST(E2St5Queries, Ac20EmptyBookReturnsEmptyQueryResults) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;

  EXPECT_FALSE(pooled->best_bid().has_value());
  EXPECT_FALSE(pooled->best_ask().has_value());
  EXPECT_FALSE(pooled->spread().has_value());
  EXPECT_EQ(pooled->bid_level_count(), 0u);
  EXPECT_EQ(pooled->ask_level_count(), 0u);
  EXPECT_TRUE(pooled->depth(lob::Side::Buy, 0).empty());
  EXPECT_TRUE(pooled->depth(lob::Side::Buy, 5).empty());
  const lob::PooledOrderBook::LevelView missing = pooled->level_at(lob::Side::Buy, 100);
  EXPECT_TRUE(missing.orders.empty());
  EXPECT_EQ(missing.total, 0u);
  EXPECT_EQ(missing.count, 0u);
  ExpectSameQueries(*pooled, oracle);

  ExpectOnlyRejected(pooled->add(1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 1, 1,
                     lob::RejectReason::InvalidQuantity);
  ExpectOnlyRejected(oracle.add(1, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 1, 1,
                     lob::RejectReason::InvalidQuantity);
}

TEST(E2St5Queries, Ac21BestBidAndLevelAtFollowArrivalOrder) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;
  RestThreeBuys(*pooled, oracle);

  ExpectQuote(pooled->best_bid(), 100, 30, 3);
  const lob::PooledOrderBook::LevelView level = pooled->level_at(lob::Side::Buy, 100);
  EXPECT_EQ(level.total, 30u);
  EXPECT_EQ(level.count, 3u);
  ASSERT_EQ(level.orders.size(), 3u);
  for (std::size_t index = 0; index < level.orders.size(); ++index) {
    EXPECT_EQ(level.orders[index].id, index + 1);
    EXPECT_EQ(level.orders[index].original, 10u);
    EXPECT_EQ(level.orders[index].remaining, 10u);
    EXPECT_EQ(level.orders[index].filled, 0u);
    EXPECT_EQ(level.orders[index].cancelled, 0u);
  }
  ExpectSameQueries(*pooled, oracle);

  ExpectOnlyRejected(pooled->add(4, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 4, 4,
                     lob::RejectReason::InvalidQuantity);
}

TEST(E2St5Queries, Ac22LevelAtFollowsAKeptPlaceAndALostPlace) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;
  RestThreeBuys(*pooled, oracle);

  pooled->modify(2, 100, 4);
  oracle.modify(2, 100, 4);
  const lob::PooledOrderBook::LevelView kept = pooled->level_at(lob::Side::Buy, 100);
  ASSERT_EQ(kept.orders.size(), 3u);
  EXPECT_EQ(kept.orders[0].id, 1u);
  EXPECT_EQ(kept.orders[1].id, 2u);
  EXPECT_EQ(kept.orders[2].id, 3u);
  EXPECT_EQ(kept.orders[1].remaining, 4u);
  EXPECT_EQ(kept.orders[1].cancelled, 6u);
  ASSERT_TRUE(pooled->best_bid().has_value());
  EXPECT_EQ(pooled->best_bid()->total, 24u);
  ExpectSameQueries(*pooled, oracle);
  EXPECT_EQ(pooled->total_resting_orders(), oracle.total_resting_orders());

  pooled->modify(1, 100, 12);
  oracle.modify(1, 100, 12);
  const lob::PooledOrderBook::LevelView moved = pooled->level_at(lob::Side::Buy, 100);
  ASSERT_EQ(moved.orders.size(), 3u);
  EXPECT_EQ(moved.orders[0].id, 2u);
  EXPECT_EQ(moved.orders[0].remaining, 4u);
  EXPECT_EQ(moved.orders[1].id, 3u);
  EXPECT_EQ(moved.orders[1].remaining, 10u);
  EXPECT_EQ(moved.orders[2].id, 1u);
  EXPECT_EQ(moved.orders[2].remaining, 12u);
  ExpectQuote(pooled->best_bid(), 100, 26, 3);
  ExpectSameQueries(*pooled, oracle);
  EXPECT_EQ(pooled->find_order(1)->remaining, oracle.find_order(1)->remaining);
  EXPECT_EQ(pooled->find_order(2)->remaining, oracle.find_order(2)->remaining);
  EXPECT_EQ(pooled->find_order(3)->remaining, oracle.find_order(3)->remaining);
  EXPECT_EQ(pooled->total_resting_orders(), 3u);
  EXPECT_EQ(pooled->total_resting_orders(), oracle.total_resting_orders());
}

TEST(E2St5Queries, Ac23BestAskSpreadDepthAndAMissingPrice) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;
  RestThreeBuys(*pooled, oracle);
  ApplyAc22(*pooled, oracle);
  ApplyAc23Sell(*pooled, oracle);

  ExpectQuote(pooled->best_ask(), 101, 5, 1);
  ASSERT_TRUE(pooled->spread().has_value());
  EXPECT_EQ(*pooled->spread(), 1);
  EXPECT_EQ(pooled->bid_level_count(), 1u);
  EXPECT_EQ(pooled->ask_level_count(), 1u);
  EXPECT_TRUE(pooled->depth(lob::Side::Buy, 0).empty());
  const std::vector<lob::PooledOrderBook::Quote> bids = pooled->depth(lob::Side::Buy, 5);
  ASSERT_EQ(bids.size(), 1u);
  EXPECT_EQ(bids[0].price, 100);
  EXPECT_EQ(bids[0].total, 26u);
  EXPECT_EQ(bids[0].count, 3u);
  const std::vector<lob::PooledOrderBook::Quote> asks = pooled->depth(lob::Side::Sell, 1);
  ASSERT_EQ(asks.size(), 1u);
  EXPECT_EQ(asks[0].price, 101);
  EXPECT_EQ(asks[0].total, 5u);
  EXPECT_EQ(asks[0].count, 1u);
  const lob::PooledOrderBook::LevelView missing = pooled->level_at(lob::Side::Sell, 100);
  EXPECT_TRUE(missing.orders.empty());
  EXPECT_EQ(missing.total, 0u);
  EXPECT_EQ(missing.count, 0u);
  ExpectSameQueries(*pooled, oracle);

  std::optional<lob::PooledOrderBook> second = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(second.has_value());
  lob::OrderBook second_oracle;
  second->add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  second->add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  second_oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  second_oracle.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  const std::vector<lob::PooledOrderBook::Quote> two = second->depth(lob::Side::Buy, 2);
  ASSERT_EQ(two.size(), 2u);
  EXPECT_EQ(two[0].price, 100);
  EXPECT_EQ(two[1].price, 99);
  ExpectSameDepth(two, second_oracle.depth(lob::Side::Buy, 2));

  ExpectOnlyRejected(pooled->add(5, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 7, 5,
                     lob::RejectReason::InvalidQuantity);
}

TEST(E2St5Queries, Ac24RejectedCommandLeavesTheQueryResultsUnchanged) {
  std::optional<lob::PooledOrderBook> pooled = lob::PooledOrderBook::create(4, 5, 1, 1000, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(pooled.has_value());
  lob::OrderBook oracle;
  RestThreeBuys(*pooled, oracle);
  ApplyAc22(*pooled, oracle);
  ApplyAc23Sell(*pooled, oracle);

  const std::optional<lob::PooledOrderBook::Quote> bid_before = pooled->best_bid();
  const std::optional<lob::PooledOrderBook::Quote> ask_before = pooled->best_ask();
  const std::optional<lob::Price> spread_before = pooled->spread();
  const std::uint64_t bid_levels_before = pooled->bid_level_count();
  const std::uint64_t ask_levels_before = pooled->ask_level_count();
  const std::vector<lob::PooledOrderBook::Quote> buy_depth_before = pooled->depth(lob::Side::Buy, 5);
  const std::vector<lob::PooledOrderBook::Quote> sell_depth_before = pooled->depth(lob::Side::Sell, 1);
  const lob::PooledOrderBook::LevelView buy_level_before = pooled->level_at(lob::Side::Buy, 100);
  const lob::PooledOrderBook::LevelView missing_before = pooled->level_at(lob::Side::Sell, 100);

  ExpectOnlyRejected(pooled->add(5, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 7, 5,
                     lob::RejectReason::InvalidQuantity);
  oracle.add(5, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc);

  ExpectSamePooledQuote(pooled->best_bid(), bid_before);
  ExpectSamePooledQuote(pooled->best_ask(), ask_before);
  ASSERT_EQ(pooled->spread().has_value(), spread_before.has_value());
  if (spread_before.has_value()) {
    EXPECT_EQ(*pooled->spread(), *spread_before);
  }
  EXPECT_EQ(pooled->bid_level_count(), bid_levels_before);
  EXPECT_EQ(pooled->ask_level_count(), ask_levels_before);
  ExpectSamePooledDepth(pooled->depth(lob::Side::Buy, 5), buy_depth_before);
  ExpectSamePooledDepth(pooled->depth(lob::Side::Sell, 1), sell_depth_before);
  ExpectSamePooledLevel(pooled->level_at(lob::Side::Buy, 100), buy_level_before);
  ExpectSamePooledLevel(pooled->level_at(lob::Side::Sell, 100), missing_before);
  ExpectQuote(pooled->best_ask(), 101, 5, 1);
  ASSERT_TRUE(pooled->spread().has_value());
  EXPECT_EQ(*pooled->spread(), 1);
  ExpectSameQueries(*pooled, oracle);

  ExpectOnlyRejected(pooled->add(6, lob::Side::Buy, 100, 0, lob::TimeInForce::Gtc), 8, 6,
                     lob::RejectReason::InvalidQuantity);
}

TEST(E2St5Queries, Ac25OrderBookQueryResultsAreUnchanged) {
  lob::OrderBook oracle;
  oracle.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  oracle.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  oracle.add(3, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  ExpectOracleQuote(oracle.best_bid(), 100, 30, 3);
  const lob::OrderBook::LevelView first = oracle.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(first.orders.size(), 3u);
  EXPECT_EQ(first.orders[0].id, 1u);
  EXPECT_EQ(first.orders[1].id, 2u);
  EXPECT_EQ(first.orders[2].id, 3u);

  oracle.modify(2, 100, 4);
  const lob::OrderBook::LevelView kept = oracle.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(kept.orders.size(), 3u);
  EXPECT_EQ(kept.orders[0].id, 1u);
  EXPECT_EQ(kept.orders[1].id, 2u);
  EXPECT_EQ(kept.orders[1].remaining, 4u);
  EXPECT_EQ(kept.orders[1].cancelled, 6u);
  EXPECT_EQ(kept.orders[2].id, 3u);
  ASSERT_TRUE(oracle.best_bid().has_value());
  EXPECT_EQ(oracle.best_bid()->total, 24u);

  oracle.modify(1, 100, 12);
  const lob::OrderBook::LevelView moved = oracle.level_at(lob::Side::Buy, 100);
  ASSERT_EQ(moved.orders.size(), 3u);
  EXPECT_EQ(moved.orders[0].id, 2u);
  EXPECT_EQ(moved.orders[0].remaining, 4u);
  EXPECT_EQ(moved.orders[1].id, 3u);
  EXPECT_EQ(moved.orders[1].remaining, 10u);
  EXPECT_EQ(moved.orders[2].id, 1u);
  EXPECT_EQ(moved.orders[2].remaining, 12u);
  ExpectOracleQuote(oracle.best_bid(), 100, 26, 3);

  const lob::CommandResult sell = oracle.add(4, lob::Side::Sell, 101, 5, lob::TimeInForce::Gtc);
  EXPECT_EQ(sell.sequence, 6u);
  ExpectOracleQuote(oracle.best_ask(), 101, 5, 1);
  ASSERT_TRUE(oracle.spread().has_value());
  EXPECT_EQ(*oracle.spread(), 1);
  EXPECT_EQ(oracle.bid_level_count(), 1u);
  EXPECT_EQ(oracle.ask_level_count(), 1u);
  EXPECT_TRUE(oracle.depth(lob::Side::Buy, 0).empty());
  const std::vector<lob::OrderBook::Quote> bids = oracle.depth(lob::Side::Buy, 5);
  ASSERT_EQ(bids.size(), 1u);
  EXPECT_EQ(bids[0].price, 100);
  EXPECT_EQ(bids[0].total, 26u);
  EXPECT_EQ(bids[0].count, 3u);
  const std::vector<lob::OrderBook::Quote> asks = oracle.depth(lob::Side::Sell, 1);
  ASSERT_EQ(asks.size(), 1u);
  EXPECT_EQ(asks[0].price, 101);
  EXPECT_EQ(asks[0].total, 5u);
  EXPECT_EQ(asks[0].count, 1u);
  EXPECT_TRUE(oracle.level_at(lob::Side::Sell, 100).orders.empty());

  lob::OrderBook second;
  second.add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  second.add(2, lob::Side::Buy, 99, 10, lob::TimeInForce::Gtc);
  const std::vector<lob::OrderBook::Quote> two = second.depth(lob::Side::Buy, 2);
  ASSERT_EQ(two.size(), 2u);
  EXPECT_EQ(two[0].price, 100);
  EXPECT_EQ(two[1].price, 99);
}
