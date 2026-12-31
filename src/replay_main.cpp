#include "lob/itch_replay.hpp"

#include <cstdint>
#include <iostream>
#include <optional>
#include <string>

namespace {

void PrintQuote(const char* name, const std::optional<lob::PooledOrderBook::Quote>& quote) {
  if (!quote.has_value()) {
    std::cout << name << "=none\n";
    return;
  }
  std::cout << name << "=" << quote->price << "," << quote->total << "," << quote->count << "\n";
}

int PrintReport(const lob::ReplayReport& report) {
  if (report.io_error) {
    std::cout << "IoError\n";
    return 1;
  }
  for (const lob::DecodeResult& result : report.results) {
    if (result.status == lob::DecodeStatus::Applied) {
      std::cout << "Applied\n";
    } else if (result.status == lob::DecodeStatus::Skipped) {
      std::cout << "Skipped\n";
    } else {
      std::cout << "Failed\n";
    }
  }
  PrintQuote("best_bid", report.best_bid);
  PrintQuote("best_ask", report.best_ask);
  for (const auto& order : report.orders) {
    std::cout << "find_order " << order.first;
    if (!order.second.has_value()) {
      std::cout << " none\n";
    } else {
      std::cout << " " << order.second->price << " " << order.second->remaining << "\n";
    }
  }
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  std::string symbol = "S";
  std::optional<std::uint64_t> seed;
  std::optional<std::string> path;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--symbol" && i + 1 < argc) {
      symbol = argv[++i];
    } else if (arg == "--synthetic" && i + 1 < argc) {
      seed = std::stoull(argv[++i]);
    } else if (arg == "--file" && i + 1 < argc) {
      path = argv[++i];
    } else {
      std::cerr << "usage: replay --synthetic SEED | --file PATH [--symbol SYMBOL]\n";
      return 2;
    }
  }
  std::optional<lob::PooledOrderBook> book = lob::MakeReplayBook();
  if (!book.has_value()) {
    return 2;
  }
  if (seed.has_value() == path.has_value()) {
    std::cerr << "usage: replay --synthetic SEED | --file PATH [--symbol SYMBOL]\n";
    return 2;
  }
  if (seed.has_value()) {
    return PrintReport(lob::ReplaySynthetic(*book, symbol, *seed));
  }
  return PrintReport(lob::ReplayFile(*book, symbol, *path));
}
