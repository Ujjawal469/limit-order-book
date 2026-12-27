#include "lob/itch_decoder.hpp"
#include "lob/mold_udp64_receiver.hpp"
#include "lob/pooled_order_book.hpp"

#include <arpa/inet.h>
#include <gtest/gtest.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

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

std::vector<std::uint8_t> Ac21Packet() {
  std::vector<std::uint8_t> bytes;
  const std::string session = "SESSION1";
  for (std::size_t i = 0; i < 10; ++i) {
    bytes.push_back(i < session.size() ? static_cast<std::uint8_t>(session[i]) : static_cast<std::uint8_t>(' '));
  }
  AppendU64(bytes, 1);
  AppendU16(bytes, 1);
  const auto message = MakeAdd(1, 'B', 10, 100);
  AppendU16(bytes, static_cast<std::uint16_t>(message.size()));
  bytes.insert(bytes.end(), message.begin(), message.end());
  return bytes;
}

bool SendMulticast(const std::string& group, std::uint16_t port, const std::string& iface,
                   const std::vector<std::uint8_t>& packet) {
  const int fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (fd < 0) {
    return false;
  }
  in_addr iface_address{};
  if (inet_pton(AF_INET, iface.c_str(), &iface_address) != 1) {
    close(fd);
    return false;
  }
  if (setsockopt(fd, IPPROTO_IP, IP_MULTICAST_IF, &iface_address, sizeof(iface_address)) != 0) {
    close(fd);
    return false;
  }
  const int loop = 1;
  if (setsockopt(fd, IPPROTO_IP, IP_MULTICAST_LOOP, &loop, sizeof(loop)) != 0) {
    close(fd);
    return false;
  }
  sockaddr_in destination{};
  destination.sin_family = AF_INET;
  destination.sin_port = htons(port);
  if (inet_pton(AF_INET, group.c_str(), &destination.sin_addr) != 1) {
    close(fd);
    return false;
  }
  const ssize_t sent = sendto(fd, packet.data(), packet.size(), 0, reinterpret_cast<sockaddr*>(&destination),
                              sizeof(destination));
  close(fd);
  return sent == static_cast<ssize_t>(packet.size());
}

}  // namespace

TEST(E3St6Udp, Ac27LiveDatagramUsesThePacketRules) {
  auto live_book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  auto buffer_book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(live_book.has_value());
  ASSERT_TRUE(buffer_book.has_value());
  lob::ItchDecoder live_decoder(*live_book, "S");
  lob::ItchDecoder buffer_decoder(*buffer_book, "S");
  lob::MoldUdp64Receiver live_receiver(live_decoder);
  lob::MoldUdp64Receiver buffer_receiver(buffer_decoder);
  const std::string group = "239.255.42.99";
  const std::uint16_t port = static_cast<std::uint16_t>(35000 + (getpid() % 1000));
  const std::string iface = "127.0.0.1";
  ASSERT_TRUE(live_receiver.bind_multicast(group, port, iface));
  const auto packet = Ac21Packet();
  ASSERT_TRUE(SendMulticast(group, port, iface, packet));
  const auto live_results = live_receiver.receive_datagram();
  const auto buffer_results = buffer_receiver.receive_buffer(packet);
  ASSERT_EQ(live_results.size(), 1u);
  ASSERT_EQ(buffer_results.size(), 1u);
  EXPECT_EQ(live_results[0].status, buffer_results[0].status);
  EXPECT_EQ(live_results[0].status, lob::PacketStatus::Applied);
  ASSERT_EQ(live_results[0].messages.size(), 1u);
  ASSERT_EQ(buffer_results[0].messages.size(), 1u);
  ASSERT_TRUE(live_results[0].messages[0].command.has_value());
  ASSERT_TRUE(buffer_results[0].messages[0].command.has_value());
  EXPECT_EQ(live_results[0].messages[0].command->sequence, buffer_results[0].messages[0].command->sequence);
  EXPECT_EQ(live_results[0].messages[0].command->sequence, 1u);
  ASSERT_TRUE(live_book->find_order(1).has_value());
  ASSERT_TRUE(buffer_book->find_order(1).has_value());
  EXPECT_EQ(live_book->find_order(1)->remaining, buffer_book->find_order(1)->remaining);
  EXPECT_EQ(live_book->find_order(1)->remaining, 10u);
  ASSERT_TRUE(live_receiver.expected_sequence().has_value());
  EXPECT_EQ(*live_receiver.expected_sequence(), 2u);
}
