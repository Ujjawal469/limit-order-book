# Google Benchmark

This directory measures `OrderBook` and `PooledOrderBook` with Google Benchmark v1.9.1. The recorded run is a host measurement. It is not a latency bound, and it does not change any verification status.

## What is measured

| Case | Timed call |
| --- | --- |
| Add | Resting buy at price 100. The book grows to the stated depth, then the book is replaced. |
| Cancel | The book starts with that many resting buys, then each one is cancelled. |
| Modify | One resting buy. Quantity alternates between 1 and 2 at the same price. |
| Match | Resting sells at price 100. Each call is a buy of quantity 1 that fully fills the oldest sell. |
| Best bid | One buy rests. The timed call is `best_bid`. |
| ITCH decode add | One ITCH `A` message for symbol `S` is decoded and applied on the small Direct pooled book. |

Book replacement runs with timing paused. The small pooled book is `PooledOrderBook::create(64, 128, 90, 110, kind)`. The large pooled book is `PooledOrderBook::create(8192, 16384, 1, 1000, Direct)`.

## Requirements

- CMake 3.20 or newer
- A C++20 compiler
- Network access on the first configure, so CMake can download Google Benchmark v1.9.1

The benchmark build is separate from the Debug test build in `build/`.

## Build and run

From the repository root:

```
cmake -S benchmark -B build-bench -DCMAKE_BUILD_TYPE=Release
cmake --build build-bench -j
./build-bench/lob_benchmark --benchmark_min_time=0.4s --benchmark_repetitions=5 --benchmark_report_aggregates_only=true --benchmark_out=benchmark/google_benchmark.json --benchmark_out_format=json
```

The console table is the run output. `--benchmark_out` writes the JSON report. To keep the console text as well:

```
./build-bench/lob_benchmark --benchmark_min_time=0.4s --benchmark_repetitions=5 --benchmark_report_aggregates_only=true --benchmark_out=benchmark/google_benchmark.json --benchmark_out_format=json | tee benchmark/google_benchmark_console.txt
```

A shorter check of one case:

```
./build-bench/lob_benchmark --benchmark_filter=BM_OrderBookCancel/64 --benchmark_min_time=0.05s --benchmark_repetitions=1
```

Do not commit `build-bench/`.

## Recorded results

The run on 2027-01-01 used g++ 11.4.0, Release `-O3 -DNDEBUG`, 5 repetitions, and 0.4 s minimum time. The host was WSL2 with an AMD Ryzen 5 5625U. Google Benchmark reported 2295.62 MHz. Every case completed.

Times below are median CPU nanoseconds per operation. Lower is faster.

### Depth 64

| Operation | `OrderBook` | Pooled Direct | Pooled Ring |
| --- | ---: | ---: | ---: |
| Add | 154 ns | 130 ns | 122 ns |
| Cancel | 92.7 ns | 65.1 ns | 64.2 ns |
| Modify | 103 ns | 52.4 ns | not measured |
| Match | 216 ns | 127 ns | 128 ns |
| Best bid | 2.22 ns | 5.83 ns | 5.69 ns |

### Depth 1024

| Operation | `OrderBook` | Pooled Direct, 8192 slots |
| --- | ---: | ---: |
| Add | 164 ns | 792 ns |
| Cancel | 83.4 ns | 56.2 ns |
| Match | 195 ns | 131 ns |

ITCH decode and apply of one `A` add on the small Direct book was 202 ns.

The full write-up is in [`GOOGLE_BENCHMARK_REPORT.md`](GOOGLE_BENCHMARK_REPORT.md). The side-by-side book comparison is in [`ORDER_BOOK_COMPARISON.md`](ORDER_BOOK_COMPARISON.md). The raw console output is [`google_benchmark_console.txt`](google_benchmark_console.txt). The JSON report is [`google_benchmark.json`](google_benchmark.json).

A later run on another machine will not match these nanoseconds exactly. Compare the same operation, the same book, and the same Release build.
