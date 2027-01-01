# Order book comparison

This file compares the order books implemented in this project, using the Google Benchmark run of 2027-01-01 17:44:26 +05:30. The raw results are in `benchmark/google_benchmark_console.txt` and `benchmark/GOOGLE_BENCHMARK_REPORT.md`.

All times are median CPU nanoseconds per operation. Lower is faster. The build is Release `-O3 -DNDEBUG`, g++ 11.4.0, on WSL2 with an AMD Ryzen 5 5625U. Each case used 5 repetitions and a 0.4 s minimum time.

## Books in this comparison

| Book | What it is | Configuration in the run |
| --- | --- | --- |
| `OrderBook` | Reference engine. Price levels are `std::map`, each level is `std::list`. | Unbounded. Depth 64 and depth 1024. |
| `PooledOrderBook` Direct | Pooled engine with a direct price ladder. | Small: `create(64, 128, 90, 110, Direct)`. Large: `create(8192, 16384, 1, 1000, Direct)`. |
| `PooledOrderBook` Ring | Same pooled engine with a ring price ladder. | Small: `create(64, 128, 90, 110, Ring)`. |

`InstrumentRouter` owns one `PooledOrderBook` per instrument. It is not a separate matching engine, so it is not in these tables.

## Same small workload, depth 64

Each book rests at most 64 orders. Add grows the book from empty to 63 resting orders. Cancel starts with 64 resting orders. Match fully fills one resting order per call. Modify and best bid use one resting order.

| Operation | `OrderBook` | Pooled Direct | Pooled Ring | Fastest |
| --- | ---: | ---: | ---: | --- |
| Add | 154 ns | 130 ns | 122 ns | Pooled Ring |
| Cancel | 92.7 ns | 65.1 ns | 64.2 ns | Pooled Ring |
| Modify | 103 ns | 52.4 ns | not measured | Pooled Direct |
| Match | 216 ns | 127 ns | 128 ns | Pooled Direct |
| Best bid | 2.22 ns | 5.83 ns | 5.69 ns | `OrderBook` |

Median rates for the same cases:

| Operation | `OrderBook` | Pooled Direct | Pooled Ring |
| --- | ---: | ---: | ---: |
| Add | 6.51 M/s | 7.68 M/s | 8.21 M/s |
| Cancel | 10.79 M/s | 15.36 M/s | 15.57 M/s |
| Modify | 9.69 M/s | 19.09 M/s | not measured |
| Match | 4.64 M/s | 7.89 M/s | 7.84 M/s |
| Best bid | 450 M/s | 172 M/s | 176 M/s |

On this depth-64 workload, both pooled books are faster than `OrderBook` for add, cancel, modify, and match. `OrderBook` is faster for `best_bid`. Direct and Ring stay within a few nanoseconds of each other.

## Depth 1024

`OrderBook` at depth 1024 is compared with the large Direct pooled book. The large pooled book has 8192 resting slots, so its add cost includes the free-slot scan over that larger array. Ring was not measured at this depth.

| Operation | `OrderBook` depth 1024 | Pooled Direct, 8192 slots, depth 1024 | Faster |
| --- | ---: | ---: | --- |
| Add | 164 ns | 792 ns | `OrderBook` |
| Cancel | 83.4 ns | 56.2 ns | Pooled Direct |
| Match | 195 ns | 131 ns | Pooled Direct |
| Modify | 103 ns | 56.8 ns | Pooled Direct |
| Best bid | 2.22 ns | 5.97 ns | `OrderBook` |

Modify and best bid do not use the depth-1024 fill. They are repeated here so the large pooled configuration can be read in one table. The large-book add at 792 ns is the slow case. Cancel, match, modify, and best bid stay close to the small pooled-book costs.

## How to read the tables

- Compare books only inside one table. Depth 64 and depth 1024 are different workloads.
- These medians are Google Benchmark averages. They are not p99 tail latencies.
- The numbers are measurements from this host. They are not latency bounds.
