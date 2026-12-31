# Prototype v3: E5-S3 rdtscp Benchmarks

## Status
Accepted. Pull request 37 merged to `main` at `c7dbb01`: https://github.com/Ujjawal469/limit-order-book/pull/37. This version covers **Epic 5 S3 only**. Prototype v1 remains the accepted S1 design. Prototype v2 remains the accepted S2 design.

## Epic Reference
`pre-prototype/limit_order_book_fuzz_epic.md`

## Story Coverage
- **S1:** accepted in prototype v1. Not redesigned here.
- **S2:** accepted in prototype v2. Not redesigned here.
- **S3:** `rdtscp` benchmarks. The harness measures `PooledOrderBook` add, cancel, and modify and reports p50, p99, and p99.9.
- **S4:** not in this version. `perf stat` comes later.
- **S5:** not in this version. The combined Epic 5 checks come later.

## Decisions Used
- **D6:** Measure `PooledOrderBook` add, cancel, and modify with `rdtscp` and report p50, p99, and p99.9. This epic sets no pass or fail latency bound.
- **D8:** A command-line harness runs the measurements.
- **D13:** The `rdtscp` report runs outside the sanitizer build.
- **D26 [P2]:** Each timed command is fenced with `lfence`, then `rdtscp`. User choice.
- **D27 [P2]:** Each operation runs 1,000 warmup commands, then 10,000 measured samples. User choice.
- **D28 [P7]:** Add, cancel, and modify are reported separately. Each report has its own p50, p99, and p99.9. User choice.
- **D29 [P7]:** The harness command is `bench`. The sample counts are fixed by this prototype. User choice.
- **D30 [P4]:** The book is `PooledOrderBook::create(64, 128, 90, 110, Direct)`. User choice.
- **D31 [P4]:** `[Domain Best-Practice Default]` An accepted id is never reused, and this book accepts at most 128 ids. A timed add uses a fresh id, a `GTC` buy, quantity `1`, and price `100`. An untimed cancel then removes that resting order. A cancel sample uses an untimed add of that same shape, then times the cancel. A modify sample uses one untimed add of quantity `2` at price `100`, times a same-price modify to quantity `1`, and restores quantity `2` with an untimed modify. When the next add would need a 129th accepted id, the harness replaces the book with a fresh create of the same shape. That create is not timed and is not a sample.
- **D32 [P7]:** `[Domain Best-Practice Default]` Each sample is the closing timestamp minus the opening timestamp, in timestamp-counter cycles. The 10,000 samples are sorted ascending. Nearest rank is used: p50 is sample 5,000, p99 is sample 9,900, and p99.9 is sample 9,990. The report prints those three cycle counts for each operation. No latency bound is applied.
- **D33 [P6]:** `[Domain Best-Practice Default]` The closing sample is `rdtscp`, then `lfence`. If `rdtscp` cannot be used, `bench` prints that the timer is unavailable, prints no invented percentiles, and exits `1`. An unknown argument exits `1` and prints no report. A completed report exits `0`.
- **D34 [P5]:** `[Domain Best-Practice Default]` The measurement runs on one caller thread, on the Debug build. The sanitizer build is not the measurement run.

## Diagrams
- [Architecture](mockup/limit_order_book_fuzz_arch_v3.svg) — P1, P5, P7
- [Benchmark flow](mockup/limit_order_book_fuzz_flow_v3.svg) — P2, P6
- [Benchmark states](mockup/limit_order_book_fuzz_state_v3.svg) — P3
- [Sample layout](mockup/limit_order_book_fuzz_memory_v3.svg) — P4
- [Worked trace](mockup/limit_order_book_fuzz_trace_v3.svg) — P2

## Gate Coverage

### P1 — Component boundaries
The `bench` harness owns the command line, the warmup, the samples, and the percentile report. It constructs `PooledOrderBook` and calls `add`, `cancel`, and `modify`. `OrderBook` is not used. The S1 fuzzer and the S2 replay harness stay unchanged. `perf stat` is not part of S3.

### P2 — Critical path
`bench` creates the book, then measures add, then cancel, then modify. Each timed command starts with `lfence` and `rdtscp`, runs the command, and ends with `rdtscp` and `lfence`. The first 1,000 commands of that operation are warmup and are discarded. The next 10,000 samples are kept. The harness sorts those samples and prints p50, p99, and p99.9 in cycles.

### P3 — State lifecycle
A benchmark run is idle, warming up, sampling, reported, or failed. Warmup samples are discarded. A finished operation moves to the next operation. After modify is reported, the run is complete. A missing timer or an unknown argument fails before a percentile report is printed.

### P4 — Memory layout
The book bounds are 64 resting orders, 128 accepted ids, window `90` through `110`, and `Direct`. Each operation keeps 10,000 cycle samples. The timed prices stay at `100`. `[Domain Best-Practice Default]` The harness recreates the same book shape when the next add would exceed 128 accepted ids.

### P5 — Concurrency
S3 runs on one caller thread. The Epic 3 pipeline is not used. The recorded measurement is the Debug build.

### P6 — Error paths
If `rdtscp` cannot be used, `bench` reports that the timer is unavailable and exits `1`. An unknown argument exits `1`. A timed command in this prototype stays inside capacity and the price window, so the report does not depend on `CapacityExhausted` or `PriceOutsideWindow`. No latency value fails the run.

### P7 — Interface
`bench` takes no sample-count flags. It prints one line for add, one line for cancel, and one line for modify. Each line names the operation and the p50, p99, and p99.9 cycle counts. The command exits `0` after that report.

### P8 — Traceability
S3 is covered by the five v3 diagrams and the trace. S1 stays on prototype v1. S2 stays on prototype v2. S4 and S5 are later versions. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The book is `PooledOrderBook::create(64, 128, 90, 110, Direct)`.

1. `bench` creates that book.
2. An add sample starts with `lfence`, then `rdtscp`, adds a fresh `GTC` buy of quantity `1` at price `100`, then reads `rdtscp` and `lfence`.
3. An untimed cancel removes that order. After 1,000 warmup adds, 10,000 add samples are kept.
4. A cancel sample adds the same shape without timing, then times the cancel of that id.
5. A modify sample adds quantity `2` at price `100` without timing, times a modify to quantity `1` at price `100`, and restores quantity `2` without timing.
6. When the next add would need a 129th accepted id, a fresh book of the same shape is created. That create is not a sample.
7. `bench` prints add, cancel, and modify, each with p50, p99, and p99.9 in cycles, and exits `0`.
8. The printed cycles are a report. No cycle count fails the run.

## Out of Scope for this version
- `perf stat`.
- A latency or throughput bound.
- Changing `OrderBook` or the matching rules.
- `Ring`.
- The Epic 3 pipeline.
- GoogleTest coverage of the combined Epic 5 checks, which stays in S5.
