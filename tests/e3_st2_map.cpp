#include "lob/itch_decoder.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace {

void AppendU32(std::vector<std::uint8_t>& bytes, std::uint32_t value) {
  bytes.push_back(static_cast<std::uint8_t>((value >> 24) & 0xff));
  bytes.push_back(static_cast<std::uint8_t>((value >> 16) & 0xff));
  bytes.push_back(static_cast<std::uint8_t>((value >> 8) & 0xff));
  bytes.push_back(static_cast<std::uint8_t>(value & 0xff));
}

void AppendU64(std::vector<std::uint8_t>& bytes, std::uint64_t value) {
  AppendU32(bytes, static_cast<std::uint32_t>(value >> 32));
  AppendU32(bytes, static_cast<std::uint32_t>(value & 0xffffffffu));
}

void AppendStock(std::vector<std::uint8_t>& bytes, const std::string& stock) {
  for (std::size_t i = 0; i < 8; ++i) {
    bytes.push_back(i < stock.size() ? static_cast<std::uint8_t>(stock[i]) : static_cast<std::uint8_t>(' '));
  }
}

void AppendHeader(std::vector<std::uint8_t>& bytes, char type) {
  bytes.push_back(static_cast<std::uint8_t>(type));
  bytes.insert(bytes.end(), 10, 0);
}

std::vector<std::uint8_t> MakeAdd(char type, std::uint64_t id, char side, std::uint32_t shares,
                                  const std::string& stock, std::uint32_t price) {
  std::vector<std::uint8_t> bytes;
  AppendHeader(bytes, type);
  AppendU64(bytes, id);
  bytes.push_back(static_cast<std::uint8_t>(side));
  AppendU32(bytes, shares);
  AppendStock(bytes, stock);
  AppendU32(bytes, price);
  if (type == 'F') {
    bytes.insert(bytes.end(), 4, 0);
  }
  return bytes;
}

std::vector<std::uint8_t> MakeShares(char type, std::uint64_t id, std::uint32_t shares, std::size_t length) {
  std::vector<std::uint8_t> bytes;
  AppendHeader(bytes, type);
  AppendU64(bytes, id);
  AppendU32(bytes, shares);
  bytes.resize(length, 0);
  return bytes;
}

std::vector<std::uint8_t> MakeDelete(std::uint64_t id) {
  std::vector<std::uint8_t> bytes;
  AppendHeader(bytes, 'D');
  AppendU64(bytes, id);
  return bytes;
}

std::vector<std::uint8_t> MakeReplace(std::uint64_t original, std::uint64_t replacement, std::uint32_t shares,
                                      std::uint32_t price) {
  std::vector<std::uint8_t> bytes;
  AppendHeader(bytes, 'U');
  AppendU64(bytes, original);
  AppendU64(bytes, replacement);
  AppendU32(bytes, shares);
  AppendU32(bytes, price);
  return bytes;
}

std::vector<std::uint8_t> MakeSystem() {
  std::vector<std::uint8_t> bytes(12, 0);
  bytes[0] = 'S';
  return bytes;
}

std::optional<lob::PooledOrderBook> MakeBook() {
  return lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
}

const lob::CommandResult& AppliedCommand(const lob::DecodeResult& result) {
  EXPECT_EQ(result.status, lob::DecodeStatus::Applied);
  EXPECT_TRUE(result.command.has_value());
  return *result.command;
}

}  // namespace

TEST(E3St2Map, Ac3AddARestsAsGtc) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");

  const std::vector<lob::DecodeResult> results =
      decoder.decode_buffer(MakeAdd('A', 1, 'B', 10, "S", 100));
  ASSERT_EQ(results.size(), 1u);
  const lob::CommandResult& command = AppliedCommand(results[0]);
  EXPECT_EQ(command.sequence, 1u);
  ASSERT_EQ(command.events.size(), 1u);
  const auto* accepted = std::get_if<lob::Accepted>(&command.events.front());
  ASSERT_NE(accepted, nullptr);
  EXPECT_EQ(accepted->time_in_force, lob::TimeInForce::Gtc);
  const std::optional<lob::PooledOrderBook::OrderDetail> found = book->find_order(1);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->remaining, 10u);
  EXPECT_EQ(found->price, 100);
}

TEST(E3St2Map, Ac4AddFRestsTheSell) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  ASSERT_EQ(decoder.decode_buffer(MakeAdd('A', 1, 'B', 10, "S", 100)).size(), 1u);

  const std::vector<lob::DecodeResult> results =
      decoder.decode_buffer(MakeAdd('F', 2, 'S', 8, "S", 101));
  ASSERT_EQ(results.size(), 1u);
  const lob::CommandResult& command = AppliedCommand(results[0]);
  EXPECT_EQ(command.sequence, 2u);
  const std::optional<lob::PooledOrderBook::OrderDetail> found = book->find_order(2);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->side, lob::Side::Sell);
  EXPECT_EQ(found->remaining, 8u);
  EXPECT_EQ(found->price, 101);
  EXPECT_EQ(book->best_bid()->price, 100);
  EXPECT_EQ(book->best_ask()->price, 101);
}

TEST(E3St2Map, Ac10PartialCancelKeepsPlace) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  ASSERT_EQ(decoder.decode_buffer(MakeAdd('A', 1, 'B', 10, "S", 100)).size(), 1u);

  const std::vector<lob::DecodeResult> results = decoder.decode_buffer(MakeShares('X', 1, 4, 23));
  ASSERT_EQ(results.size(), 1u);
  const lob::CommandResult& command = AppliedCommand(results[0]);
  EXPECT_EQ(command.sequence, 2u);
  ASSERT_FALSE(command.events.empty());
  const auto* modified = std::get_if<lob::Modified>(&command.events.front());
  ASSERT_NE(modified, nullptr);
  EXPECT_EQ(modified->new_qty, 6u);
  EXPECT_TRUE(modified->priority_preserved);
  const std::optional<lob::PooledOrderBook::OrderDetail> found = book->find_order(1);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->remaining, 6u);
  EXPECT_EQ(found->price, 100);
}

TEST(E3St2Map, Ac11FullExecutionCancels) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  ASSERT_EQ(decoder.decode_buffer(MakeAdd('A', 1, 'B', 10, "S", 100)).size(), 1u);
  ASSERT_EQ(decoder.decode_buffer(MakeShares('X', 1, 4, 23)).size(), 1u);

  const std::vector<lob::DecodeResult> results = decoder.decode_buffer(MakeShares('E', 1, 6, 31));
  ASSERT_EQ(results.size(), 1u);
  const lob::CommandResult& command = AppliedCommand(results[0]);
  EXPECT_EQ(command.sequence, 3u);
  EXPECT_FALSE(book->find_order(1).has_value());
}

TEST(E3St2Map, ExecutedCReducesRemaining) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  ASSERT_EQ(decoder.decode_buffer(MakeAdd('A', 1, 'B', 10, "S", 100)).size(), 1u);

  std::vector<std::uint8_t> message = MakeShares('C', 1, 4, 36);
  const std::vector<lob::DecodeResult> results = decoder.decode_buffer(message);
  ASSERT_EQ(results.size(), 1u);
  AppliedCommand(results[0]);
  const std::optional<lob::PooledOrderBook::OrderDetail> found = book->find_order(1);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->remaining, 6u);
  EXPECT_EQ(found->price, 100);
}

TEST(E3St2Map, Ac12ReplaceModifiesTheOriginalId) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  ASSERT_EQ(decoder.decode_buffer(MakeAdd('F', 2, 'S', 8, "S", 101)).size(), 1u);

  const std::vector<lob::DecodeResult> results = decoder.decode_buffer(MakeReplace(2, 9, 8, 100));
  ASSERT_EQ(results.size(), 1u);
  AppliedCommand(results[0]);
  EXPECT_FALSE(book->find_order(9).has_value());
  const std::optional<lob::PooledOrderBook::OrderDetail> found = book->find_order(2);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->price, 100);
}

TEST(E3St2Map, Ac13DeleteCancels) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  ASSERT_EQ(decoder.decode_buffer(MakeAdd('A', 1, 'B', 10, "S", 100)).size(), 1u);

  const std::vector<lob::DecodeResult> results = decoder.decode_buffer(MakeDelete(1));
  ASSERT_EQ(results.size(), 1u);
  AppliedCommand(results[0]);
  EXPECT_FALSE(book->find_order(1).has_value());
}

TEST(E3St2Map, Ac15BookRejectIsNotADecoderFailure) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");

  const std::vector<lob::DecodeResult> price = decoder.decode_buffer(MakeAdd('A', 1, 'B', 10, "S", 0));
  ASSERT_EQ(price.size(), 1u);
  const lob::CommandResult& price_command = AppliedCommand(price[0]);
  ASSERT_EQ(price_command.events.size(), 1u);
  const auto* price_reject = std::get_if<lob::Rejected>(&price_command.events.front());
  ASSERT_NE(price_reject, nullptr);
  EXPECT_EQ(price_reject->reason, lob::RejectReason::InvalidPrice);

  const std::vector<lob::DecodeResult> shares = decoder.decode_buffer(MakeAdd('A', 2, 'B', 0, "S", 100));
  ASSERT_EQ(shares.size(), 1u);
  const lob::CommandResult& share_command = AppliedCommand(shares[0]);
  ASSERT_EQ(share_command.events.size(), 1u);
  const auto* share_reject = std::get_if<lob::Rejected>(&share_command.events.front());
  ASSERT_NE(share_reject, nullptr);
  EXPECT_EQ(share_reject->reason, lob::RejectReason::InvalidQuantity);
  EXPECT_EQ(book->total_resting_orders(), 0u);
}

TEST(E3St2Map, Ac14WorkedTrace) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");

  const std::vector<lob::DecodeResult> step1 = decoder.decode_buffer(MakeAdd('A', 1, 'B', 10, "S", 100));
  ASSERT_EQ(step1.size(), 1u);
  EXPECT_EQ(AppliedCommand(step1[0]).sequence, 1u);
  ASSERT_TRUE(book->find_order(1).has_value());

  const std::vector<lob::DecodeResult> step2 = decoder.decode_buffer(MakeAdd('A', 3, 'B', 10, "T", 100));
  ASSERT_EQ(step2.size(), 1u);
  EXPECT_EQ(step2[0].status, lob::DecodeStatus::Skipped);

  const std::vector<lob::DecodeResult> step3 = decoder.decode_buffer(MakeSystem());
  ASSERT_EQ(step3.size(), 1u);
  EXPECT_EQ(step3[0].status, lob::DecodeStatus::Skipped);

  std::vector<std::uint8_t> truncated = MakeAdd('A', 4, 'B', 10, "S", 100);
  truncated.resize(20);
  const std::vector<lob::DecodeResult> step4 = decoder.decode_buffer(truncated);
  ASSERT_EQ(step4.size(), 1u);
  EXPECT_EQ(step4[0].status, lob::DecodeStatus::Failed);
  ASSERT_TRUE(step4[0].reason.has_value());
  EXPECT_EQ(*step4[0].reason, lob::DecodeReason::Truncated);
  ASSERT_TRUE(book->find_order(1).has_value());

  const std::vector<lob::DecodeResult> step5 = decoder.decode_buffer(MakeAdd('F', 2, 'S', 8, "S", 101));
  ASSERT_EQ(step5.size(), 1u);
  EXPECT_EQ(AppliedCommand(step5[0]).sequence, 2u);

  const std::vector<lob::DecodeResult> step6 = decoder.decode_buffer(MakeShares('X', 1, 4, 23));
  ASSERT_EQ(step6.size(), 1u);
  EXPECT_EQ(AppliedCommand(step6[0]).sequence, 3u);
  ASSERT_TRUE(book->find_order(1).has_value());
  EXPECT_EQ(book->find_order(1)->remaining, 6u);

  const std::vector<lob::DecodeResult> step7 = decoder.decode_buffer(MakeShares('E', 1, 6, 31));
  ASSERT_EQ(step7.size(), 1u);
  EXPECT_EQ(AppliedCommand(step7[0]).sequence, 4u);
  EXPECT_FALSE(book->find_order(1).has_value());

  const std::vector<lob::DecodeResult> step8 = decoder.decode_buffer(MakeReplace(2, 9, 8, 100));
  ASSERT_EQ(step8.size(), 1u);
  EXPECT_EQ(AppliedCommand(step8[0]).sequence, 5u);
  EXPECT_FALSE(book->find_order(9).has_value());

  ASSERT_TRUE(book->find_order(2).has_value());
  const std::vector<lob::DecodeResult> step9 = decoder.decode_buffer(MakeDelete(2));
  ASSERT_EQ(step9.size(), 1u);
  EXPECT_EQ(AppliedCommand(step9[0]).sequence, 6u);
  EXPECT_FALSE(book->find_order(2).has_value());

  const std::vector<lob::DecodeResult> step10 = decoder.decode_buffer(MakeAdd('A', 5, 'B', 10, "S", 80));
  ASSERT_EQ(step10.size(), 1u);
  const lob::CommandResult& outside = AppliedCommand(step10[0]);
  ASSERT_EQ(outside.events.size(), 1u);
  const auto* rejected = std::get_if<lob::Rejected>(&outside.events.front());
  ASSERT_NE(rejected, nullptr);
  EXPECT_EQ(rejected->reason, lob::RejectReason::PriceOutsideWindow);
  EXPECT_EQ(book->total_resting_orders(), 0u);
}
