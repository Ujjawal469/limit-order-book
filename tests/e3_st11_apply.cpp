#include "lob/itch_pipeline.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <fstream>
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

std::vector<std::uint8_t> MakeAdd(std::uint64_t id, char side, std::uint32_t shares, std::uint32_t price) {
  std::vector<std::uint8_t> bytes;
  bytes.push_back('A');
  bytes.insert(bytes.end(), 10, 0);
  AppendU64(bytes, id);
  bytes.push_back(static_cast<std::uint8_t>(side));
  AppendU32(bytes, shares);
  bytes.push_back('S');
  bytes.insert(bytes.end(), 7, ' ');
  AppendU32(bytes, price);
  return bytes;
}

std::vector<std::uint8_t> MakeExecuted(std::uint64_t id, std::uint32_t shares) {
  std::vector<std::uint8_t> bytes;
  bytes.push_back('E');
  bytes.insert(bytes.end(), 10, 0);
  AppendU64(bytes, id);
  AppendU32(bytes, shares);
  bytes.insert(bytes.end(), 8, 0);
  return bytes;
}

std::vector<std::uint8_t> MakePacket(std::uint64_t sequence,
                                     const std::vector<std::vector<std::uint8_t>>& messages) {
  std::vector<std::uint8_t> bytes;
  const std::string session = "SESSION1";
  for (std::size_t i = 0; i < 10; ++i) {
    bytes.push_back(i < session.size() ? static_cast<std::uint8_t>(session[i]) : static_cast<std::uint8_t>(' '));
  }
  AppendU64(bytes, sequence);
  AppendU16(bytes, static_cast<std::uint16_t>(messages.size()));
  for (const auto& message : messages) {
    AppendU16(bytes, static_cast<std::uint16_t>(message.size()));
    bytes.insert(bytes.end(), message.begin(), message.end());
  }
  return bytes;
}

std::vector<std::uint8_t> Ac45Packet() { return MakePacket(1, {MakeAdd(1, 'B', 10, 100)}); }

bool HasStatus(const std::vector<lob::PacketResult>& results, lob::PacketStatus status) {
  for (const auto& result : results) {
    if (result.status == status) {
      return true;
    }
  }
  return false;
}

}  // namespace

TEST(E3St11Apply, Ac45BufferAddRestsThroughThePipeline) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer(Ac45Packet()));
  pipeline.stop();
  ASSERT_TRUE(book->find_order(1).has_value());
  EXPECT_EQ(book->find_order(1)->remaining, 10u);
}

TEST(E3St11Apply, Ac46FilePacketsMatchBufferPackets) {
  auto file_book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  auto buffer_book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(file_book.has_value());
  ASSERT_TRUE(buffer_book.has_value());
  const auto packet = Ac45Packet();
  const std::string path = "e3_st11_ac46.bin";
  {
    std::ofstream output(path, std::ios::binary);
    output.write(reinterpret_cast<const char*>(packet.data()), static_cast<std::streamsize>(packet.size()));
  }
  lob::ItchPipeline file_pipeline(*file_book, "S", 4, 0, 1);
  lob::ItchPipeline buffer_pipeline(*buffer_book, "S", 4, 0, 1);
  ASSERT_TRUE(file_pipeline.start_file(path));
  ASSERT_TRUE(buffer_pipeline.start_buffer(packet));
  file_pipeline.stop();
  buffer_pipeline.stop();
  ASSERT_TRUE(file_book->find_order(1).has_value());
  ASSERT_TRUE(buffer_book->find_order(1).has_value());
  EXPECT_EQ(file_book->find_order(1)->remaining, buffer_book->find_order(1)->remaining);

  auto missing_book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(missing_book.has_value());
  lob::ItchPipeline missing(*missing_book, "S", 4, 0, 1);
  ASSERT_TRUE(missing.start_file("e3_st11_missing.bin"));
  const auto results = missing.results();
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::PacketStatus::Failed);
  ASSERT_TRUE(results[0].reason.has_value());
  EXPECT_EQ(*results[0].reason, lob::PacketReason::IoError);
  EXPECT_EQ(missing_book->total_resting_orders(), 0u);
}

TEST(E3St11Apply, Ac47GapRecordsAndStillAppliesTheLaterPacket) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  auto bytes = Ac45Packet();
  const auto later = MakePacket(3, {MakeAdd(2, 'B', 10, 101)});
  bytes.insert(bytes.end(), later.begin(), later.end());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer(bytes));
  pipeline.stop();
  EXPECT_TRUE(HasStatus(pipeline.results(), lob::PacketStatus::Gap));
  EXPECT_TRUE(book->find_order(1).has_value());
  EXPECT_TRUE(book->find_order(2).has_value());
}

TEST(E3St11Apply, Ac48ShortPacketIsBadPacket) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer(std::vector<std::uint8_t>(8, 0)));
  pipeline.stop();
  const auto results = pipeline.results();
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::PacketStatus::Failed);
  ASSERT_TRUE(results[0].reason.has_value());
  EXPECT_EQ(*results[0].reason, lob::PacketReason::BadPacket);
  EXPECT_EQ(book->total_resting_orders(), 0u);
}

TEST(E3St11Apply, Ac49ExecuteReducesOnTheMatcher) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  auto bytes = Ac45Packet();
  const auto executed = MakePacket(2, {MakeExecuted(1, 4)});
  bytes.insert(bytes.end(), executed.begin(), executed.end());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer(bytes));
  pipeline.stop();
  ASSERT_TRUE(book->find_order(1).has_value());
  EXPECT_EQ(book->find_order(1)->remaining, 6u);
}

TEST(E3St11Apply, Ac55InvalidSideIsNotApplied) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer(MakePacket(1, {MakeAdd(1, 'X', 10, 100)})));
  pipeline.stop();
  EXPECT_EQ(book->total_resting_orders(), 0u);
  const auto results = pipeline.results();
  ASSERT_EQ(results.size(), 1u);
  ASSERT_EQ(results[0].messages.size(), 1u);
  EXPECT_EQ(results[0].messages[0].status, lob::DecodeStatus::Failed);
  ASSERT_TRUE(results[0].messages[0].reason.has_value());
  EXPECT_EQ(*results[0].messages[0].reason, lob::DecodeReason::InvalidSide);
}

TEST(E3St11Apply, Ac56EmptyBufferLeavesTheBook) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer({}));
  pipeline.stop();
  EXPECT_TRUE(pipeline.results().empty());
  EXPECT_EQ(book->total_resting_orders(), 0u);
}

TEST(E3St11Apply, Ac57FullQueueDropsNothing) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  std::vector<std::uint8_t> bytes;
  for (std::uint64_t id = 1; id <= 4; ++id) {
    const auto packet = MakePacket(id, {MakeAdd(id, 'B', 10, 100)});
    bytes.insert(bytes.end(), packet.begin(), packet.end());
  }
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer(bytes));
  pipeline.stop();
  EXPECT_EQ(book->total_resting_orders(), 4u);
}

TEST(E3St11Apply, Ac58WorkedTrace) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  ASSERT_TRUE(pipeline.start_buffer(Ac45Packet()));
  EXPECT_TRUE(pipeline.ingress_pinned_only(0));
  EXPECT_TRUE(pipeline.matcher_pinned_only(1));
  pipeline.stop();
  ASSERT_TRUE(book->find_order(1).has_value());
  EXPECT_EQ(book->find_order(1)->remaining, 10u);

  auto gap_book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(gap_book.has_value());
  auto bytes = Ac45Packet();
  const auto later = MakePacket(3, {MakeAdd(2, 'B', 10, 101)});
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
  EXPECT_TRUE(bad_pipeline.joined());
}
