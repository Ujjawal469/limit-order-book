# Epic: Differential Fuzzing, Market Replay, and Latency Benchmarking

## Epic ID / Topic
`limit_order_book_fuzz`

## Problem Statement & Vision
Epic 1 is the correctness oracle for price-time matching of `GTC`, `IOC`, `FOK`, and `PostOnly` orders. Epic 2 added `PooledOrderBook`. Epic 3 added the ITCH decoder and the pipeline that feeds that book. Epic 4 added iceberg, stop, self-trade prevention, auction, routing, and risk limits on `PooledOrderBook`. Epic 5 adds the checks named in the Epic 5 row of `requirements.md`: a property-based differential fuzzer that compares the optimized engine with the Epic 1 oracle, synthetic and historical ITCH replay, `rdtscp` p50, p99, and p99.9 benchmarks, and Linux `perf stat` microarchitectural verification. The optimized engine for the oracle comparison is `PooledOrderBook` on the shared add, cancel, and modify commands. `OrderBook` stays unchanged.

## Target Actors & Consumers
- A developer who runs the GoogleTest suite for the differential fuzzer and the replay checks.
- A developer who runs the command-line harness for ITCH replay and for the `rdtscp` and `perf stat` measurements.
- An in-process caller who supplies a historical ITCH file path to that harness.

## Goals & Success Criteria
- A seeded sequence of add, cancel, and modify commands produces the same sequence number, the same events, and the same query results on `PooledOrderBook` and on `OrderBook`, when each command stays inside the pooled capacity and the price window.
- A disagreement fails the run and keeps the seed and the command sequence.
- Synthetic ITCH streams, and a caller-supplied ITCH file, replay through the existing decoder onto `PooledOrderBook`.
- The benchmark measures `PooledOrderBook` add, cancel, and modify with `rdtscp` and reports p50, p99, and p99.9. This epic sets no pass or fail latency bound.
- The `counters` command runs that same command set. When `perf` counters cannot be collected, it prints that they could not be collected, prints no invented values, and exits `0`. Successful `perf stat` collection is discarded.

## Scope
### In Scope
- A property-based differential fuzzer comparing `PooledOrderBook` with `OrderBook` on add, cancel, and modify.
- Comparison of the sequence number, the events, and the query results after each compared command.
- A failed run that keeps the seed and the command sequence when the two books disagree.
- Synthetic ITCH replay, and replay of a caller-supplied ITCH file, through the existing decoder onto `PooledOrderBook`.
- `rdtscp` measurement of `PooledOrderBook` add, cancel, and modify, reporting p50, p99, and p99.9.
- The `counters` command, including the missing-collection result. Successful `perf stat` collection is discarded.
- GoogleTest for the correctness checks, and a small command-line harness for replay and for the measurements.
- The existing Debug build and the existing sanitizer build for the GoogleTest checks.

### Out of Scope
- Changing `OrderBook`, or changing the matching rules of `PooledOrderBook`.
- Using `OrderBook` as the oracle for iceberg, stop, self-trade prevention, auction, routing, or risk commands.
- Making `InstrumentRouter` or the Epic 3 pipeline the subject of the differential comparison.
- Replaying through the Epic 3 pipeline. The chosen replay path is the existing decoder.
- A numeric latency or throughput bound.
- A new third-party fuzz library.
- Downloading a historical ITCH file, or reading a file outside this repository as a product requirement.
- Rewriting the Epic 1 or Epic 3 verification records. Those records were later verified separately and are now `PASS`.

## Key Constraints & Assumptions
- The product text for this epic is the Epic 5 row in `requirements.md`, the Epic 1 exclusion that names differential fuzzing and `rdtscp` microbenchmarks as Epic 5, the Epic 3 decision that historical ITCH replay stays in Epic 5, and the decisions recorded in `pre-prototype/limit_order_book_fuzz_pre_prototype.md`.
- `Price` stays `int64_t` ticks. `Quantity` stays `uint64_t`. `OrderId` stays `uint64_t`.
- The repository contains no historical ITCH file. Historical replay uses a path the caller supplies.
- This host can use `rdtscp`. Linux `perf` is installed, and this WSL kernel cannot collect `perf` counters. Successful `perf stat` collection is discarded. A missing collection prints that the counters could not be collected, prints no invented values, and exits `0`.
- The worktree `requirements.md` still holds the original contract. The Epic 5 row is in the open-folder `requirements.md` roadmap. This pre-prototype does not edit either copy.
- Epic 4 is delivered on `main` at `23f4cdc`. Epic 1 and Epic 3 were later verified separately and are now `PASS`.

## Story Index
- **S1:** Differential fuzzer
- **S2:** ITCH replay
- **S3:** `rdtscp` benchmarks
- **S4:** `perf stat`
- **S5:** Tests
