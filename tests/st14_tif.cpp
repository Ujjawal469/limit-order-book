#include "lob/order_book.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <utility>
#include <vector>

namespace {

constexpr lob::TimeInForce kInvalidTif = static_cast<lob::TimeInForce>(4);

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

void ExpectQuote(const std::optional<lob::OrderBook::Quote>& quote, lob::Price price, lob::Quantity total,
                 std::uint64_t count) {
  ASSERT_TRUE(quote.has_value());
  EXPECT_EQ(quote->price, price);
  EXPECT_EQ(quote->total, total);
  EXPECT_EQ(quote->count, count);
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

struct ChainRecord {
  std::vector<lob::CommandResult> commands;
  std::optional<lob::OrderBook::Quote> best_bid_after_adds;
  std::optional<lob::OrderBook::Quote> best_ask_after_adds;
  std::optional<lob::Price> spread_after_adds;
  std::uint64_t resting_after_adds{};
  std::uint64_t bid_levels_after_adds{};
  std::uint64_t ask_levels_after_adds{};
  std::vector<lob::OrderBook::Quote> depth_two_bids_after_adds;
  std::vector<lob::OrderBook::Quote> depth_zero_bids_after_adds;
  std::vector<lob::OrderBook::Quote> depth_five_bids_after_adds;
  std::vector<lob::OrderBook::Quote> depth_five_asks_after_adds;
  std::optional<lob::OrderBook::OrderDetail> find_one_after_modify;
  std::optional<lob::OrderBook::Quote> best_bid_after_modify;
  std::vector<lob::OrderBook::Quote> depth_two_bids_after_modify;
  std::optional<lob::OrderBook::OrderDetail> find_five_after_qty;
  std::optional<lob::OrderBook::Quote> best_bid_after_qty;
  std::optional<lob::OrderBook::OrderDetail> find_five_after_price;
  std::optional<lob::OrderBook::OrderDetail> find_one_after_duplicate;
  std::optional<lob::OrderBook::OrderDetail> find_eight_after_bad_tif;
  std::optional<lob::OrderBook::Quote> best_bid_after_bad_tif;
  lob::OrderBook::LevelView bid_100_after_eight;
  std::optional<lob::OrderBook::OrderDetail> find_two_after_cancel;
  lob::OrderBook::LevelView bid_100_after_cancel;
  std::optional<lob::OrderBook::OrderDetail> find_two_after_readd;
  std::uint64_t resting_at_end{};
  std::uint64_t bid_levels_at_end{};
  std::uint64_t ask_levels_at_end{};
  std::optional<lob::Price> spread_at_end;
  lob::OrderBook::LevelView bid_102_at_end;
  lob::OrderBook::LevelView bid_100_at_end;
  lob::OrderBook::LevelView ask_105_at_end;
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
  } else if (const auto* cancelled = std::get_if<lob::Cancelled>(&left)) {
    const auto* other = std::get_if<lob::Cancelled>(&right);
    ASSERT_NE(other, nullptr);
    EXPECT_EQ(cancelled->order_id, other->order_id);
    EXPECT_EQ(cancelled->cancelled_qty, other->cancelled_qty);
  } else if (const auto* modified = std::get_if<lob::Modified>(&left)) {
    const auto* other = std::get_if<lob::Modified>(&right);
    ASSERT_NE(other, nullptr);
    EXPECT_EQ(modified->order_id, other->order_id);
    EXPECT_EQ(modified->old_price, other->old_price);
    EXPECT_EQ(modified->new_price, other->new_price);
    EXPECT_EQ(modified->old_qty, other->old_qty);
    EXPECT_EQ(modified->new_qty, other->new_qty);
    EXPECT_EQ(modified->priority_preserved, other->priority_preserved);
  } else {
    FAIL() << "unexpected event in the AC48 through AC54 chain";
  }
}

void ExpectSameResult(const lob::CommandResult& left, const lob::CommandResult& right) {
  EXPECT_EQ(left.sequence, right.sequence);
  ASSERT_EQ(left.events.size(), right.events.size());
  for (std::size_t i = 0; i < left.events.size(); ++i) {
    ExpectSameEvent(left.events[i], right.events[i]);
  }
}

void ExpectSameQuote(const std::optional<lob::OrderBook::Quote>& left,
                     const std::optional<lob::OrderBook::Quote>& right) {
  EXPECT_EQ(left.has_value(), right.has_value());
  if (left.has_value() && right.has_value()) {
    EXPECT_EQ(left->price, right->price);
    EXPECT_EQ(left->total, right->total);
    EXPECT_EQ(left->count, right->count);
  }
}

void ExpectSameDepth(const std::vector<lob::OrderBook::Quote>& left,
                     const std::vector<lob::OrderBook::Quote>& right) {
  ASSERT_EQ(left.size(), right.size());
  for (std::size_t i = 0; i < left.size(); ++i) {
    EXPECT_EQ(left[i].price, right[i].price);
    EXPECT_EQ(left[i].total, right[i].total);
    EXPECT_EQ(left[i].count, right[i].count);
  }
}

void ExpectSameDetail(const std::optional<lob::OrderBook::OrderDetail>& left,
                      const std::optional<lob::OrderBook::OrderDetail>& right) {
  EXPECT_EQ(left.has_value(), right.has_value());
  if (left.has_value() && right.has_value()) {
    EXPECT_EQ(left->side, right->side);
    EXPECT_EQ(left->price, right->price);
    EXPECT_EQ(left->initial, right->initial);
    EXPECT_EQ(left->remaining, right->remaining);
    EXPECT_EQ(left->filled, right->filled);
  }
}

void ExpectSameLevel(const lob::OrderBook::LevelView& left, const lob::OrderBook::LevelView& right) {
  EXPECT_EQ(left.total, right.total);
  EXPECT_EQ(left.count, right.count);
  ASSERT_EQ(left.orders.size(), right.orders.size());
  for (std::size_t i = 0; i < left.orders.size(); ++i) {
    EXPECT_EQ(left.orders[i].id, right.orders[i].id);
    EXPECT_EQ(left.orders[i].original, right.orders[i].original);
    EXPECT_EQ(left.orders[i].remaining, right.orders[i].remaining);
    EXPECT_EQ(left.orders[i].filled, right.orders[i].filled);
    EXPECT_EQ(left.orders[i].cancelled, right.orders[i].cancelled);
  }
}

ChainRecord RunAc48ThroughAc54(lob::OrderBook& book) {
  ChainRecord record;
  record.commands.push_back(book.add(1, lob::Side::Buy, 100, 50, lob::TimeInForce::Gtc));
  EXPECT_TRUE(book.check_invariants());
  record.commands.push_back(book.add(2, lob::Side::Buy, 100, 30, lob::TimeInForce::Gtc));
  EXPECT_TRUE(book.check_invariants());
  record.commands.push_back(book.add(3, lob::Side::Buy, 102, 20, lob::TimeInForce::Gtc));
  EXPECT_TRUE(book.check_invariants());
  record.commands.push_back(book.add(4, lob::Side::Sell, 105, 40, lob::TimeInForce::Gtc));
  EXPECT_TRUE(book.check_invariants());

  record.best_bid_after_adds = book.best_bid();
  record.best_ask_after_adds = book.best_ask();
  record.spread_after_adds = book.spread();
  record.resting_after_adds = book.total_resting_orders();
  record.bid_levels_after_adds = book.bid_level_count();
  record.ask_levels_after_adds = book.ask_level_count();
  record.depth_two_bids_after_adds = book.depth(lob::Side::Buy, 2);
  record.depth_zero_bids_after_adds = book.depth(lob::Side::Buy, 0);
  record.depth_five_bids_after_adds = book.depth(lob::Side::Buy, 5);
  record.depth_five_asks_after_adds = book.depth(lob::Side::Sell, 5);

  record.commands.push_back(book.modify(1, 100, 40));
  EXPECT_TRUE(book.check_invariants());
  record.find_one_after_modify = book.find_order(1);
  record.best_bid_after_modify = book.best_bid();
  record.depth_two_bids_after_modify = book.depth(lob::Side::Buy, 2);

  record.commands.push_back(book.add(5, lob::Side::Buy, 100, 0, kInvalidTif));
  EXPECT_TRUE(book.check_invariants());
  record.find_five_after_qty = book.find_order(5);
  record.best_bid_after_qty = book.best_bid();

  record.commands.push_back(book.add(5, lob::Side::Buy, 0, 10, kInvalidTif));
  EXPECT_TRUE(book.check_invariants());
  record.find_five_after_price = book.find_order(5);

  record.commands.push_back(book.add(1, lob::Side::Buy, 100, 10, kInvalidTif));
  EXPECT_TRUE(book.check_invariants());
  record.find_one_after_duplicate = book.find_order(1);

  record.commands.push_back(book.add(8, lob::Side::Buy, 100, 10, kInvalidTif));
  EXPECT_TRUE(book.check_invariants());
  record.find_eight_after_bad_tif = book.find_order(8);
  record.best_bid_after_bad_tif = book.best_bid();

  record.commands.push_back(book.add(8, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc));
  EXPECT_TRUE(book.check_invariants());
  record.bid_100_after_eight = book.level_at(lob::Side::Buy, 100);

  record.commands.push_back(book.cancel(2));
  EXPECT_TRUE(book.check_invariants());
  record.find_two_after_cancel = book.find_order(2);
  record.bid_100_after_cancel = book.level_at(lob::Side::Buy, 100);

  record.commands.push_back(book.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc));
  EXPECT_TRUE(book.check_invariants());
  record.find_two_after_readd = book.find_order(2);
  record.resting_at_end = book.total_resting_orders();
  record.bid_levels_at_end = book.bid_level_count();
  record.ask_levels_at_end = book.ask_level_count();
  record.spread_at_end = book.spread();
  record.bid_102_at_end = book.level_at(lob::Side::Buy, 102);
  record.bid_100_at_end = book.level_at(lob::Side::Buy, 100);
  record.ask_105_at_end = book.level_at(lob::Side::Sell, 105);
  return record;
}

void ExpectAc48ThroughAc54(const ChainRecord& record) {
  ASSERT_EQ(record.commands.size(), 12u);
  ExpectOnlyAccepted(record.commands[0], 1, 1, lob::Side::Buy, 100, 50);
  ExpectOnlyAccepted(record.commands[1], 2, 2, lob::Side::Buy, 100, 30);
  ExpectOnlyAccepted(record.commands[2], 3, 3, lob::Side::Buy, 102, 20);
  ExpectOnlyAccepted(record.commands[3], 4, 4, lob::Side::Sell, 105, 40);

  ExpectQuote(record.best_bid_after_adds, 102, 20, 1);
  ExpectQuote(record.best_ask_after_adds, 105, 40, 1);
  ASSERT_TRUE(record.spread_after_adds.has_value());
  EXPECT_EQ(*record.spread_after_adds, 3);
  EXPECT_EQ(record.resting_after_adds, 4u);
  EXPECT_EQ(record.bid_levels_after_adds, 2u);
  EXPECT_EQ(record.ask_levels_after_adds, 1u);
  ASSERT_EQ(record.depth_two_bids_after_adds.size(), 2u);
  EXPECT_EQ(record.depth_two_bids_after_adds[0].price, 102);
  EXPECT_EQ(record.depth_two_bids_after_adds[0].total, 20);
  EXPECT_EQ(record.depth_two_bids_after_adds[0].count, 1u);
  EXPECT_EQ(record.depth_two_bids_after_adds[1].price, 100);
  EXPECT_EQ(record.depth_two_bids_after_adds[1].total, 80);
  EXPECT_EQ(record.depth_two_bids_after_adds[1].count, 2u);
  EXPECT_TRUE(record.depth_zero_bids_after_adds.empty());
  ASSERT_EQ(record.depth_five_bids_after_adds.size(), 2u);
  EXPECT_EQ(record.depth_five_bids_after_adds[0].price, 102);
  EXPECT_EQ(record.depth_five_bids_after_adds[0].total, 20);
  EXPECT_EQ(record.depth_five_bids_after_adds[0].count, 1u);
  EXPECT_EQ(record.depth_five_bids_after_adds[1].price, 100);
  EXPECT_EQ(record.depth_five_bids_after_adds[1].total, 80);
  EXPECT_EQ(record.depth_five_bids_after_adds[1].count, 2u);
  ASSERT_EQ(record.depth_five_asks_after_adds.size(), 1u);
  EXPECT_EQ(record.depth_five_asks_after_adds[0].price, 105);
  EXPECT_EQ(record.depth_five_asks_after_adds[0].total, 40);
  EXPECT_EQ(record.depth_five_asks_after_adds[0].count, 1u);

  ExpectOnlyModified(record.commands[4], 5, 1, 100, 100, 50, 40);
  ExpectDetail(record.find_one_after_modify, lob::Side::Buy, 100, 50, 40, 0);
  ExpectQuote(record.best_bid_after_modify, 102, 20, 1);
  ASSERT_EQ(record.depth_two_bids_after_modify.size(), 2u);
  EXPECT_EQ(record.depth_two_bids_after_modify[0].price, 102);
  EXPECT_EQ(record.depth_two_bids_after_modify[0].total, 20);
  EXPECT_EQ(record.depth_two_bids_after_modify[0].count, 1u);
  EXPECT_EQ(record.depth_two_bids_after_modify[1].price, 100);
  EXPECT_EQ(record.depth_two_bids_after_modify[1].total, 70);
  EXPECT_EQ(record.depth_two_bids_after_modify[1].count, 2u);

  ExpectOnlyRejected(record.commands[5], 6, 5, lob::RejectReason::InvalidQuantity);
  EXPECT_NE(std::get<lob::Rejected>(record.commands[5].events.front()).reason,
            lob::RejectReason::InvalidTimeInForce);
  EXPECT_FALSE(record.find_five_after_qty.has_value());
  ExpectQuote(record.best_bid_after_qty, 102, 20, 1);

  ExpectOnlyRejected(record.commands[6], 7, 5, lob::RejectReason::InvalidPrice);
  EXPECT_FALSE(record.find_five_after_price.has_value());

  ExpectOnlyRejected(record.commands[7], 8, 1, lob::RejectReason::DuplicateOrderId);
  EXPECT_NE(std::get<lob::Rejected>(record.commands[7].events.front()).reason,
            lob::RejectReason::InvalidTimeInForce);
  ExpectDetail(record.find_one_after_duplicate, lob::Side::Buy, 100, 50, 40, 0);

  ExpectOnlyRejected(record.commands[8], 9, 8, lob::RejectReason::InvalidTimeInForce);
  EXPECT_FALSE(record.find_eight_after_bad_tif.has_value());
  ExpectQuote(record.best_bid_after_bad_tif, 102, 20, 1);

  ExpectOnlyAccepted(record.commands[9], 10, 8, lob::Side::Buy, 100, 10);
  ExpectLevel(record.bid_100_after_eight, {{1, 40}, {2, 30}, {8, 10}});
  EXPECT_EQ(record.bid_100_after_eight.total, 80);
  EXPECT_EQ(record.bid_100_after_eight.count, 3u);

  ExpectOnlyCancelled(record.commands[10], 11, 2, 30);
  EXPECT_FALSE(record.find_two_after_cancel.has_value());
  ExpectLevel(record.bid_100_after_cancel, {{1, 40}, {8, 10}});
  EXPECT_EQ(record.bid_100_after_cancel.total, 50);
  EXPECT_EQ(record.bid_100_after_cancel.count, 2u);

  ExpectOnlyRejected(record.commands[11], 12, 2, lob::RejectReason::DuplicateOrderId);
  EXPECT_FALSE(record.find_two_after_readd.has_value());
  EXPECT_EQ(record.resting_at_end, 4u);
  EXPECT_EQ(record.bid_levels_at_end, 2u);
  EXPECT_EQ(record.ask_levels_at_end, 1u);
  ASSERT_TRUE(record.spread_at_end.has_value());
  EXPECT_EQ(*record.spread_at_end, 3);
}

void ExpectSameChain(const ChainRecord& left, const ChainRecord& right) {
  ASSERT_EQ(left.commands.size(), right.commands.size());
  for (std::size_t i = 0; i < left.commands.size(); ++i) {
    ExpectSameResult(left.commands[i], right.commands[i]);
  }
  ExpectSameQuote(left.best_bid_after_adds, right.best_bid_after_adds);
  ExpectSameQuote(left.best_ask_after_adds, right.best_ask_after_adds);
  EXPECT_EQ(left.spread_after_adds, right.spread_after_adds);
  EXPECT_EQ(left.resting_after_adds, right.resting_after_adds);
  EXPECT_EQ(left.bid_levels_after_adds, right.bid_levels_after_adds);
  EXPECT_EQ(left.ask_levels_after_adds, right.ask_levels_after_adds);
  ExpectSameDepth(left.depth_two_bids_after_adds, right.depth_two_bids_after_adds);
  ExpectSameDepth(left.depth_zero_bids_after_adds, right.depth_zero_bids_after_adds);
  ExpectSameDepth(left.depth_five_bids_after_adds, right.depth_five_bids_after_adds);
  ExpectSameDepth(left.depth_five_asks_after_adds, right.depth_five_asks_after_adds);
  ExpectSameDetail(left.find_one_after_modify, right.find_one_after_modify);
  ExpectSameQuote(left.best_bid_after_modify, right.best_bid_after_modify);
  ExpectSameDepth(left.depth_two_bids_after_modify, right.depth_two_bids_after_modify);
  ExpectSameDetail(left.find_five_after_qty, right.find_five_after_qty);
  ExpectSameQuote(left.best_bid_after_qty, right.best_bid_after_qty);
  ExpectSameDetail(left.find_five_after_price, right.find_five_after_price);
  ExpectSameDetail(left.find_one_after_duplicate, right.find_one_after_duplicate);
  ExpectSameDetail(left.find_eight_after_bad_tif, right.find_eight_after_bad_tif);
  ExpectSameQuote(left.best_bid_after_bad_tif, right.best_bid_after_bad_tif);
  ExpectSameLevel(left.bid_100_after_eight, right.bid_100_after_eight);
  ExpectSameDetail(left.find_two_after_cancel, right.find_two_after_cancel);
  ExpectSameLevel(left.bid_100_after_cancel, right.bid_100_after_cancel);
  ExpectSameDetail(left.find_two_after_readd, right.find_two_after_readd);
  EXPECT_EQ(left.resting_at_end, right.resting_at_end);
  EXPECT_EQ(left.bid_levels_at_end, right.bid_levels_at_end);
  EXPECT_EQ(left.ask_levels_at_end, right.ask_levels_at_end);
  EXPECT_EQ(left.spread_at_end, right.spread_at_end);
  ExpectSameLevel(left.bid_102_at_end, right.bid_102_at_end);
  ExpectSameLevel(left.bid_100_at_end, right.bid_100_at_end);
  ExpectSameLevel(left.ask_105_at_end, right.ask_105_at_end);
}

}  // namespace

TEST(St14Tif, Ac48ThroughAc54) {
  lob::OrderBook book;
  const ChainRecord record = RunAc48ThroughAc54(book);
  ExpectAc48ThroughAc54(record);

  ExpectOnlyAccepted(book.add(5, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc), 13, 5, lob::Side::Buy, 100,
                     10);
  EXPECT_TRUE(book.check_invariants());
}

TEST(St14Tif, Ac56RepeatsAc48ThroughAc54) {
  lob::OrderBook first_book;
  lob::OrderBook second_book;
  const ChainRecord first = RunAc48ThroughAc54(first_book);
  const ChainRecord second = RunAc48ThroughAc54(second_book);
  ExpectAc48ThroughAc54(first);
  ExpectAc48ThroughAc54(second);
  ExpectSameChain(first, second);
}

TEST(St14Tif, InvalidTimeInForcePrecedesFokAndPostOnly) {
  lob::OrderBook book;
  ExpectOnlyAccepted(book.add(1, lob::Side::Sell, 100, 10, lob::TimeInForce::Gtc), 1, 1, lob::Side::Sell, 100,
                     10);
  EXPECT_TRUE(book.check_invariants());

  const lob::CommandResult rejected = book.add(2, lob::Side::Buy, 100, 10, kInvalidTif);
  EXPECT_TRUE(book.check_invariants());
  ExpectOnlyRejected(rejected, 2, 2, lob::RejectReason::InvalidTimeInForce);
  EXPECT_NE(std::get<lob::Rejected>(rejected.events.front()).reason, lob::RejectReason::PostOnlyWouldCross);
  EXPECT_NE(std::get<lob::Rejected>(rejected.events.front()).reason,
            lob::RejectReason::FokInsufficientLiquidity);
  ExpectLevel(book.level_at(lob::Side::Sell, 100), {{1, 10}});
  EXPECT_FALSE(book.find_order(2).has_value());

  const lob::CommandResult filled = book.add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_TRUE(book.check_invariants());
  EXPECT_EQ(filled.sequence, 3u);
  ASSERT_EQ(filled.events.size(), 2u);
  const auto* accepted = std::get_if<lob::Accepted>(&filled.events[0]);
  ASSERT_NE(accepted, nullptr);
  EXPECT_EQ(accepted->order_id, 2u);
  const auto* trade = std::get_if<lob::Trade>(&filled.events[1]);
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->maker_id, 1u);
  EXPECT_EQ(trade->taker_id, 2u);
  EXPECT_EQ(trade->price, 100);
  EXPECT_EQ(trade->qty, 10u);
  EXPECT_EQ(book.total_resting_orders(), 0u);
  EXPECT_FALSE(book.find_order(1).has_value());
  EXPECT_FALSE(book.find_order(2).has_value());
}
