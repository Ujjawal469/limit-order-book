# Google Benchmark report

This report measures the finished limit-order-book implementation. It is a host measurement. It is not a latency bound, and it does not change any verification status.

## Run

| Item | Value |
| --- | --- |
| Date | 2027-01-01 17:44:26 +05:30 |
| Host | WSL2, AMD Ryzen 5 5625U, 12 logical CPUs |
| Clock reported by Google Benchmark | 2295.62 MHz |
| Compiler | g++ 11.4.0 |
| Build | Release, `-O3 -DNDEBUG`, C++20 |
| Library | Google Benchmark v1.9.1 |
| Repetitions | 5 |
| Minimum time | 0.4 s per repetition |
| Binary | `build-bench/lob_benchmark` |
| Raw console | `benchmark/google_benchmark_console.txt` |
| JSON | `benchmark/google_benchmark.json` |

The Debug test build in `build/` was not used for these timings. The existing `bench` program is a separate `rdtscp` cycle measurement of `PooledOrderBook::create(64, 128, 90, 110, Direct)` and is listed only as a cross-check.

Every case completed. No case was skipped. Median CPU times below are nanoseconds per operation. The side-by-side comparison of `OrderBook`, Pooled Direct, and Pooled Ring is in `benchmark/ORDER_BOOK_COMPARISON.md`.

## What each case does

- **Add/N.** Resting buy orders at price 100. The book starts empty and grows to N-1 resting orders, then the book is replaced. The timed call is `add`.
- **Cancel/N.** N buy orders rest, then each one is cancelled. The timed call is `cancel`.
- **Modify.** One resting buy stays on the book. Quantity alternates between 1 and 2 at the same price. The timed call is `modify`.
- **Match/N.** N sell orders rest at price 100. Each timed call is a buy of quantity 1 that fully fills the oldest resting sell.
- **Best bid.** One buy rests. The timed call is `best_bid`.
- **ITCH decode add.** One ITCH `A` message for symbol `S` is decoded and applied as a resting buy on the small Direct pooled book. The message bytes are prepared before the timed call. `decode_buffer` still builds its result vector.

Book replacement and batch refill run with timing paused, once per batch. The small pooled book is `PooledOrderBook::create(64, 128, 90, 110, kind)`. The large pooled book is `PooledOrderBook::create(8192, 16384, 1, 1000, Direct)`.

## OrderBook

| Case | Median CPU | Mean CPU | CV | Median rate |
| --- | ---: | ---: | ---: | ---: |
| Add, depth 64 | 154 ns | 160 ns | 7.27% | 6.51 M/s |
| Add, depth 1024 | 164 ns | 165 ns | 4.69% | 6.08 M/s |
| Cancel, depth 64 | 92.7 ns | 94.1 ns | 4.64% | 10.79 M/s |
| Cancel, depth 1024 | 83.4 ns | 83.8 ns | 1.73% | 12.00 M/s |
| Modify | 103 ns | 105 ns | 5.51% | 9.69 M/s |
| Match, depth 64 | 216 ns | 213 ns | 2.37% | 4.64 M/s |
| Match, depth 1024 | 195 ns | 196 ns | 3.18% | 5.13 M/s |
| Best bid | 2.22 ns | 2.24 ns | 2.06% | 450 M/s |

## PooledOrderBook, Direct, small book

| Case | Median CPU | Mean CPU | CV | Median rate |
| --- | ---: | ---: | ---: | ---: |
| Add, depth 64 | 130 ns | 128 ns | 4.24% | 7.68 M/s |
| Cancel, depth 64 | 65.1 ns | 65.6 ns | 2.15% | 15.36 M/s |
| Modify | 52.4 ns | 52.7 ns | 4.26% | 19.09 M/s |
| Match, depth 64 | 127 ns | 127 ns | 2.09% | 7.89 M/s |
| Best bid | 5.83 ns | 5.78 ns | 2.31% | 172 M/s |

## PooledOrderBook, Ring, small book

| Case | Median CPU | Mean CPU | CV | Median rate |
| --- | ---: | ---: | ---: | ---: |
| Add, depth 64 | 122 ns | 123 ns | 4.54% | 8.21 M/s |
| Cancel, depth 64 | 64.2 ns | 64.3 ns | 0.71% | 15.57 M/s |
| Match, depth 64 | 128 ns | 127 ns | 1.78% | 7.84 M/s |
| Best bid | 5.69 ns | 5.85 ns | 5.58% | 176 M/s |

On this small price window, Ring and Direct are within a few nanoseconds of each other.

## PooledOrderBook, Direct, large book

| Case | Median CPU | Mean CPU | CV | Median rate |
| --- | ---: | ---: | ---: | ---: |
| Add, depth 1024 | 792 ns | 804 ns | 2.98% | 1.26 M/s |
| Cancel, depth 1024 | 56.2 ns | 56.4 ns | 0.92% | 17.79 M/s |
| Modify | 56.8 ns | 58.0 ns | 3.31% | 17.61 M/s |
| Match, depth 1024 | 131 ns | 131 ns | 3.04% | 7.65 M/s |
| Best bid | 5.97 ns | 5.93 ns | 4.05% | 168 M/s |

Large-book add is slower than small-book add. `PooledOrderBook` finds a free resting slot by scanning the slot array, and that array has 8192 slots on the large book and 64 slots on the small book. Cancel, modify, match, and best bid stay close to the small-book costs.

## ITCH

| Case | Median CPU | Mean CPU | CV | Median rate |
| --- | ---: | ---: | ---: | ---: |
| Decode and apply one `A` add | 202 ns | 199 ns | 2.30% | 4.95 M/s |

## Separate rdtscp check

`./build/bench` on the Debug build printed:

```
add p50 1587 p99 2415 p99.9 3703
cancel p50 1104 p99 1426 p99.9 2208
modify p50 759 p99 1219 p99.9 2346
```

Those figures are cycles, from the unoptimized Debug binary, and they include `rdtscp` fence cost. They are not the Google Benchmark nanosecond results.

## How to rerun

```
cmake -S benchmark -B build-bench -DCMAKE_BUILD_TYPE=Release
cmake --build build-bench -j
./build-bench/lob_benchmark --benchmark_min_time=0.4s --benchmark_repetitions=5 --benchmark_report_aggregates_only=true --benchmark_out=benchmark/google_benchmark.json --benchmark_out_format=json
```
