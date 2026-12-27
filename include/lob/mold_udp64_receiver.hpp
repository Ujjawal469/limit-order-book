#pragma once

#include "lob/itch_decoder.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace lob {

enum class PacketStatus : std::uint8_t { Applied, Skipped, Gap, Failed };

enum class PacketReason : std::uint8_t { IoError, BadPacket };

struct PacketResult {
  PacketStatus status{PacketStatus::Skipped};
  std::optional<PacketReason> reason;
  std::uint64_t sequence{0};
  std::vector<DecodeResult> messages;
};

class MoldUdp64Receiver {
 public:
  explicit MoldUdp64Receiver(ItchDecoder& decoder);
  ~MoldUdp64Receiver();

  MoldUdp64Receiver(const MoldUdp64Receiver&) = delete;
  MoldUdp64Receiver& operator=(const MoldUdp64Receiver&) = delete;

  std::vector<PacketResult> receive_buffer(const std::vector<std::uint8_t>& bytes);
  std::vector<PacketResult> receive_file(const std::string& path);
  bool bind_multicast(const std::string& group, std::uint16_t port, const std::string& iface);
  std::vector<PacketResult> receive_datagram();
  std::optional<std::uint64_t> expected_sequence() const;

 private:
  std::vector<PacketResult> apply_packets(const std::vector<std::uint8_t>& bytes, bool one_packet);
  PacketResult apply_one_packet(std::uint64_t sequence, std::uint16_t count,
                                const std::vector<std::vector<std::uint8_t>>& messages);

  ItchDecoder& decoder_;
  std::optional<std::uint64_t> expected_;
  int socket_fd_{-1};
};

}  // namespace lob
