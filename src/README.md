# Limit order book sources

This directory holds the C++20 implementation of the limit order book. Public headers are in `include/lob/`. Tests are in `tests/`. The library target is `lob`.

The project is a deterministic Level-3 matching engine. Prices are integer ticks (`int64_t`). Quantities are unsigned integers (`uint64_t`). An accepted `OrderId` is never reused. Each command returns a sequence number and an ordered list of events: `Accepted`, `Rejected`, `Trade`, `Cancelled`, and `Modified`.

## Engines

`order_book.cpp` implements `OrderBook`, the reference engine. It matches by price-time priority at the maker price. Commands are `add`, `cancel`, and `modify`. Time in force is `Gtc`, `Ioc`, `Fok`, or `PostOnly`. Queries are `best_bid`, `best_ask`, `spread`, `depth`, `level_at`, `find_order`, resting counts, and `check_invariants()`.

`pooled_order_book.cpp` implements `PooledOrderBook`. Create it with `PooledOrderBook::create(max_resting, max_accepted, min_price, max_price, ladder_kind)`. `LadderKind` is `Direct` or `Ring`. The book uses a resting slab, intrusive FIFO levels, a price window, and an open-addressing id table. It also supports iceberg orders, stops, self-trade prevention, opening and closing auctions, and risk limits. `find_order` returns a resting order and returns empty for a closed id.

`instrument_router.cpp` implements `InstrumentRouter`. It owns one `PooledOrderBook` per instrument id and rejects an unknown instrument.

## Market data and replay

`itch_decoder.cpp` decodes ITCH messages `A`, `F`, `E`, `C`, `X`, `D`, and `U` for one symbol and applies them to a `PooledOrderBook`. A truncated message returns `Failed` with `Truncated` and stops that buffer. Other symbols and unknown types are skipped. A bad message leaves the book unchanged.

`mold_udp64_receiver.cpp` reads MoldUDP64 packets from a buffer, a file, or a multicast datagram. A sequence gap is recorded and later messages still apply.

`spsc_queue.cpp` is the single-producer single-consumer queue used by the pipeline.

`itch_pipeline.cpp` runs ingress and matcher threads, each pinned to a caller-chosen core, and feeds decoded commands through the queue.

`itch_replay.cpp` builds a replay book with `create(64, 128, 90, 110, Direct)` and applies either a synthetic ITCH stream or a caller-supplied file.

`replay_main.cpp` is the `replay` program:

```
replay --synthetic SEED
replay --file PATH
```

An optional `--symbol SYMBOL` selects the symbol. The default symbol is `S`. A missing file prints `IoError` and exits `1`. A bad command line prints the usage line and exits `2`.

## Measurement

`rdtscp_bench.cpp` measures add, cancel, and modify with `rdtscp`. Each operation uses 1000 warmup commands and 10000 samples, then reports p50, p99, and p99.9 in cycles. There is no latency bound.

`bench_main.cpp` is the `bench` program. It takes no arguments. If `rdtscp` is unavailable it prints `rdtscp unavailable` and exits `1`.

`perf_counters.cpp` asks Linux `perf stat` for cycles, instructions, cache misses, and branch misses.

`counters_main.cpp` is the `counters` program. It takes no arguments. When collection succeeds it prints those four counts for add, cancel, and modify. When collection fails it prints `perf counters could not be collected`, prints no invented values, and exits `0`. Successful counter collection is not required on a host that cannot collect `perf` events.

Google Benchmark results for `OrderBook` and `PooledOrderBook` are in [`../benchmark/README.md`](../benchmark/README.md). That page has the recorded tables, the comparison of the implemented books, and the commands to rebuild and rerun the benchmark. The harness is `benchmark/lob_benchmark.cpp`. It builds in `build-bench/` with Release `-O3` and Google Benchmark v1.9.1.

## Build and test

From the repository root:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DLOB_SANITIZE=OFF
cmake --build build
ctest --test-dir build --output-on-failure
```

The sanitizer build uses the same sources:

```
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug -DLOB_SANITIZE=ON
cmake --build build-san
ctest --test-dir build-san --output-on-failure
```

Both builds use C++20 and `-Wall -Wextra -Wpedantic -Wshadow -Werror`. The sanitizer build adds AddressSanitizer and UndefinedBehaviorSanitizer. GoogleTest is v1.15.2. The suite has 49 ctest cases, from `st1` through `e5_st5`.

## Status

On 1 Jan 2027 the open-folder Debug suite passed 49 of 49. The sanitizer suite passed 49 of 49, with no sanitizer report. `replay --synthetic 1`, `bench`, and `counters` each finished with the results those programs define. Current verification records for Epic 1 through Epic 5 are `PASS`. Discarded Epic 5 ids R37, R38, R39, AC38, and AC39 stay discarded and are not marked `PASS`.
