#include "lob/itch_pipeline.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace {

void AppendU16(std::vector<std::uint8_t>& bytes, std::uint16_t value) {
  bytes.push_back(static_cast<std::uint8_t>((value >> 8) & 0xff));
  bytes.push_back(static_cast<std::uint8_t>(value & 0xff));
}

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

std::vector<std::uint8_t> MakeAdd(std::uint64_t id, std::uint32_t price) {
  std::vector<std::uint8_t> bytes;
  bytes.push_back('A');
  bytes.insert(bytes.end(), 10, 0);
  AppendU64(bytes, id);
  bytes.push_back('B');
  AppendU32(bytes, 10);
  bytes.push_back('S');
  bytes.insert(bytes.end(), 7, ' ');
  AppendU32(bytes, price);
  return bytes;
}

std::vector<std::uint8_t> MakePacket(std::uint64_t sequence, const std::vector<std::uint8_t>& message) {
  std::vector<std::uint8_t> bytes;
  const std::string session = "SESSION1";
  for (std::size_t i = 0; i < 10; ++i) {
    bytes.push_back(i < session.size() ? static_cast<std::uint8_t>(session[i]) : static_cast<std::uint8_t>(' '));
  }
  AppendU64(bytes, sequence);
  AppendU16(bytes, 1);
  AppendU16(bytes, static_cast<std::uint16_t>(message.size()));
  bytes.insert(bytes.end(), message.begin(), message.end());
  return bytes;
}

bool HasStatus(const std::vector<lob::PacketResult>& results, lob::PacketStatus status) {
  for (const auto& result : results) {
    if (result.status == status) {
      return true;
    }
  }
  return false;
}

}  // namespace

TEST(E3St13Suite, Ac59SuiteRestsACraftedAdd) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer(MakePacket(1, MakeAdd(1, 100))));
  pipeline.stop();
  ASSERT_TRUE(book->find_order(1).has_value());
  EXPECT_EQ(book->find_order(1)->remaining, 10u);
}

TEST(E3St13Suite, Ac60SuiteGapContinues) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  auto bytes = MakePacket(1, MakeAdd(1, 100));
  const auto later = MakePacket(3, MakeAdd(2, 101));
  bytes.insert(bytes.end(), later.begin(), later.end());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer(bytes));
  pipeline.stop();
  EXPECT_TRUE(HasStatus(pipeline.results(), lob::PacketStatus::Gap));
  EXPECT_TRUE(book->find_order(1).has_value());
  EXPECT_TRUE(book->find_order(2).has_value());
}

TEST(E3St13Suite, Ac61SuiteBadPacketLeavesTheBook) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer(std::vector<std::uint8_t>(8, 0)));
  pipeline.stop();
  EXPECT_TRUE(HasStatus(pipeline.results(), lob::PacketStatus::Failed));
  EXPECT_EQ(book->total_resting_orders(), 0u);
}

TEST(E3St13Suite, Ac68WorkedTrace) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer(MakePacket(1, MakeAdd(1, 100))));
  pipeline.stop();
  ASSERT_TRUE(book->find_order(1).has_value());
  EXPECT_EQ(book->find_order(1)->remaining, 10u);

  auto gap_book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(gap_book.has_value());
  auto bytes = MakePacket(1, MakeAdd(1, 100));
  const auto later = MakePacket(3, MakeAdd(2, 101));
  bytes.insert(bytes.end(), later.begin(), later.end());
  lob::ItchPipeline gap_pipeline(*gap_book, "S", 4, 0, 1);
  ASSERT_TRUE(gap_pipeline.start_buffer(bytes));
  gap_pipeline.stop();
  EXPECT_TRUE(HasStatus(gap_pipeline.results(), lob::PacketStatus::Gap));
  EXPECT_TRUE(gap_book->find_order(2).has_value());

  auto bad_book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(bad_book.has_value());
  lob::ItchPipeline bad_pipeline(*bad_book, "S", 4, 0, 1);
  ASSERT_TRUE(bad_pipeline.start_buffer(std::vector<std::uint8_t>(8, 0)));
  bad_pipeline.stop();
  EXPECT_TRUE(HasStatus(bad_pipeline.results(), lob::PacketStatus::Failed));
  EXPECT_EQ(bad_book->total_resting_orders(), 0u);
}
