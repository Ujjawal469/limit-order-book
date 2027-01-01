#include "lob/itch_decoder.hpp"
#include "lob/order_book.hpp"
#include "lob/pooled_order_book.hpp"

#include <benchmark/benchmark.h>

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace {

constexpr lob::Price kPrice = 100;
constexpr lob::Quantity kQty = 1;

bool Rejected(const lob::CommandResult& result) {
  for (const lob::Event& event : result.events) {
    if (std::holds_alternative<lob::Rejected>(event)) {
      return true;
    }
  }
  return false;
}

std::optional<lob::PooledOrderBook> MakeSmall(lob::PooledOrderBook::LadderKind kind) {
  return lob::PooledOrderBook::create(64, 128, 90, 110, kind);
}

std::optional<lob::PooledOrderBook> MakeLarge(lob::PooledOrderBook::LadderKind kind) {
  return lob::PooledOrderBook::create(8192, 16384, 1, 1000, kind);
}

void WriteU32(std::vector<std::uint8_t>& bytes, std::size_t offset, std::uint32_t value) {
  bytes[offset] = static_cast<std::uint8_t>(value >> 24);
  bytes[offset + 1] = static_cast<std::uint8_t>(value >> 16);
  bytes[offset + 2] = static_cast<std::uint8_t>(value >> 8);
  bytes[offset + 3] = static_cast<std::uint8_t>(value);
}

void WriteU64(std::vector<std::uint8_t>& bytes, std::size_t offset, std::uint64_t value) {
  WriteU32(bytes, offset, static_cast<std::uint32_t>(value >> 32));
  WriteU32(bytes, offset + 4, static_cast<std::uint32_t>(value));
}

std::vector<std::uint8_t> MakeAddMessage(lob::OrderId id) {
  std::vector<std::uint8_t> message(36, 0);
  message[0] = 'A';
  WriteU64(message, 11, id);
  message[19] = 'B';
  WriteU32(message, 20, 1);
  const char symbol[] = "S       ";
  for (int i = 0; i < 8; ++i) {
    message[24 + static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(symbol[i]);
  }
  WriteU32(message, 32, static_cast<std::uint32_t>(kPrice));
  return message;
}

void BM_OrderBookAdd(benchmark::State& state) {
  const auto depth = static_cast<std::uint64_t>(state.range(0));
  lob::OrderBook book;
  lob::OrderId id = 1;
  std::uint64_t resting = 0;
  for (auto _ : state) {
    if (resting == depth) {
      state.PauseTiming();
      book = lob::OrderBook{};
      resting = 0;
      state.ResumeTiming();
    }
    lob::CommandResult result =
        book.add(id, lob::Side::Buy, kPrice, kQty, lob::TimeInForce::Gtc);
    benchmark::DoNotOptimize(result);
    if (Rejected(result)) {
      state.SkipWithError("OrderBook add was rejected");
      break;
    }
    ++id;
    ++resting;
  }
  state.SetItemsProcessed(state.iterations());
}

void BM_OrderBookCancel(benchmark::State& state) {
  const auto depth = static_cast<std::uint64_t>(state.range(0));
  lob::OrderBook book;
  lob::OrderId next_id = 1;
  lob::OrderId cursor = 0;
  lob::OrderId batch_end = 0;
  for (auto _ : state) {
    if (cursor == batch_end) {
      state.PauseTiming();
      book = lob::OrderBook{};
      cursor = next_id;
      bool ok = true;
      for (std::uint64_t i = 0; i < depth; ++i) {
        const lob::CommandResult added =
            book.add(next_id, lob::Side::Buy, kPrice, kQty, lob::TimeInForce::Gtc);
        if (Rejected(added)) {
          ok = false;
          break;
        }
        ++next_id;
      }
      batch_end = next_id;
      state.ResumeTiming();
      if (!ok) {
        state.SkipWithError("OrderBook cancel refill failed");
        break;
      }
    }
    lob::CommandResult result = book.cancel(cursor);
    benchmark::DoNotOptimize(result);
    if (Rejected(result)) {
      state.SkipWithError("OrderBook cancel was rejected");
      break;
    }
    ++cursor;
  }
  state.SetItemsProcessed(state.iterations());
}

void BM_OrderBookModify(benchmark::State& state) {
  lob::OrderBook book;
  const lob::CommandResult added =
      book.add(1, lob::Side::Buy, kPrice, 2, lob::TimeInForce::Gtc);
  if (Rejected(added)) {
    state.SkipWithError("OrderBook modify setup add was rejected");
    return;
  }
  lob::Quantity qty = 1;
  for (auto _ : state) {
    lob::CommandResult result = book.modify(1, kPrice, qty);
    benchmark::DoNotOptimize(result);
    if (Rejected(result)) {
      state.SkipWithError("OrderBook modify was rejected");
      break;
    }
    qty = qty == 1 ? 2 : 1;
  }
  state.SetItemsProcessed(state.iterations());
}

void BM_OrderBookMatch(benchmark::State& state) {
  const auto depth = static_cast<std::uint64_t>(state.range(0));
  lob::OrderBook book;
  lob::OrderId next_maker = 1;
  lob::OrderId cursor = 0;
  lob::OrderId batch_end = 0;
  lob::OrderId taker = 1;
  for (auto _ : state) {
    if (cursor == batch_end) {
      state.PauseTiming();
      book = lob::OrderBook{};
      cursor = next_maker;
      bool ok = true;
      for (std::uint64_t i = 0; i < depth; ++i) {
        const lob::CommandResult added =
            book.add(next_maker, lob::Side::Sell, kPrice, kQty, lob::TimeInForce::Gtc);
        if (Rejected(added)) {
          ok = false;
          break;
        }
        ++next_maker;
      }
      batch_end = next_maker;
      taker = next_maker;
      next_maker += depth;
      state.ResumeTiming();
      if (!ok) {
        state.SkipWithError("OrderBook match refill failed");
        break;
      }
    }
    lob::CommandResult result =
        book.add(taker, lob::Side::Buy, kPrice, kQty, lob::TimeInForce::Gtc);
    benchmark::DoNotOptimize(result);
    if (Rejected(result)) {
      state.SkipWithError("OrderBook match was rejected");
      break;
    }
    ++cursor;
    ++taker;
  }
  state.SetItemsProcessed(state.iterations());
}

void BM_OrderBookBestBid(benchmark::State& state) {
  lob::OrderBook book;
  const lob::CommandResult added =
      book.add(1, lob::Side::Buy, kPrice, kQty, lob::TimeInForce::Gtc);
  if (Rejected(added)) {
    state.SkipWithError("OrderBook best_bid setup add was rejected");
    return;
  }
  for (auto _ : state) {
    auto quote = book.best_bid();
    benchmark::DoNotOptimize(quote);
  }
  state.SetItemsProcessed(state.iterations());
}

template <typename MakeBook>
void RunPooledAdd(benchmark::State& state, MakeBook make) {
  const auto depth = static_cast<std::uint64_t>(state.range(0));
  std::optional<lob::PooledOrderBook> book = make();
  if (!book.has_value()) {
    state.SkipWithError("PooledOrderBook create failed");
    return;
  }
  lob::OrderId id = 1;
  std::uint64_t resting = 0;
  for (auto _ : state) {
    if (resting == depth) {
      state.PauseTiming();
      book = make();
      resting = 0;
      id = 1;
      state.ResumeTiming();
      if (!book.has_value()) {
        state.SkipWithError("PooledOrderBook recreate failed");
        break;
      }
    }
    lob::CommandResult result =
        book->add(id, lob::Side::Buy, kPrice, kQty, lob::TimeInForce::Gtc);
    benchmark::DoNotOptimize(result);
    if (Rejected(result)) {
      state.SkipWithError("PooledOrderBook add was rejected");
      break;
    }
    ++id;
    ++resting;
  }
  state.SetItemsProcessed(state.iterations());
}

template <typename MakeBook>
void RunPooledCancel(benchmark::State& state, MakeBook make) {
  const auto depth = static_cast<std::uint64_t>(state.range(0));
  std::optional<lob::PooledOrderBook> book = make();
  if (!book.has_value()) {
    state.SkipWithError("PooledOrderBook create failed");
    return;
  }
  lob::OrderId cursor = 0;
  lob::OrderId batch_end = 0;
  for (auto _ : state) {
    if (cursor == batch_end) {
      state.PauseTiming();
      book = make();
      bool ok = book.has_value();
      if (ok) {
        for (lob::OrderId id = 1; id <= depth; ++id) {
          const lob::CommandResult added =
              book->add(id, lob::Side::Buy, kPrice, kQty, lob::TimeInForce::Gtc);
          if (Rejected(added)) {
            ok = false;
            break;
          }
        }
      }
      cursor = 1;
      batch_end = depth + 1;
      state.ResumeTiming();
      if (!ok) {
        state.SkipWithError("PooledOrderBook cancel refill failed");
        break;
      }
    }
    lob::CommandResult result = book->cancel(cursor);
    benchmark::DoNotOptimize(result);
    if (Rejected(result)) {
      state.SkipWithError("PooledOrderBook cancel was rejected");
      break;
    }
    ++cursor;
  }
  state.SetItemsProcessed(state.iterations());
}

template <typename MakeBook>
void RunPooledModify(benchmark::State& state, MakeBook make) {
  std::optional<lob::PooledOrderBook> book = make();
  if (!book.has_value()) {
    state.SkipWithError("PooledOrderBook create failed");
    return;
  }
  const lob::CommandResult added =
      book->add(1, lob::Side::Buy, kPrice, 2, lob::TimeInForce::Gtc);
  if (Rejected(added)) {
    state.SkipWithError("PooledOrderBook modify setup add was rejected");
    return;
  }
  lob::Quantity qty = 1;
  for (auto _ : state) {
    lob::CommandResult result = book->modify(1, kPrice, qty);
    benchmark::DoNotOptimize(result);
    if (Rejected(result)) {
      state.SkipWithError("PooledOrderBook modify was rejected");
      break;
    }
    qty = qty == 1 ? 2 : 1;
  }
  state.SetItemsProcessed(state.iterations());
}

template <typename MakeBook>
void RunPooledMatch(benchmark::State& state, MakeBook make) {
  const auto depth = static_cast<std::uint64_t>(state.range(0));
  std::optional<lob::PooledOrderBook> book = make();
  if (!book.has_value()) {
    state.SkipWithError("PooledOrderBook create failed");
    return;
  }
  lob::OrderId cursor = 0;
  lob::OrderId batch_end = 0;
  lob::OrderId taker = 0;
  for (auto _ : state) {
    if (cursor == batch_end) {
      state.PauseTiming();
      book = make();
      bool ok = book.has_value();
      if (ok) {
        for (lob::OrderId id = 1; id <= depth; ++id) {
          const lob::CommandResult added =
              book->add(id, lob::Side::Sell, kPrice, kQty, lob::TimeInForce::Gtc);
          if (Rejected(added)) {
            ok = false;
            break;
          }
        }
      }
      cursor = 1;
      batch_end = depth + 1;
      taker = depth + 1;
      state.ResumeTiming();
      if (!ok) {
        state.SkipWithError("PooledOrderBook match refill failed");
        break;
      }
    }
    lob::CommandResult result =
        book->add(taker, lob::Side::Buy, kPrice, kQty, lob::TimeInForce::Gtc);
    benchmark::DoNotOptimize(result);
    if (Rejected(result)) {
      state.SkipWithError("PooledOrderBook match was rejected");
      break;
    }
    ++cursor;
    ++taker;
  }
  state.SetItemsProcessed(state.iterations());
}

template <typename MakeBook>
void RunPooledBestBid(benchmark::State& state, MakeBook make) {
  std::optional<lob::PooledOrderBook> book = make();
  if (!book.has_value()) {
    state.SkipWithError("PooledOrderBook create failed");
    return;
  }
  const lob::CommandResult added =
      book->add(1, lob::Side::Buy, kPrice, kQty, lob::TimeInForce::Gtc);
  if (Rejected(added)) {
    state.SkipWithError("PooledOrderBook best_bid setup add was rejected");
    return;
  }
  for (auto _ : state) {
    auto quote = book->best_bid();
    benchmark::DoNotOptimize(quote);
  }
  state.SetItemsProcessed(state.iterations());
}

void BM_PooledDirectSmallAdd(benchmark::State& state) {
  RunPooledAdd(state, [] { return MakeSmall(lob::PooledOrderBook::LadderKind::Direct); });
}
void BM_PooledDirectSmallCancel(benchmark::State& state) {
  RunPooledCancel(state, [] { return MakeSmall(lob::PooledOrderBook::LadderKind::Direct); });
}
void BM_PooledDirectSmallModify(benchmark::State& state) {
  RunPooledModify(state, [] { return MakeSmall(lob::PooledOrderBook::LadderKind::Direct); });
}
void BM_PooledDirectSmallMatch(benchmark::State& state) {
  RunPooledMatch(state, [] { return MakeSmall(lob::PooledOrderBook::LadderKind::Direct); });
}
void BM_PooledDirectSmallBestBid(benchmark::State& state) {
  RunPooledBestBid(state, [] { return MakeSmall(lob::PooledOrderBook::LadderKind::Direct); });
}

void BM_PooledRingSmallAdd(benchmark::State& state) {
  RunPooledAdd(state, [] { return MakeSmall(lob::PooledOrderBook::LadderKind::Ring); });
}
void BM_PooledRingSmallCancel(benchmark::State& state) {
  RunPooledCancel(state, [] { return MakeSmall(lob::PooledOrderBook::LadderKind::Ring); });
}
void BM_PooledRingSmallMatch(benchmark::State& state) {
  RunPooledMatch(state, [] { return MakeSmall(lob::PooledOrderBook::LadderKind::Ring); });
}
void BM_PooledRingSmallBestBid(benchmark::State& state) {
  RunPooledBestBid(state, [] { return MakeSmall(lob::PooledOrderBook::LadderKind::Ring); });
}

void BM_PooledDirectLargeAdd(benchmark::State& state) {
  RunPooledAdd(state, [] { return MakeLarge(lob::PooledOrderBook::LadderKind::Direct); });
}
void BM_PooledDirectLargeCancel(benchmark::State& state) {
  RunPooledCancel(state, [] { return MakeLarge(lob::PooledOrderBook::LadderKind::Direct); });
}
void BM_PooledDirectLargeModify(benchmark::State& state) {
  RunPooledModify(state, [] { return MakeLarge(lob::PooledOrderBook::LadderKind::Direct); });
}
void BM_PooledDirectLargeMatch(benchmark::State& state) {
  RunPooledMatch(state, [] { return MakeLarge(lob::PooledOrderBook::LadderKind::Direct); });
}
void BM_PooledDirectLargeBestBid(benchmark::State& state) {
  RunPooledBestBid(state, [] { return MakeLarge(lob::PooledOrderBook::LadderKind::Direct); });
}

void BM_ItchDecodeAdd(benchmark::State& state) {
  std::optional<lob::PooledOrderBook> book =
      MakeSmall(lob::PooledOrderBook::LadderKind::Direct);
  if (!book.has_value()) {
    state.SkipWithError("PooledOrderBook create failed");
    return;
  }
  std::optional<lob::ItchDecoder> decoder;
  decoder.emplace(*book, "S");
  std::vector<std::uint8_t> message = MakeAddMessage(1);
  lob::OrderId id = 1;
  std::uint64_t resting = 0;
  for (auto _ : state) {
    if (resting == 64) {
      state.PauseTiming();
      book = MakeSmall(lob::PooledOrderBook::LadderKind::Direct);
      if (!book.has_value()) {
        state.ResumeTiming();
        state.SkipWithError("PooledOrderBook recreate failed");
        break;
      }
      decoder.reset();
      decoder.emplace(*book, "S");
      resting = 0;
      id = 1;
      state.ResumeTiming();
    }
    WriteU64(message, 11, id);
    auto results = decoder->decode_buffer(message);
    benchmark::DoNotOptimize(results);
    if (results.size() != 1 || results[0].status != lob::DecodeStatus::Applied ||
        !results[0].command.has_value() || Rejected(*results[0].command)) {
      state.SkipWithError("ITCH add decode was not applied");
      break;
    }
    ++id;
    ++resting;
  }
  state.SetItemsProcessed(state.iterations());
}

}  // namespace

BENCHMARK(BM_OrderBookAdd)->Arg(64)->Arg(1024);
BENCHMARK(BM_OrderBookCancel)->Arg(64)->Arg(1024);
BENCHMARK(BM_OrderBookModify);
BENCHMARK(BM_OrderBookMatch)->Arg(64)->Arg(1024);
BENCHMARK(BM_OrderBookBestBid);

BENCHMARK(BM_PooledDirectSmallAdd)->Arg(64);
BENCHMARK(BM_PooledDirectSmallCancel)->Arg(64);
BENCHMARK(BM_PooledDirectSmallModify);
BENCHMARK(BM_PooledDirectSmallMatch)->Arg(64);
BENCHMARK(BM_PooledDirectSmallBestBid);

BENCHMARK(BM_PooledRingSmallAdd)->Arg(64);
BENCHMARK(BM_PooledRingSmallCancel)->Arg(64);
BENCHMARK(BM_PooledRingSmallMatch)->Arg(64);
BENCHMARK(BM_PooledRingSmallBestBid);

BENCHMARK(BM_PooledDirectLargeAdd)->Arg(1024);
BENCHMARK(BM_PooledDirectLargeCancel)->Arg(1024);
BENCHMARK(BM_PooledDirectLargeModify);
BENCHMARK(BM_PooledDirectLargeMatch)->Arg(1024);
BENCHMARK(BM_PooledDirectLargeBestBid);

BENCHMARK(BM_ItchDecodeAdd);

BENCHMARK_MAIN();
