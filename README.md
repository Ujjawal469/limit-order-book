# Limit Order Book

A deterministic **Level-3 (market-by-order) limit order book and matching engine**, written in **ISO C++20**.

Incoming orders match resting orders by **price-time priority (FIFO)** and trade at the **maker's price**. Prices and quantities are integers. Each command returns a sequence number and an ordered list of events.

**Status:** the engine is implemented. The source layout and the command-line programs are described in [`src/README.md`](src/README.md).

## What is in the engine

| Piece | What it does |
|---|---|
| `OrderBook` | Reference matching engine: add, cancel, modify, queries, and `check_invariants()`. |
| `PooledOrderBook` | Pooled book with a price window, a `Direct` or `Ring` ladder, and an id table. Also iceberg orders, stops, self-trade prevention, auctions, and risk limits. |
| `InstrumentRouter` | One pooled book per instrument id. |
| ITCH path | Decoder, MoldUDP64 receiver, SPSC queue, and a core-pinned pipeline. |
| Replay and measurement | `replay`, `bench`, and `counters`. |

Matching rules that stay in force:

- A buy matches asks at or below its limit, lowest ask first. A sell matches bids at or above its limit, highest bid first. Within a price, the oldest order is first.
- A trade uses the resting order's price.
- `GTC` rests any remainder. `IOC` cancels any remainder. `FOK` fills completely or not at all. `PostOnly` rests only if it would not take liquidity.
- A same-price quantity decrease keeps FIFO place. A quantity increase or any price change loses place and can match immediately.
- `Modify` with `new_qty == 0` is a reject. An accepted `OrderId` is never reused.
- After every command the book is uncrossed: if both sides have orders, best bid is strictly below best ask.

## Layout

```
include/lob/   public headers
src/           engine, feed, replay, and measurement sources
tests/         GoogleTest cases
benchmark/     Google Benchmark harness, run steps, and recorded results
```

Build and test from the repository root:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DLOB_SANITIZE=OFF
cmake --build build
ctest --test-dir build --output-on-failure
```

The sanitizer build is `build-san/` with `-DLOB_SANITIZE=ON`. Both builds use `-Wall -Wextra -Wpedantic -Wshadow -Werror`. The suite has 49 ctest cases.

## Benchmarks

Google Benchmark results, the comparison of `OrderBook`, Pooled Direct, and Pooled Ring, and the commands to rebuild and rerun them are in [`benchmark/README.md`](benchmark/README.md).

From the repository root:

```
cmake -S benchmark -B build-bench -DCMAKE_BUILD_TYPE=Release
cmake --build build-bench -j
./build-bench/lob_benchmark --benchmark_min_time=0.4s --benchmark_repetitions=5 --benchmark_report_aggregates_only=true --benchmark_out=benchmark/google_benchmark.json --benchmark_out_format=json
```

The first configure downloads Google Benchmark v1.9.1. Recorded median CPU times from the 1 Jan 2027 run, depth 64:

| Operation | `OrderBook` | Pooled Direct | Pooled Ring |
| --- | ---: | ---: | ---: |
| Add | 154 ns | 130 ns | 122 ns |
| Cancel | 92.7 ns | 65.1 ns | 64.2 ns |
| Modify | 103 ns | 52.4 ns | not measured |
| Match | 216 ns | 127 ns | 128 ns |
| Best bid | 2.22 ns | 5.83 ns | 5.69 ns |

These are host measurements from that run. They are not latency bounds.

## Repository

| Path | What it is |
|---|---|
| [`src/README.md`](src/README.md) | Source files, command-line programs, and the build |
| [`benchmark/README.md`](benchmark/README.md) | Google Benchmark run steps, results, and book comparison |
| [`requirements.md`](requirements.md) | Original engine requirements |
| [`project_memory_context.md`](project_memory_context.md) | Running SDLC summary |
| `specify/`, `plan/`, `verify/` | Approved specifications, plans, and verification records |
| `pre-prototype/`, `prototype/`, `implement/` | Stage instructions and accepted prototypes |
