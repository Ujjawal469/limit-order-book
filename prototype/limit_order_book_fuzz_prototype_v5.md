# Prototype v5: E5-S5 Tests

## Status
Accepted. Pull request 40 merged to `main` at `393208f`: https://github.com/Ujjawal469/limit-order-book/pull/40. This version covers **Epic 5 S5 only**. Prototype v1 remains the accepted S1 design. Prototype v2 remains the accepted S2 design. Prototype v3 remains the accepted S3 design. Prototype v4 remains the accepted S4 design.

## Epic Reference
`pre-prototype/limit_order_book_fuzz_epic.md`

## Story Coverage
- **S1:** accepted in prototype v1. Not redesigned here.
- **S2:** accepted in prototype v2. Not redesigned here.
- **S3:** accepted in prototype v3. Not redesigned here.
- **S4:** accepted in prototype v4. Not redesigned here. S4 verification stays `UNVERIFIED` on this host.
- **S5:** GoogleTest covers the differential fuzzer and the ITCH replay checks. The Debug build and the sanitizer build both run those tests. The command-line harness runs replay and the `rdtscp` measurement. `perf stat` is recorded when the counters can be collected.

## Decisions Used
- **D8:** GoogleTest covers the correctness checks. A small command-line harness runs replay and the measurements.
- **D13:** GoogleTest runs the fuzzer and the replay checks on the Debug build and on the sanitizer build. The `rdtscp` report and the `perf stat` collection run outside the sanitizer build.
- **D7:** If `perf` counters cannot be collected, that check stays `UNVERIFIED`.
- **D41 [P8]:** Keep `e5_st1_fuzz` and `e5_st2_replay`, and add one combined suite that re-runs those checks. User choice.
- **D42 [P2]:** The combined suite launches `replay`, `bench`, and `counters`. The same programs are also run directly. User choice.
- **D43 [P7]:** S5 adds no new command. It uses the existing `replay`, `bench`, and `counters` programs. User choice.
- **D44 [P5]:** Debug and sanitizer both run the GoogleTest checks. `bench` and `counters` stay on the Debug build. User choice.
- **D45 [P7]:** `[Domain Best-Practice Default]` The combined suite is `tests/e5_st5_suite.cpp`, executable `e5_st5_suite`, and ctest `e5_st5`.
- **D46 [P6]:** `[Domain Best-Practice Default]` If `counters` reports that the counters could not be collected, the suite accepts that missing-collection result and the `perf stat` check stays `UNVERIFIED`. Invented counter values fail the suite. S5 does not mark the S4 collection `PASS`.

## Diagrams
- [Architecture](mockup/limit_order_book_fuzz_arch_v5.svg) — P1, P5, P7
- [Test flow](mockup/limit_order_book_fuzz_flow_v5.svg) — P2, P6
- [Test states](mockup/limit_order_book_fuzz_state_v5.svg) — P3
- [Test layout](mockup/limit_order_book_fuzz_memory_v5.svg) — P4
- [Worked trace](mockup/limit_order_book_fuzz_trace_v5.svg) — P2

## Gate Coverage

### P1 — Component boundaries
S5 adds tests only. `PooledOrderBook`, the existing decoder, `replay`, `bench`, and `counters` keep the behavior accepted in S1 through S4. `OrderBook` stays unchanged. The combined suite does not change matching rules.

### P2 — Critical path
The developer builds the Debug tree. `e5_st1` and `e5_st2` still run. `e5_st5` re-runs the fuzzer checks and the replay checks, then launches `replay`, `bench`, and `counters`. The same three programs are also run directly. The sanitizer tree runs the GoogleTest checks. A failed check fails the suite.

### P3 — State lifecycle
Each GoogleTest case starts from a fresh book. A case ends in pass or fail. A `counters` run ends in a collected report or in the missing-collection result. The missing-collection result leaves the `perf stat` check `UNVERIFIED`.

### P4 — Memory layout
The suite uses the existing S1 book shape, `PooledOrderBook::create(64, 128, 90, 110, Direct)`. It adds no new product fields. `OrderBook` remains the unchanged oracle for the fuzzer checks.

### P5 — Concurrency
Tests and the harness runs use one caller thread. The sanitizer build uses the existing AddressSanitizer and UndefinedBehaviorSanitizer flags. The recorded `bench` and `counters` runs stay on the Debug build.

### P6 — Error paths
A weakened assertion is not allowed. A sanitizer report fails the sanitizer run. A fuzzer disagreement still prints the seed and the command sequence. A missing ITCH file still reports the error and leaves the book unchanged. If `perf` counters cannot be collected, `counters` prints that fact, prints no invented values, and the check stays `UNVERIFIED`. E3-S1 R9 and AC7 stay `UNVERIFIED`. Epic 1 S5 stays `UNVERIFIED`. S4 stays `UNVERIFIED` while counters cannot be collected.

### P7 — Interface
- Existing executables `e5_st1_fuzz` and `e5_st2_replay` stay. ctest names `e5_st1` and `e5_st2` stay.
- New executable `e5_st5_suite` from `tests/e5_st5_suite.cpp`. ctest name `e5_st5`.
- Existing commands `replay`, `bench`, and `counters` stay. S5 adds no new command.
- `[Domain Best-Practice Default]` The suite launches `replay --synthetic 1`.

### P8 — Traceability
S5 is covered by the five v5 diagrams and the trace. S1 through S4 stay on their accepted prototypes. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
1. Build the open-folder Debug tree with `LOB_SANITIZE=OFF`.
2. Run `e5_st1_fuzz` and `e5_st2_replay`.
3. Run `e5_st5_suite`. It re-runs the fuzzer checks and the replay checks, then launches `replay --synthetic 1`, `bench`, and `counters`.
4. Run `replay`, `bench`, and `counters` directly.
5. Build the open-folder sanitizer tree with `LOB_SANITIZE=ON` and run the GoogleTest checks. A sanitizer report fails the run.
6. `bench` and `counters` are not the sanitizer measurement.
7. If `counters` cannot collect counters, that check stays `UNVERIFIED`. `OrderBook` stays unchanged.

## Out of Scope for this version
- Changing `OrderBook` or the matching rules.
- Weakening a check to obtain a pass.
- A latency bound.
- Invented `perf` counter values.
- Marking S4, E3-S1 R9, E3-S1 AC7, or Epic 1 S5 as `PASS`.
