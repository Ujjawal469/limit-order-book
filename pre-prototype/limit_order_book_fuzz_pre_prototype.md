# Pre-Prototype: Differential Fuzzing, Market Replay, and Latency Benchmarking

## Epic Reference
`pre-prototype/limit_order_book_fuzz_epic.md`

## Gate Coverage & Decision Log (G1–G9)
- **D1 [G1] - Scope:** All four capabilities named in the Epic 5 row: the differential fuzzer, synthetic and historical ITCH replay, `rdtscp` p50, p99, and p99.9 benchmarks, and Linux `perf stat`. — User choice.
- **D2 [G1] - Optimized engine and oracle:** `PooledOrderBook` is the optimized engine. `OrderBook` is the Epic 1 oracle. The comparison uses the shared add, cancel, and modify commands, and only while each command stays inside the pooled capacity and the price window. — User choice.
- **D3 [G2] - Comparison:** After each compared command, the sequence number, the events, and the query results must match. — User choice.
- **D4 [G2] - Replay:** Generate synthetic ITCH streams, and also replay a caller-supplied ITCH file, through the existing decoder onto `PooledOrderBook`. — User choice.
- **D5 [G5] - Disagreement:** If the two books disagree, fail the run and keep the seed and the command sequence. — User choice.
- **D6 [G4] - Latency report:** Measure `PooledOrderBook` add, cancel, and modify with `rdtscp` and report p50, p99, and p99.9. This epic sets no pass or fail latency bound. — User choice.
- **D7 [G8] - perf stat:** Successful `perf stat` collection is discarded. The `counters` command stays. When counters cannot be collected, `counters` prints that they could not be collected, prints no invented values, and exits `0`. — Later user discard of the successful-collection check.
- **D8 [G6] - Interfaces:** GoogleTest covers the correctness checks. A small command-line harness runs replay and the measurements. Exact flag names wait for `/prototype`. — User choice.
- **D9 [G9] - Story split:** Five stories, all required. S1 differential fuzzer. S2 ITCH replay. S3 `rdtscp` benchmarks. S4 `perf stat`. S5 tests. — User choice.
- **D10 [G3] - Numeric types:** `Price` stays `int64_t` ticks. `Quantity` stays `uint64_t`. `OrderId` stays `uint64_t`. The fuzz seed is an integer. Its exact type waits for `/prototype`. — From `requirements.md` and the existing books.
- **D11 [G4] - Threading:** The fuzzer, the decoder replay, and the `rdtscp` measurement run on the caller thread. The Epic 3 pipeline is not the replay path for this epic. — Follows the engine and replay choices.
- **D12 [G7] - Build:** `[Domain Best-Practice Default]` ISO C++20, the existing CMake layout, the existing warning flags, and the existing Debug and sanitizer builds. `rdtscp` and `perf stat` are platform tools. No new third-party library is named.
- **D13 [G8] - Correctness verification:** GoogleTest runs the fuzzer and the replay checks on the Debug build and on the sanitizer build. The `rdtscp` report and the `perf stat` collection run outside the sanitizer build. — Follows the interface choice and the existing builds.

## Refined Stories

### S1 - Differential fuzzer
- **Priority:** P0
- **Actor / Context:** The developer runs the GoogleTest fuzzer against `PooledOrderBook` and `OrderBook`.
- **Description / Scope:** A property-based generator produces seeded sequences of add, cancel, and modify commands. Each command that stays inside the pooled capacity and the price window is applied to both books. The sequence number, the events, and the query results must match. A disagreement fails the run and keeps the seed and the command sequence.
- **Key Constraints:** `OrderBook` stays unchanged. Epic 4 commands are outside this oracle comparison. The seed type, the sequence length, the generator bounds, the capacity, the price window, and the exact query list wait for `/prototype`.
- **Dependencies:** None

### S2 - ITCH replay
- **Priority:** P0
- **Actor / Context:** The developer runs synthetic replay. The caller may also supply an ITCH file path.
- **Description / Scope:** Synthetic ITCH streams replay through the existing decoder onto `PooledOrderBook`. A caller-supplied ITCH file uses that same decoder path. The repository contains no historical ITCH file, so a historical run uses the caller-supplied path.
- **Key Constraints:** Replay uses the existing decoder and the existing ITCH-to-command mapping. The Epic 3 pipeline is not the replay path. The missing-file result and the synthetic message mix wait for `/prototype`.
- **Dependencies:** None

### S3 - rdtscp benchmarks
- **Priority:** P0
- **Actor / Context:** The developer runs the command-line benchmark harness.
- **Description / Scope:** The harness measures `PooledOrderBook` add, cancel, and modify with `rdtscp` and reports p50, p99, and p99.9.
- **Key Constraints:** This epic sets no pass or fail latency bound. Warmup, sample count, and the `rdtscp` fencing wait for `/prototype`. The measurement runs outside the sanitizer build.
- **Dependencies:** None

### S4 - perf stat
- **Priority:** P0
- **Actor / Context:** The developer runs the `counters` command on the same command set used by the benchmark.
- **Description / Scope:** `counters` runs `PooledOrderBook` add, cancel, and modify. When `perf` counters cannot be collected, the command prints that they could not be collected, prints no invented values, and exits `0`. Successful `perf stat` collection of cycles, instructions, cache misses, and branch misses is discarded from this story.
- **Key Constraints:** Invented counter values are not a pass. R37, R38, R39, AC38, and AC39 are discarded. This host currently cannot collect `perf` counters. A missing collection still prints no invented values.
- **Dependencies:** S3

### S5 - Tests
- **Priority:** P0
- **Actor / Context:** The developer builds and runs the Epic 5 checks.
- **Description / Scope:** GoogleTest covers the differential fuzzer and the ITCH replay checks. The Debug build and the sanitizer build both run those tests. The command-line harness runs replay, the `rdtscp` measurement, and `counters`. Successful `perf stat` collection is discarded from S4.
- **Key Constraints:** A check is not weakened to obtain a pass. `OrderBook` stays unchanged. Epic 1 and Epic 3 were later verified separately and are now `PASS`.
- **Dependencies:** S1, S2, S3, S4

## Story Close-Out
When a story has finished every stage through `/verify` and the verification record is `PASS`, the completed story code must not stay only on the local machine. Commit that story's spec, plan, implementation, tests, and verification if they are still uncommitted, push the branch, and either merge the work to `main` or open a pull request of the code targeting `main`. This close-out happens after the story is done. It does not authorize a commit during `/plan`, `/implement`, or `/verify` before the story is finished. Epic 1 and Epic 3 were later verified separately and are now `PASS`. Starting Epic 5 did not itself mark those records `PASS`.

## Open Risks & Ambiguities (if any)
- The fuzz seed type, sequence length, generator bounds, capacity, and price window are not chosen.
- The exact query methods compared after each command are not chosen.
- Whether a `CapacityExhausted` or `PriceOutsideWindow` command is generated, and then excluded from the oracle comparison, is not chosen.
- The synthetic ITCH message mix is not chosen.
- The result when the caller-supplied ITCH file is missing is not chosen.
- Command-line flag names are not chosen.
- `rdtscp` fencing, warmup, and sample count are not chosen.
- The exact `perf` event names for cache misses and branch misses are not chosen.
- Epic 1 and Epic 3 were later verified separately and are now `PASS`.
