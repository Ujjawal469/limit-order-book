#pragma once

#include "lob/pooled_order_book.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace lob {

enum class DecodeStatus : std::uint8_t { Skipped, Failed, Applied };

enum class DecodeReason : std::uint8_t { Truncated, UnknownType, InvalidSide, IoError };

struct DecodeResult {
  DecodeStatus status{DecodeStatus::Skipped};
  std::optional<DecodeReason> reason;
  std::optional<CommandResult> command;
};

class ItchDecoder {
 public:
  ItchDecoder(PooledOrderBook& book, std::string symbol);

  std::vector<DecodeResult> decode_buffer(const std::vector<std::uint8_t>& bytes);
  std::vector<DecodeResult> decode_file(const std::string& path);

 private:
  PooledOrderBook& book_;
  std::string symbol_;
};

}  // namespace lob
