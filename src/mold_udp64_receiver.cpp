#include "lob/mold_udp64_receiver.hpp"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <cstring>
#include <fstream>
#include <iterator>

namespace lob {
namespace {

std::uint16_t ReadU16(const std::uint8_t* bytes) {
  return static_cast<std::uint16_t>((static_cast<std::uint16_t>(bytes[0]) << 8) | bytes[1]);
}

std::uint64_t ReadU64(const std::uint8_t* bytes) {
  std::uint64_t value = 0;
  for (int i = 0; i < 8; ++i) {
    value = (value << 8) | bytes[i];
  }
  return value;
}

PacketResult Failed(PacketReason reason, std::uint64_t sequence) {
  PacketResult result;
  result.status = PacketStatus::Failed;
  result.reason = reason;
  result.sequence = sequence;
  return result;
}

bool ResolveInterface(const std::string& iface, in_addr& address) {
  if (inet_pton(AF_INET, iface.c_str(), &address) == 1) {
    return true;
  }
  ifaddrs* list = nullptr;
  if (getifaddrs(&list) != 0) {
    return false;
  }
  bool found = false;
  for (ifaddrs* entry = list; entry != nullptr; entry = entry->ifa_next) {
    if (entry->ifa_addr == nullptr || entry->ifa_addr->sa_family != AF_INET) {
      continue;
    }
    if (iface == entry->ifa_name) {
      address = reinterpret_cast<sockaddr_in*>(entry->ifa_addr)->sin_addr;
      found = true;
      break;
    }
  }
  freeifaddrs(list);
  return found;
}

}  // namespace

MoldUdp64Receiver::MoldUdp64Receiver(ItchDecoder& decoder) : decoder_(decoder) {}

MoldUdp64Receiver::~MoldUdp64Receiver() {
  if (socket_fd_ >= 0) {
    close(socket_fd_);
  }
}

std::optional<std::uint64_t> MoldUdp64Receiver::expected_sequence() const { return expected_; }

std::vector<PacketResult> MoldUdp64Receiver::receive_file(const std::string& path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    return {Failed(PacketReason::IoError, 0)};
  }
  const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)),
                                       std::istreambuf_iterator<char>());
  if (!input && !input.eof()) {
    return {Failed(PacketReason::IoError, 0)};
  }
  return receive_buffer(bytes);
}

PacketResult MoldUdp64Receiver::apply_one_packet(std::uint64_t sequence, std::uint16_t count,
                                                 const std::vector<std::vector<std::uint8_t>>& messages) {
  if (expected_.has_value() && sequence < *expected_) {
    PacketResult skipped;
    skipped.status = PacketStatus::Skipped;
    skipped.sequence = sequence;
    return skipped;
  }
  PacketResult result;
  result.sequence = sequence;
  if (expected_.has_value() && sequence > *expected_) {
    result.status = PacketStatus::Gap;
  } else {
    result.status = PacketStatus::Applied;
  }
  for (const auto& message : messages) {
    const std::vector<DecodeResult> decoded = decoder_.decode_buffer(message);
    result.messages.insert(result.messages.end(), decoded.begin(), decoded.end());
  }
  expected_ = sequence + count;
  return result;
}

std::vector<PacketResult> MoldUdp64Receiver::apply_packets(const std::vector<std::uint8_t>& bytes,
                                                          bool one_packet) {
  std::vector<PacketResult> results;
  if (bytes.empty()) {
    return results;
  }
  std::size_t offset = 0;
  while (offset < bytes.size()) {
    if (bytes.size() - offset < 20) {
      results.push_back(Failed(PacketReason::BadPacket, 0));
      break;
    }
    const std::uint8_t* packet = bytes.data() + offset;
    const std::uint64_t sequence = ReadU64(packet + 10);
    const std::uint16_t count = ReadU16(packet + 18);
    std::size_t cursor = offset + 20;
    std::vector<std::vector<std::uint8_t>> messages;
    bool bad = false;
    for (std::uint16_t i = 0; i < count; ++i) {
      if (bytes.size() - cursor < 2) {
        bad = true;
        break;
      }
      const std::uint16_t length = ReadU16(bytes.data() + cursor);
      cursor += 2;
      if (bytes.size() - cursor < length) {
        bad = true;
        break;
      }
      messages.emplace_back(bytes.begin() + static_cast<std::ptrdiff_t>(cursor),
                            bytes.begin() + static_cast<std::ptrdiff_t>(cursor + length));
      cursor += length;
    }
    if (bad) {
      results.push_back(Failed(PacketReason::BadPacket, sequence));
      break;
    }
    if (one_packet && cursor != bytes.size()) {
      results.push_back(Failed(PacketReason::BadPacket, sequence));
      break;
    }
    results.push_back(apply_one_packet(sequence, count, messages));
    offset = cursor;
    if (one_packet) {
      break;
    }
  }
  return results;
}

std::vector<PacketResult> MoldUdp64Receiver::receive_buffer(const std::vector<std::uint8_t>& bytes) {
  return apply_packets(bytes, false);
}

bool MoldUdp64Receiver::bind_multicast(const std::string& group, std::uint16_t port, const std::string& iface) {
  if (socket_fd_ >= 0) {
    close(socket_fd_);
    socket_fd_ = -1;
  }
  in_addr group_address{};
  in_addr iface_address{};
  if (inet_pton(AF_INET, group.c_str(), &group_address) != 1) {
    return false;
  }
  if (!ResolveInterface(iface, iface_address)) {
    return false;
  }
  socket_fd_ = socket(AF_INET, SOCK_DGRAM, 0);
  if (socket_fd_ < 0) {
    return false;
  }
  const int reuse = 1;
  if (setsockopt(socket_fd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) != 0) {
    close(socket_fd_);
    socket_fd_ = -1;
    return false;
  }
  sockaddr_in bind_address{};
  bind_address.sin_family = AF_INET;
  bind_address.sin_port = htons(port);
  bind_address.sin_addr.s_addr = htonl(INADDR_ANY);
  if (bind(socket_fd_, reinterpret_cast<sockaddr*>(&bind_address), sizeof(bind_address)) != 0) {
    close(socket_fd_);
    socket_fd_ = -1;
    return false;
  }
  ip_mreq membership{};
  membership.imr_multiaddr = group_address;
  membership.imr_interface = iface_address;
  if (setsockopt(socket_fd_, IPPROTO_IP, IP_ADD_MEMBERSHIP, &membership, sizeof(membership)) != 0) {
    close(socket_fd_);
    socket_fd_ = -1;
    return false;
  }
  timeval timeout{};
  timeout.tv_sec = 2;
  timeout.tv_usec = 0;
  if (setsockopt(socket_fd_, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0) {
    close(socket_fd_);
    socket_fd_ = -1;
    return false;
  }
  return true;
}

std::vector<PacketResult> MoldUdp64Receiver::receive_datagram() {
  if (socket_fd_ < 0) {
    return {Failed(PacketReason::IoError, 0)};
  }
  std::vector<std::uint8_t> bytes(65536);
  const ssize_t received = recvfrom(socket_fd_, bytes.data(), bytes.size(), 0, nullptr, nullptr);
  if (received < 0) {
    return {Failed(PacketReason::IoError, 0)};
  }
  bytes.resize(static_cast<std::size_t>(received));
  return apply_packets(bytes, true);
}

}  // namespace lob
