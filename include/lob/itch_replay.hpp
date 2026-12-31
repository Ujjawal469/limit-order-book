#pragma once

#include "lob/itch_decoder.hpp"
#include "lob/pooled_order_book.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace lob {

struct ReplayReport {
  std::vector<DecodeResult> results;
  std::optional<PooledOrderBook::Quote> best_bid;
  std::optional<PooledOrderBook::Quote> best_ask;
  std::vector<std::pair<OrderId, std::optional<PooledOrderBook::OrderDetail>>> orders;
  bool io_error{false};
};

std::optional<PooledOrderBook> MakeReplayBook();
std::vector<std::uint8_t> MakeSyntheticStream(std::uint64_t seed, const std::string& symbol);
ReplayReport ReplaySynthetic(PooledOrderBook& book, const std::string& symbol, std::uint64_t seed);
ReplayReport ReplayFile(PooledOrderBook& book, const std::string& symbol, const std::string& path);
std::size_t CountMessages(const std::vector<std::uint8_t>& bytes);

}  // namespace lob
