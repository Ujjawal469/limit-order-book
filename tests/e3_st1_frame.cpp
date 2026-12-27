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

std::vector<std::uint8_t> MakeAdd(char type, std::uint64_t id, char side, std::uint32_t shares,
                                  const std::string& stock, std::uint32_t price) {
  std::vector<std::uint8_t> bytes;
  bytes.push_back(static_cast<std::uint8_t>(type));
  bytes.insert(bytes.end(), 10, 0);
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

std::vector<std::uint8_t> MakeSystem() {
  std::vector<std::uint8_t> bytes(12, 0);
  bytes[0] = 'S';
  return bytes;
}

std::optional<lob::PooledOrderBook> MakeBook() {
  return lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
}

}  // namespace

TEST(E3St1Frame, Ac1EmptyBufferLeavesSequenceOne) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");

  const std::vector<lob::DecodeResult> results = decoder.decode_buffer({});
  EXPECT_TRUE(results.empty());
  EXPECT_EQ(book->total_resting_orders(), 0u);

  const lob::CommandResult next = book->add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_EQ(next.sequence, 1u);
}

TEST(E3St1Frame, Ac2MissingFileIsIoError) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");

  const std::vector<lob::DecodeResult> results = decoder.decode_file("e3_st1_missing_itch.bin");
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::DecodeStatus::Failed);
  ASSERT_TRUE(results[0].reason.has_value());
  EXPECT_EQ(*results[0].reason, lob::DecodeReason::IoError);
  EXPECT_EQ(book->total_resting_orders(), 0u);
  EXPECT_EQ(book->add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc).sequence, 1u);
}

TEST(E3St1Frame, ValidAddIsApplied) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");

  const std::vector<lob::DecodeResult> results =
      decoder.decode_buffer(MakeAdd('A', 1, 'B', 10, "S", 100));
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::DecodeStatus::Applied);
  ASSERT_TRUE(results[0].command.has_value());
  EXPECT_EQ(results[0].command->sequence, 1u);
  ASSERT_EQ(results[0].command->events.size(), 1u);
  const auto* accepted = std::get_if<lob::Accepted>(&results[0].command->events.front());
  ASSERT_NE(accepted, nullptr);
  EXPECT_EQ(accepted->time_in_force, lob::TimeInForce::Gtc);
  const std::optional<lob::PooledOrderBook::OrderDetail> found = book->find_order(1);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->remaining, 10u);
  EXPECT_EQ(found->price, 100);
}

TEST(E3St1Frame, Ac5OtherSymbolIsSkipped) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");

  const std::vector<lob::DecodeResult> results =
      decoder.decode_buffer(MakeAdd('A', 1, 'B', 10, "T", 100));
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::DecodeStatus::Skipped);
  EXPECT_EQ(book->total_resting_orders(), 0u);
  EXPECT_EQ(book->add(2, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc).sequence, 1u);
}

TEST(E3St1Frame, Ac6SystemMessageIsSkipped) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");

  std::vector<std::uint8_t> bytes = MakeSystem();
  const std::vector<std::uint8_t> add = MakeAdd('A', 1, 'B', 10, "S", 100);
  bytes.insert(bytes.end(), add.begin(), add.end());

  const std::vector<lob::DecodeResult> results = decoder.decode_buffer(bytes);
  ASSERT_EQ(results.size(), 2u);
  EXPECT_EQ(results[0].status, lob::DecodeStatus::Skipped);
  EXPECT_EQ(results[1].status, lob::DecodeStatus::Applied);
  ASSERT_TRUE(results[1].command.has_value());
  EXPECT_EQ(results[1].command->sequence, 1u);
}

TEST(E3St1Frame, Ac7TruncatedStopsTheBuffer) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");

  std::vector<std::uint8_t> bytes = MakeAdd('A', 1, 'B', 10, "S", 100);
  bytes.resize(20);

  const std::vector<lob::DecodeResult> results = decoder.decode_buffer(bytes);
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::DecodeStatus::Failed);
  ASSERT_TRUE(results[0].reason.has_value());
  EXPECT_EQ(*results[0].reason, lob::DecodeReason::Truncated);
  EXPECT_EQ(book->total_resting_orders(), 0u);
}

TEST(E3St1Frame, Ac8UnknownTypeStopsTheBuffer) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");

  std::vector<std::uint8_t> bytes{'Z'};
  const std::vector<std::uint8_t> later = MakeAdd('A', 1, 'B', 10, "S", 100);
  bytes.insert(bytes.end(), later.begin(), later.end());

  const std::vector<lob::DecodeResult> results = decoder.decode_buffer(bytes);
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::DecodeStatus::Failed);
  ASSERT_TRUE(results[0].reason.has_value());
  EXPECT_EQ(*results[0].reason, lob::DecodeReason::UnknownType);
  EXPECT_EQ(book->total_resting_orders(), 0u);
}

TEST(E3St1Frame, Ac9InvalidSideContinuesAndAppliesTheNextAdd) {
  std::optional<lob::PooledOrderBook> book = MakeBook();
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");

  std::vector<std::uint8_t> bytes = MakeAdd('A', 1, 'X', 10, "S", 100);
  const std::vector<std::uint8_t> next = MakeAdd('A', 2, 'B', 10, "S", 100);
  bytes.insert(bytes.end(), next.begin(), next.end());

  const std::vector<lob::DecodeResult> results = decoder.decode_buffer(bytes);
  ASSERT_EQ(results.size(), 2u);
  EXPECT_EQ(results[0].status, lob::DecodeStatus::Failed);
  ASSERT_TRUE(results[0].reason.has_value());
  EXPECT_EQ(*results[0].reason, lob::DecodeReason::InvalidSide);
  EXPECT_EQ(results[1].status, lob::DecodeStatus::Applied);
  ASSERT_TRUE(results[1].command.has_value());
  EXPECT_EQ(results[1].command->sequence, 1u);
  EXPECT_FALSE(book->find_order(1).has_value());
  EXPECT_TRUE(book->find_order(2).has_value());
}
