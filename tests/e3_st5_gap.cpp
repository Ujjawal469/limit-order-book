#include "lob/itch_decoder.hpp"
#include "lob/mold_udp64_receiver.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <variant>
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

std::vector<std::uint8_t> MakeDelete(std::uint64_t id) {
  std::vector<std::uint8_t> bytes;
  bytes.push_back('D');
  bytes.insert(bytes.end(), 10, 0);
  AppendU64(bytes, id);
  return bytes;
}

std::vector<std::uint8_t> MakePacket(const std::string& session, std::uint64_t sequence,
                                     const std::vector<std::vector<std::uint8_t>>& messages) {
  std::vector<std::uint8_t> bytes;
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

std::vector<std::uint8_t> Ac21Packet() {
  return MakePacket("SESSION1", 1, {MakeAdd(1, 'B', 10, 100)});
}

std::vector<std::uint8_t> Ac22Packet() {
  return MakePacket("SESSION1", 3, {MakeAdd(2, 'S', 8, 101)});
}

}  // namespace

TEST(E3St5Gap, Ac20MissingPacketFileIsIoError) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  lob::MoldUdp64Receiver receiver(decoder);
  const auto results = receiver.receive_file("e3_st5_missing_packet.bin");
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::PacketStatus::Failed);
  ASSERT_TRUE(results[0].reason.has_value());
  EXPECT_EQ(*results[0].reason, lob::PacketReason::IoError);
  EXPECT_EQ(book->total_resting_orders(), 0u);
  EXPECT_FALSE(receiver.expected_sequence().has_value());
}

TEST(E3St5Gap, Ac22GapRecordsAndStillAppliesTheLaterPacket) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  lob::MoldUdp64Receiver receiver(decoder);
  ASSERT_EQ(receiver.receive_buffer(Ac21Packet()).size(), 1u);
  const auto results = receiver.receive_buffer(Ac22Packet());
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::PacketStatus::Gap);
  EXPECT_EQ(results[0].sequence, 3u);
  ASSERT_EQ(results[0].messages.size(), 1u);
  EXPECT_EQ(results[0].messages[0].status, lob::DecodeStatus::Applied);
  ASSERT_TRUE(results[0].messages[0].command.has_value());
  EXPECT_EQ(results[0].messages[0].command->sequence, 2u);
  ASSERT_TRUE(book->find_order(2).has_value());
  EXPECT_EQ(book->find_order(2)->remaining, 8u);
  ASSERT_TRUE(receiver.expected_sequence().has_value());
  EXPECT_EQ(*receiver.expected_sequence(), 4u);
}

TEST(E3St5Gap, Ac23DuplicateAndOlderPacketsAreSkipped) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  lob::MoldUdp64Receiver receiver(decoder);
  ASSERT_EQ(receiver.receive_buffer(Ac21Packet()).size(), 1u);
  ASSERT_EQ(receiver.receive_buffer(Ac22Packet()).size(), 1u);
  const auto duplicate = receiver.receive_buffer(Ac22Packet());
  ASSERT_EQ(duplicate.size(), 1u);
  EXPECT_EQ(duplicate[0].status, lob::PacketStatus::Skipped);
  const auto older = receiver.receive_buffer(Ac21Packet());
  ASSERT_EQ(older.size(), 1u);
  EXPECT_EQ(older[0].status, lob::PacketStatus::Skipped);
  EXPECT_EQ(book->total_resting_orders(), 2u);
  ASSERT_TRUE(book->find_order(1).has_value());
  ASSERT_TRUE(book->find_order(2).has_value());
  EXPECT_EQ(book->find_order(1)->remaining, 10u);
  EXPECT_EQ(book->find_order(2)->remaining, 8u);
  ASSERT_TRUE(receiver.expected_sequence().has_value());
  EXPECT_EQ(*receiver.expected_sequence(), 4u);
}

TEST(E3St5Gap, Ac24ShortPacketIsBadPacket) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  lob::MoldUdp64Receiver receiver(decoder);
  ASSERT_EQ(receiver.receive_buffer(Ac21Packet()).size(), 1u);
  const std::vector<std::uint8_t> short_packet(19, 0);
  const auto results = receiver.receive_buffer(short_packet);
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::PacketStatus::Failed);
  ASSERT_TRUE(results[0].reason.has_value());
  EXPECT_EQ(*results[0].reason, lob::PacketReason::BadPacket);
  EXPECT_EQ(book->total_resting_orders(), 1u);
  ASSERT_TRUE(book->find_order(1).has_value());
  EXPECT_EQ(book->find_order(1)->remaining, 10u);
  ASSERT_TRUE(receiver.expected_sequence().has_value());
  EXPECT_EQ(*receiver.expected_sequence(), 2u);
}

TEST(E3St5Gap, Ac25MissingOrderAfterAGapKeepsTheBookReject) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  lob::MoldUdp64Receiver receiver(decoder);
  ASSERT_EQ(receiver.receive_buffer(Ac21Packet()).size(), 1u);
  ASSERT_EQ(receiver.receive_buffer(Ac22Packet()).size(), 1u);
  const auto results = receiver.receive_buffer(MakePacket("SESSION1", 4, {MakeDelete(9)}));
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::PacketStatus::Applied);
  EXPECT_NE(results[0].status, lob::PacketStatus::Gap);
  EXPECT_NE(results[0].status, lob::PacketStatus::Failed);
  ASSERT_FALSE(results[0].reason.has_value());
  ASSERT_EQ(results[0].messages.size(), 1u);
  EXPECT_EQ(results[0].messages[0].status, lob::DecodeStatus::Applied);
  ASSERT_TRUE(results[0].messages[0].command.has_value());
  ASSERT_EQ(results[0].messages[0].command->events.size(), 1u);
  const auto* rejected = std::get_if<lob::Rejected>(&results[0].messages[0].command->events.front());
  ASSERT_NE(rejected, nullptr);
  EXPECT_EQ(rejected->reason, lob::RejectReason::UnknownOrderId);
  EXPECT_EQ(book->total_resting_orders(), 2u);
  ASSERT_TRUE(receiver.expected_sequence().has_value());
  EXPECT_EQ(*receiver.expected_sequence(), 5u);
}
