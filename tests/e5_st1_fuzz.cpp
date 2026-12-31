#include "lob/order_book.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <iostream>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <unordered_set>
#include <variant>
#include <vector>

namespace {

enum class Kind : std::uint8_t { Add, Cancel, Modify };

struct Command {
  Kind kind{Kind::Add};
  lob::OrderId id{};
  lob::Side side{lob::Side::Buy};
  lob::Price price{};
  lob::Quantity qty{};
  lob::TimeInForce tif{lob::TimeInForce::Gtc};
  lob::Price new_price{};
  lob::Quantity new_qty{};
};

std::string KindName(Kind kind) {
  if (kind == Kind::Add) {
    return "add";
  }
  if (kind == Kind::Cancel) {
    return "cancel";
  }
  return "modify";
}

std::string FormatCommand(const Command& command) {
  std::ostringstream out;
  out << KindName(command.kind) << " id=" << command.id;
  if (command.kind == Kind::Add) {
    out << " side=" << (command.side == lob::Side::Buy ? "buy" : "sell")
        << " price=" << command.price << " qty=" << command.qty
        << " tif=" << static_cast<int>(command.tif);
  } else if (command.kind == Kind::Modify) {
    out << " new_price=" << command.new_price << " new_qty=" << command.new_qty;
  }
  return out.str();
}

std::string FormatSequence(std::uint64_t seed, const std::vector<Command>& commands) {
  std::ostringstream out;
  out << "seed=" << seed;
  for (std::size_t i = 0; i < commands.size(); ++i) {
    out << " [" << i << "] " << FormatCommand(commands[i]);
  }
  return out.str();
}

lob::Price ValidPrice(std::mt19937_64& rng) {
  return 90 + static_cast<lob::Price>(rng() % 21);
}

std::vector<Command> Generate(std::uint64_t seed) {
  std::mt19937_64 rng(seed);
  std::vector<Command> commands;
  commands.reserve(64);
  for (int i = 0; i < 64; ++i) {
    Command command;
    const std::uint64_t pick = rng() % 10;
    if (pick < 6) {
      command.kind = Kind::Add;
      command.id = 1 + (rng() % 40);
      command.side = (rng() % 2 == 0) ? lob::Side::Buy : lob::Side::Sell;
      const std::uint64_t shape = rng() % 12;
      if (shape == 0) {
        command.price = ValidPrice(rng);
        command.qty = 0;
      } else if (shape == 1) {
        command.price = (rng() % 2 == 0) ? 0 : -1;
        command.qty = 1 + (rng() % 5);
      } else if (shape == 2) {
        command.price = ValidPrice(rng);
        command.qty = 1 + (rng() % 5);
        command.tif = static_cast<lob::TimeInForce>(4);
      } else {
        command.price = ValidPrice(rng);
        command.qty = 1 + (rng() % 5);
        const std::uint64_t tif = rng() % 4;
        command.tif = static_cast<lob::TimeInForce>(tif);
      }
    } else if (pick < 8) {
      command.kind = Kind::Cancel;
      command.id = (rng() % 5 == 0) ? 1000 + (rng() % 10) : 1 + (rng() % 40);
    } else {
      command.kind = Kind::Modify;
      command.id = (rng() % 5 == 0) ? 1000 + (rng() % 10) : 1 + (rng() % 40);
      command.new_price = (rng() % 10 == 0) ? 0 : ValidPrice(rng);
      command.new_qty = (rng() % 10 == 0) ? 0 : 1 + (rng() % 5);
    }
    commands.push_back(command);
  }
  if (seed == 1) {
    commands[0].kind = Kind::Add;
    commands[0].id = 1;
    commands[0].side = lob::Side::Buy;
    commands[0].price = 100;
    commands[0].qty = 0;
    commands[0].tif = lob::TimeInForce::Gtc;
  } else if (seed == 2) {
    commands[0].kind = Kind::Add;
    commands[0].id = 1;
    commands[0].side = lob::Side::Buy;
    commands[0].price = 0;
    commands[0].qty = 2;
    commands[0].tif = lob::TimeInForce::Gtc;
  } else if (seed == 3) {
    commands[0].kind = Kind::Cancel;
    commands[0].id = 1000;
  }
  return commands;
}

bool SameQuote(const std::optional<lob::OrderBook::Quote>& left,
               const std::optional<lob::PooledOrderBook::Quote>& right) {
  if (left.has_value() != right.has_value()) {
    return false;
  }
  if (!left.has_value()) {
    return true;
  }
  return left->price == right->price && left->total == right->total && left->count == right->count;
}

bool SameDetail(const std::optional<lob::OrderBook::OrderDetail>& left,
                const std::optional<lob::PooledOrderBook::OrderDetail>& right) {
  if (left.has_value() != right.has_value()) {
    return false;
  }
  if (!left.has_value()) {
    return true;
  }
  return left->side == right->side && left->price == right->price && left->initial == right->initial &&
         left->remaining == right->remaining && left->filled == right->filled;
}

bool SameDepth(const std::vector<lob::OrderBook::Quote>& left,
               const std::vector<lob::PooledOrderBook::Quote>& right) {
  if (left.size() != right.size()) {
    return false;
  }
  for (std::size_t i = 0; i < left.size(); ++i) {
    if (left[i].price != right[i].price || left[i].total != right[i].total ||
        left[i].count != right[i].count) {
      return false;
    }
  }
  return true;
}

bool SameEvent(const lob::Event& left, const lob::Event& right) {
  if (left.index() != right.index()) {
    return false;
  }
  if (const auto* accepted = std::get_if<lob::Accepted>(&left)) {
    const auto* other = std::get_if<lob::Accepted>(&right);
    return accepted->order_id == other->order_id && accepted->side == other->side &&
           accepted->price == other->price && accepted->qty == other->qty &&
           accepted->time_in_force == other->time_in_force;
  }
  if (const auto* rejected = std::get_if<lob::Rejected>(&left)) {
    const auto* other = std::get_if<lob::Rejected>(&right);
    return rejected->order_id == other->order_id && rejected->reason == other->reason;
  }
  if (const auto* trade = std::get_if<lob::Trade>(&left)) {
    const auto* other = std::get_if<lob::Trade>(&right);
    return trade->maker_id == other->maker_id && trade->taker_id == other->taker_id &&
           trade->taker_side == other->taker_side && trade->price == other->price &&
           trade->qty == other->qty && trade->maker_remaining == other->maker_remaining &&
           trade->taker_remaining == other->taker_remaining;
  }
  if (const auto* cancelled = std::get_if<lob::Cancelled>(&left)) {
    const auto* other = std::get_if<lob::Cancelled>(&right);
    return cancelled->order_id == other->order_id && cancelled->cancelled_qty == other->cancelled_qty;
  }
  const auto* modified = std::get_if<lob::Modified>(&left);
  const auto* other = std::get_if<lob::Modified>(&right);
  return modified->order_id == other->order_id && modified->old_price == other->old_price &&
         modified->new_price == other->new_price && modified->old_qty == other->old_qty &&
         modified->new_qty == other->new_qty &&
         modified->priority_preserved == other->priority_preserved;
}

bool SameResult(const lob::CommandResult& left, const lob::CommandResult& right) {
  if (left.sequence != right.sequence || left.events.size() != right.events.size()) {
    return false;
  }
  for (std::size_t i = 0; i < left.events.size(); ++i) {
    if (!SameEvent(left.events[i], right.events[i])) {
      return false;
    }
  }
  return true;
}

lob::CommandResult ApplyOracle(lob::OrderBook& book, const Command& command) {
  if (command.kind == Kind::Add) {
    return book.add(command.id, command.side, command.price, command.qty, command.tif);
  }
  if (command.kind == Kind::Cancel) {
    return book.cancel(command.id);
  }
  return book.modify(command.id, command.new_price, command.new_qty);
}

lob::CommandResult ApplyPooled(lob::PooledOrderBook& book, const Command& command) {
  if (command.kind == Kind::Add) {
    return book.add(command.id, command.side, command.price, command.qty, command.tif);
  }
  if (command.kind == Kind::Cancel) {
    return book.cancel(command.id);
  }
  return book.modify(command.id, command.new_price, command.new_qty);
}

bool QueriesMatch(const lob::OrderBook& oracle, const lob::PooledOrderBook& pooled,
                  const std::unordered_set<lob::OrderId>& used) {
  if (!SameQuote(oracle.best_bid(), pooled.best_bid()) ||
      !SameQuote(oracle.best_ask(), pooled.best_ask()) || oracle.spread() != pooled.spread() ||
      oracle.total_resting_orders() != pooled.total_resting_orders() ||
      oracle.bid_level_count() != pooled.bid_level_count() ||
      oracle.ask_level_count() != pooled.ask_level_count() ||
      !SameDepth(oracle.depth(lob::Side::Buy, 21), pooled.depth(lob::Side::Buy, 21)) ||
      !SameDepth(oracle.depth(lob::Side::Sell, 21), pooled.depth(lob::Side::Sell, 21))) {
    return false;
  }
  for (lob::OrderId id : used) {
    if (!SameDetail(oracle.find_order(id), pooled.find_order(id))) {
      return false;
    }
  }
  return true;
}

bool HasReject(const lob::CommandResult& result, lob::RejectReason reason) {
  if (result.events.size() != 1) {
    return false;
  }
  const auto* rejected = std::get_if<lob::Rejected>(&result.events.front());
  return rejected != nullptr && rejected->reason == reason;
}

struct RunStats {
  bool saw_zero_qty{false};
  bool saw_bad_price{false};
  bool saw_unknown{false};
  bool saw_capacity_or_window{false};
  bool only_shared_commands{true};
  bool positive_price_outside{false};
};

bool RunSeed(std::uint64_t seed, const std::vector<Command>& commands, RunStats& stats,
             bool force_mismatch) {
  std::optional<lob::PooledOrderBook> created = lob::PooledOrderBook::create(
      64, 128, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  if (!created.has_value()) {
    std::cout << FormatSequence(seed, commands) << "\n";
    return false;
  }
  lob::PooledOrderBook pooled = std::move(*created);
  lob::OrderBook oracle;
  std::unordered_set<lob::OrderId> used;
  for (std::size_t i = 0; i < commands.size(); ++i) {
    const Command& command = commands[i];
    if (command.kind != Kind::Add && command.kind != Kind::Cancel && command.kind != Kind::Modify) {
      stats.only_shared_commands = false;
    }
    if (command.kind == Kind::Add && command.price > 0 &&
        (command.price < 90 || command.price > 110)) {
      stats.positive_price_outside = true;
    }
    if (command.kind == Kind::Modify && command.new_price > 0 &&
        (command.new_price < 90 || command.new_price > 110)) {
      stats.positive_price_outside = true;
    }
    lob::CommandResult oracle_result = ApplyOracle(oracle, command);
    lob::CommandResult pooled_result = ApplyPooled(pooled, command);
    if (force_mismatch && i == 0) {
      pooled_result.sequence += 1;
    }
    used.insert(command.id);
    if (command.kind == Kind::Add && command.qty == 0 &&
        HasReject(oracle_result, lob::RejectReason::InvalidQuantity) &&
        HasReject(pooled_result, lob::RejectReason::InvalidQuantity)) {
      stats.saw_zero_qty = true;
    }
    if (command.kind == Kind::Add && command.price <= 0 &&
        HasReject(oracle_result, lob::RejectReason::InvalidPrice) &&
        HasReject(pooled_result, lob::RejectReason::InvalidPrice)) {
      stats.saw_bad_price = true;
    }
    if ((command.kind == Kind::Cancel || command.kind == Kind::Modify) && command.id >= 1000 &&
        HasReject(oracle_result, lob::RejectReason::UnknownOrderId) &&
        HasReject(pooled_result, lob::RejectReason::UnknownOrderId)) {
      stats.saw_unknown = true;
    }
    if (HasReject(pooled_result, lob::RejectReason::CapacityExhausted) ||
        HasReject(pooled_result, lob::RejectReason::PriceOutsideWindow) ||
        HasReject(oracle_result, lob::RejectReason::CapacityExhausted) ||
        HasReject(oracle_result, lob::RejectReason::PriceOutsideWindow)) {
      stats.saw_capacity_or_window = true;
    }
    if (i == 0 && (oracle_result.sequence != 1 || pooled_result.sequence != 1) && !force_mismatch) {
      std::cout << FormatSequence(seed, commands) << "\n";
      return false;
    }
    if (!SameResult(oracle_result, pooled_result) || !QueriesMatch(oracle, pooled, used)) {
      std::cout << FormatSequence(seed, commands) << "\n";
      return false;
    }
  }
  return true;
}

bool operator==(const Command& left, const Command& right) {
  return left.kind == right.kind && left.id == right.id && left.side == right.side &&
         left.price == right.price && left.qty == right.qty && left.tif == right.tif &&
         left.new_price == right.new_price && left.new_qty == right.new_qty;
}

TEST(E5St1Fuzz, SeedsMatchOracleAndQueries) {
  EXPECT_EQ(Generate(7), Generate(7));
  RunStats stats;
  for (std::uint64_t seed = 1; seed <= 32; ++seed) {
    const std::vector<Command> commands = Generate(seed);
    ASSERT_EQ(commands.size(), 64u);
    ASSERT_TRUE(RunSeed(seed, commands, stats, false)) << "seed " << seed;
  }
  EXPECT_TRUE(stats.saw_zero_qty);
  EXPECT_TRUE(stats.saw_bad_price);
  EXPECT_TRUE(stats.saw_unknown);
  EXPECT_FALSE(stats.saw_capacity_or_window);
  EXPECT_TRUE(stats.only_shared_commands);
  EXPECT_FALSE(stats.positive_price_outside);
}

TEST(E5St1Fuzz, ForcedDisagreementPrintsSeedAndCommands) {
  const std::vector<Command> commands = Generate(1);
  RunStats stats;
  testing::internal::CaptureStdout();
  const bool matched = RunSeed(1, commands, stats, true);
  const std::string printed = testing::internal::GetCapturedStdout();
  EXPECT_FALSE(matched);
  EXPECT_NE(printed.find("seed=1"), std::string::npos);
  EXPECT_NE(printed.find(FormatCommand(commands.front())), std::string::npos);
  EXPECT_NE(printed.find(FormatCommand(commands.back())), std::string::npos);
}

}  // namespace
