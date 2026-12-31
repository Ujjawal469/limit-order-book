#include "lob/itch_replay.hpp"

#include <variant>

#include <random>

namespace lob {
namespace {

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

void AppendStock(std::vector<std::uint8_t>& bytes, const std::string& stock) {
  for (std::size_t i = 0; i < 8; ++i) {
    bytes.push_back(i < stock.size() ? static_cast<std::uint8_t>(stock[i])
                                     : static_cast<std::uint8_t>(' '));
  }
}

void AppendHeader(std::vector<std::uint8_t>& bytes, char type) {
  bytes.push_back(static_cast<std::uint8_t>(type));
  bytes.insert(bytes.end(), 10, 0);
}

void AppendAdd(std::vector<std::uint8_t>& bytes, char type, std::uint64_t id, char side,
               std::uint32_t shares, const std::string& stock, std::uint32_t price) {
  AppendHeader(bytes, type);
  AppendU64(bytes, id);
  bytes.push_back(static_cast<std::uint8_t>(side));
  AppendU32(bytes, shares);
  AppendStock(bytes, stock);
  AppendU32(bytes, price);
  if (type == 'F') {
    bytes.insert(bytes.end(), 4, 0);
  }
}

void AppendShares(std::vector<std::uint8_t>& bytes, char type, std::uint64_t id, std::uint32_t shares,
                  std::size_t length) {
  const std::size_t start = bytes.size();
  AppendHeader(bytes, type);
  AppendU64(bytes, id);
  AppendU32(bytes, shares);
  bytes.resize(start + length, 0);
}

void AppendDelete(std::vector<std::uint8_t>& bytes, std::uint64_t id) {
  AppendHeader(bytes, 'D');
  AppendU64(bytes, id);
}

void AppendReplace(std::vector<std::uint8_t>& bytes, std::uint64_t original, std::uint64_t replacement,
                   std::uint32_t shares, std::uint32_t price) {
  AppendHeader(bytes, 'U');
  AppendU64(bytes, original);
  AppendU64(bytes, replacement);
  AppendU32(bytes, shares);
  AppendU32(bytes, price);
}

std::uint32_t PriceFor(std::mt19937_64& rng) {
  return 90 + static_cast<std::uint32_t>(rng() % 21);
}

ReplayReport Finish(PooledOrderBook& book, std::vector<DecodeResult> results) {
  ReplayReport report;
  report.results = std::move(results);
  report.io_error = !report.results.empty() && report.results.front().status == DecodeStatus::Failed &&
                    report.results.front().reason == DecodeReason::IoError;
  report.best_bid = book.best_bid();
  report.best_ask = book.best_ask();
  for (const DecodeResult& result : report.results) {
    if (result.status != DecodeStatus::Applied || !result.command.has_value()) {
      continue;
    }
    for (const Event& event : result.command->events) {
      const auto* accepted = std::get_if<Accepted>(&event);
      if (accepted != nullptr) {
        report.orders.push_back({accepted->order_id, book.find_order(accepted->order_id)});
      }
    }
  }
  return report;
}

}  // namespace

std::optional<PooledOrderBook> MakeReplayBook() {
  return PooledOrderBook::create(64, 128, 90, 110, PooledOrderBook::LadderKind::Direct);
}

std::vector<std::uint8_t> MakeSyntheticStream(std::uint64_t seed, const std::string& symbol) {
  std::mt19937_64 rng(seed);
  std::vector<std::uint8_t> bytes;
  AppendAdd(bytes, 'A', 1, 'B', 5, symbol, 100);
  for (std::uint64_t id = 2; id <= 8; ++id) {
    const char type = (id % 2 == 0) ? 'F' : 'A';
    const char side = (id % 2 == 0) ? 'S' : 'B';
    const std::uint32_t price = (side == 'S') ? 101 + static_cast<std::uint32_t>(id % 3) : PriceFor(rng);
    AppendAdd(bytes, type, id, side, 1 + static_cast<std::uint32_t>(rng() % 4), symbol, price);
  }
  AppendShares(bytes, 'E', 1, 1, 31);
  AppendShares(bytes, 'C', 2, 1, 36);
  AppendShares(bytes, 'X', 3, 1, 23);
  AppendDelete(bytes, 4);
  AppendReplace(bytes, 5, 50, 2, 100);
  for (std::uint64_t id = 9; id <= 27; ++id) {
    const char side = (rng() % 2 == 0) ? 'B' : 'S';
    AppendAdd(bytes, 'A', id, side, 1 + static_cast<std::uint32_t>(rng() % 3), symbol, PriceFor(rng));
  }
  return bytes;
}

ReplayReport ReplaySynthetic(PooledOrderBook& book, const std::string& symbol, std::uint64_t seed) {
  ItchDecoder decoder(book, symbol);
  return Finish(book, decoder.decode_buffer(MakeSyntheticStream(seed, symbol)));
}

ReplayReport ReplayFile(PooledOrderBook& book, const std::string& symbol, const std::string& path) {
  ItchDecoder decoder(book, symbol);
  return Finish(book, decoder.decode_file(path));
}

std::size_t CountMessages(const std::vector<std::uint8_t>& bytes) {
  std::size_t offset = 0;
  std::size_t count = 0;
  while (offset < bytes.size()) {
    const std::uint8_t type = bytes[offset];
    std::size_t length = 0;
    if (type == 'A') {
      length = 36;
    } else if (type == 'F') {
      length = 40;
    } else if (type == 'E') {
      length = 31;
    } else if (type == 'C') {
      length = 36;
    } else if (type == 'X') {
      length = 23;
    } else if (type == 'D') {
      length = 19;
    } else if (type == 'U') {
      length = 35;
    } else {
      break;
    }
    if (bytes.size() - offset < length) {
      break;
    }
    offset += length;
    ++count;
  }
  return count;
}

}  // namespace lob
