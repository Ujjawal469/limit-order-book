#include "lob/itch_decoder.hpp"
#include "lob/mold_udp64_receiver.hpp"
#include "lob/pooled_order_book.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <fstream>
#include <optional>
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

}  // namespace

TEST(E3St4Mold, Ac19EmptyPacketBufferLeavesTheBook) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  lob::MoldUdp64Receiver receiver(decoder);
  const auto results = receiver.receive_buffer({});
  EXPECT_TRUE(results.empty());
  EXPECT_EQ(book->total_resting_orders(), 0u);
  EXPECT_FALSE(receiver.expected_sequence().has_value());
  const auto added = book->add(1, lob::Side::Buy, 100, 10, lob::TimeInForce::Gtc);
  EXPECT_EQ(added.sequence, 1u);
}

TEST(E3St4Mold, Ac21FirstPacketAppliesItsItchMessage) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  lob::MoldUdp64Receiver receiver(decoder);
  const auto results = receiver.receive_buffer(Ac21Packet());
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::PacketStatus::Applied);
  ASSERT_EQ(results[0].messages.size(), 1u);
  EXPECT_EQ(results[0].messages[0].status, lob::DecodeStatus::Applied);
  ASSERT_TRUE(results[0].messages[0].command.has_value());
  EXPECT_EQ(results[0].messages[0].command->sequence, 1u);
  ASSERT_TRUE(book->find_order(1).has_value());
  EXPECT_EQ(book->find_order(1)->remaining, 10u);
  ASSERT_TRUE(receiver.expected_sequence().has_value());
  EXPECT_EQ(*receiver.expected_sequence(), 2u);
}

TEST(E3St4Mold, Ac26FilePacketsMatchBufferPackets) {
  const auto packet = Ac21Packet();
  const std::string path = "e3_st4_ac26.bin";
  {
    std::ofstream output(path, std::ios::binary);
    output.write(reinterpret_cast<const char*>(packet.data()), static_cast<std::streamsize>(packet.size()));
  }
  auto file_book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  auto buffer_book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(file_book.has_value());
  ASSERT_TRUE(buffer_book.has_value());
  lob::ItchDecoder file_decoder(*file_book, "S");
  lob::ItchDecoder buffer_decoder(*buffer_book, "S");
  lob::MoldUdp64Receiver file_receiver(file_decoder);
  lob::MoldUdp64Receiver buffer_receiver(buffer_decoder);
  const auto file_results = file_receiver.receive_file(path);
  const auto buffer_results = buffer_receiver.receive_buffer(packet);
  ASSERT_EQ(file_results.size(), 1u);
  ASSERT_EQ(buffer_results.size(), 1u);
  EXPECT_EQ(file_results[0].status, buffer_results[0].status);
  ASSERT_EQ(file_results[0].messages.size(), 1u);
  ASSERT_EQ(buffer_results[0].messages.size(), 1u);
  ASSERT_TRUE(file_results[0].messages[0].command.has_value());
  ASSERT_TRUE(buffer_results[0].messages[0].command.has_value());
  EXPECT_EQ(file_results[0].messages[0].command->sequence, buffer_results[0].messages[0].command->sequence);
  ASSERT_TRUE(file_book->find_order(1).has_value());
  ASSERT_TRUE(buffer_book->find_order(1).has_value());
  EXPECT_EQ(file_book->find_order(1)->remaining, buffer_book->find_order(1)->remaining);
  std::remove(path.c_str());
}

TEST(E3St4Mold, Ac30CountZeroLeavesTheBookAndTheExpectedSequence) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  lob::MoldUdp64Receiver receiver(decoder);
  ASSERT_EQ(receiver.receive_buffer(Ac21Packet()).size(), 1u);
  const auto results = receiver.receive_buffer(MakePacket("SESSION1", 2, {}));
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::PacketStatus::Applied);
  EXPECT_TRUE(results[0].messages.empty());
  EXPECT_EQ(book->total_resting_orders(), 1u);
  ASSERT_TRUE(receiver.expected_sequence().has_value());
  EXPECT_EQ(*receiver.expected_sequence(), 2u);
}

TEST(E3St4Mold, Ac31DifferentSessionIsStillAppliedBySequence) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchDecoder decoder(*book, "S");
  lob::MoldUdp64Receiver receiver(decoder);
  ASSERT_EQ(receiver.receive_buffer(Ac21Packet()).size(), 1u);
  const auto results = receiver.receive_buffer(MakePacket("SESSION2", 2, {MakeAdd(2, 'S', 8, 101)}));
  ASSERT_EQ(results.size(), 1u);
  EXPECT_EQ(results[0].status, lob::PacketStatus::Applied);
  EXPECT_NE(results[0].status, lob::PacketStatus::Skipped);
  ASSERT_FALSE(results[0].reason.has_value());
  ASSERT_TRUE(book->find_order(2).has_value());
  EXPECT_EQ(book->find_order(2)->remaining, 8u);
  ASSERT_TRUE(receiver.expected_sequence().has_value());
  EXPECT_EQ(*receiver.expected_sequence(), 3u);
}
