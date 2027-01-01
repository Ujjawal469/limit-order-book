# Prototype v4: E5-S4 perf stat

## Status
Accepted. Pull request 39 merged to `main` at `a5e2fba`: https://github.com/Ujjawal469/limit-order-book/pull/39. This version covers **Epic 5 S4 only**. Prototype v1 remains the accepted S1 design. Prototype v2 remains the accepted S2 design. Prototype v3 remains the accepted S3 design.

## Epic Reference
`pre-prototype/limit_order_book_fuzz_epic.md`

## Story Coverage
- **S1:** accepted in prototype v1. Not redesigned here.
- **S2:** accepted in prototype v2. Not redesigned here.
- **S3:** accepted in prototype v3. Not redesigned here.
- **S4:** `perf stat`. The harness records cycles, instructions, cache misses, and branch misses for `PooledOrderBook` add, cancel, and modify.
- **S5:** not in this version. The combined Epic 5 checks come later.

## Decisions Used
- **D7:** Require Linux `perf stat` of cycles, instructions, cache misses, and branch misses. If those counters cannot be collected, that check stays `UNVERIFIED`.
- **D13:** The `perf stat` collection runs outside the sanitizer build.
- **D35 [P4]:** `[Domain Best-Practice Default]` The events are `cycles`, `instructions`, `cache-misses`, and `branch-misses`.
- **D36 [P7]:** `[Domain Best-Practice Default]` The harness command is `counters`. The executable is not named `perf`, so it does not collide with `/usr/bin/perf`.
- **D37 [P2]:** `[Domain Best-Practice Default]` Each operation uses the S3 book, the S3 command shapes, 1,000 warmup commands, and 10,000 measured commands. `perf stat` covers the measured commands of that operation.
- **D38 [P6]:** `[Domain Best-Practice Default]` If the counters cannot be collected, `counters` prints that the counters could not be collected, prints no invented values, and exits `0`. That check stays `UNVERIFIED`.
- **D39 [P4]:** `[Domain Best-Practice Default]` The book is `PooledOrderBook::create(64, 128, 90, 110, Direct)`.
- **D40 [P5]:** `[Domain Best-Practice Default]` The collection runs on one caller thread, on the Debug build.

## Diagrams
- [Architecture](mockup/limit_order_book_fuzz_arch_v4.svg) — P1, P5, P7
- [Counter flow](mockup/limit_order_book_fuzz_flow_v4.svg) — P2, P6
- [Counter states](mockup/limit_order_book_fuzz_state_v4.svg) — P3
- [Counter inputs](mockup/limit_order_book_fuzz_memory_v4.svg) — P4
- [Worked trace](mockup/limit_order_book_fuzz_trace_v4.svg) — P2

## Gate Coverage

### P1 — Component boundaries
The `counters` harness owns the command line and the S3 command set. It invokes Linux `perf stat`. `PooledOrderBook` runs the commands. `OrderBook` is not used. The S3 `bench` command stays unchanged.

### P2 — Critical path
`counters` runs add, then cancel, then modify. Each operation uses the S3 shapes. After warmup, `perf stat` records `cycles`, `instructions`, `cache-misses`, and `branch-misses` for the 10,000 measured commands. The harness prints those four values for that operation.

### P3 — State lifecycle
A collection is idle, warming up, collecting, reported, or unavailable. A finished operation moves to the next operation. If `perf stat` cannot collect counters, the run is unavailable and prints no invented values.

### P4 — Memory layout
The book bounds are 64 resting orders, 128 accepted ids, window `90` through `110`, and `Direct`. The command shapes and the book recreation rule stay the S3 shapes.

### P5 — Concurrency
S4 runs on one caller thread. The recorded collection is the Debug build.

### P6 — Error paths
If `perf stat` cannot collect the counters, `counters` prints that the counters could not be collected, prints no invented values, and exits `0`. That check stays `UNVERIFIED`. An unknown argument exits `1` and prints no counter values. This host currently cannot collect `perf` counters.

### P7 — Interface
`counters` takes no sample-count flags. When collection succeeds, it prints add, cancel, and modify, each with cycles, instructions, cache misses, and branch misses. When collection fails, it prints that the counters could not be collected.

### P8 — Traceability
S4 is covered by the five v4 diagrams and the trace. S1 through S3 stay on their accepted prototypes. S5 is a later version. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The book is `PooledOrderBook::create(64, 128, 90, 110, Direct)`.

1. `counters` creates that book and runs the S3 add shapes.
2. After 1,000 warmup adds, `perf stat` records the four events for 10,000 measured adds.
3. The same pattern runs for cancel and for modify.
4. When collection succeeds, `counters` prints the four counter values for each operation.
5. On this host, `perf stat` cannot collect counters. `counters` prints that the counters could not be collected, prints no invented values, and exits `0`.
6. That missing collection leaves the `perf stat` check `UNVERIFIED`.

## Out of Scope for this version
- Changing the S3 `rdtscp` report.
- Inventing counter values.
- A latency bound.
- Changing `OrderBook` or the matching rules.
- GoogleTest coverage of the combined Epic 5 checks, which stays in S5.
