#include "lob/itch_pipeline.hpp"
#include "lob/pooled_order_book.hpp"

#include <arpa/inet.h>
#include <gtest/gtest.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <cstdint>
#include <string>
#include <thread>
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

std::vector<std::uint8_t> Ac45Packet() {
  std::vector<std::uint8_t> message;
  message.push_back('A');
  message.insert(message.end(), 10, 0);
  AppendU64(message, 1);
  message.push_back('B');
  AppendU32(message, 10);
  message.push_back('S');
  message.insert(message.end(), 7, ' ');
  AppendU32(message, 100);

  std::vector<std::uint8_t> bytes;
  const std::string session = "SESSION1";
  for (std::size_t i = 0; i < 10; ++i) {
    bytes.push_back(i < session.size() ? static_cast<std::uint8_t>(session[i]) : static_cast<std::uint8_t>(' '));
  }
  AppendU64(bytes, 1);
  AppendU16(bytes, 1);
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

TEST(E3St12Live, Ac52LiveDatagramUsesThePipelineRules) {
  auto book = lob::PooledOrderBook::create(4, 5, 90, 110, lob::PooledOrderBook::LadderKind::Direct);
  ASSERT_TRUE(book.has_value());
  lob::ItchPipeline pipeline(*book, "S", 4, 0, 1);
  const std::string group = "239.255.42.99";
  const std::uint16_t port = static_cast<std::uint16_t>(36000 + (getpid() % 1000));
  const std::string iface = "127.0.0.1";
  ASSERT_TRUE(pipeline.bind_multicast(group, port, iface));
  ASSERT_TRUE(pipeline.start_live());
  ASSERT_TRUE(SendMulticast(group, port, iface, Ac45Packet()));
  bool saw_result = false;
  for (int i = 0; i < 30; ++i) {
    if (!pipeline.results().empty()) {
      saw_result = true;
      break;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
  pipeline.stop();
  EXPECT_TRUE(saw_result);
  ASSERT_TRUE(book->find_order(1).has_value());
  EXPECT_EQ(book->find_order(1)->remaining, 10u);
}
