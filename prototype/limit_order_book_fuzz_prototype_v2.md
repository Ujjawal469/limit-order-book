# Prototype v2: E5-S2 ITCH Replay

## Status
Accepted. Pull request 35 merged to `main` at `849610b`: https://github.com/Ujjawal469/limit-order-book/pull/35. This version covers **Epic 5 S2 only**. Prototype v1 remains the accepted S1 design.

## Epic Reference
`pre-prototype/limit_order_book_fuzz_epic.md`

## Story Coverage
- **S1:** accepted in prototype v1. Not redesigned here.
- **S2:** ITCH replay. Synthetic streams and a caller-supplied ITCH file replay through the existing decoder onto `PooledOrderBook`.
- **S3:** not in this version. `rdtscp` benchmarks come later.
- **S4:** not in this version. `perf stat` comes later.
- **S5:** not in this version. The combined Epic 5 checks come later.

## Decisions Used
- **D4:** Synthetic ITCH streams, and a caller-supplied ITCH file, replay through the existing decoder onto `PooledOrderBook`.
- **D8:** GoogleTest covers correctness. A command-line harness runs replay.
- **D20 [P2]:** A synthetic stream contains the named ITCH messages `A`/`F`, `E`/`C`, `X`, `D`, and `U`, for one symbol. User choice.
- **D21 [P6]:** A missing caller-supplied file is reported, applies nothing, and leaves the book unchanged. User choice.
- **D22 [P7]:** The harness accepts `replay --synthetic SEED` and `replay --file PATH`. User choice.
- **D23 [P1]:** Replay applies to `PooledOrderBook` only. S2 checks decoder results and book queries. It does not compare the replay with `OrderBook`. User choice.
- **D24 [P4]:** The book is `PooledOrderBook::create(64, 128, 90, 110, Direct)`. User choice.
- **D25 [P7]:** `[Domain Best-Practice Default]` The harness also accepts `--symbol`, and the default symbol is `S`. The seed is `uint64_t`. One synthetic seed emits 32 messages.

## Diagrams
- [Architecture](mockup/limit_order_book_fuzz_arch_v2.svg) — P1, P5, P7
- [Replay flow](mockup/limit_order_book_fuzz_flow_v2.svg) — P2, P6
- [Replay states](mockup/limit_order_book_fuzz_state_v2.svg) — P3
- [Replay inputs](mockup/limit_order_book_fuzz_memory_v2.svg) — P4
- [Worked trace](mockup/limit_order_book_fuzz_trace_v2.svg) — P2

## Gate Coverage

### P1 — Component boundaries
The replay harness owns the command line and the synthetic generator. It constructs `PooledOrderBook` and the existing `ItchDecoder`. The decoder keeps the Epic 3 mapping. `OrderBook` is not used in S2. The S1 fuzzer is unchanged.

### P2 — Critical path
`replay --synthetic SEED` builds 32 named ITCH messages and passes those bytes to `decode_buffer`. `replay --file PATH` passes the path to `decode_file`. Each applied message updates `PooledOrderBook`. The harness prints the decoder results and the book queries.

### P3 — State lifecycle
A replay is idle, decoding, applied, or failed. A missing file is failed before any message is applied. A finished replay leaves the book in the state produced by the applied messages.

### P4 — Memory layout
The book bounds are 64 resting orders, 128 accepted ids, window `90` through `110`, and `Direct`. The synthetic seed is `uint64_t`. Prices in the synthetic stream stay inside the window. The decoder keeps its existing message layout.

### P5 — Concurrency
S2 runs on one caller thread. The Epic 3 pipeline is not the replay path.

### P6 — Error paths
A missing file returns the existing decoder `IoError`, applies nothing, and leaves the book unchanged. A truncated, unknown, or invalid-side message keeps the existing decoder failure and does not apply that message. A message for another symbol keeps the existing skip.

### P7 — Interface
`replay --synthetic SEED` and `replay --file PATH`. `[Domain Best-Practice Default]` `--symbol` defaults to `S`. GoogleTest covers the synthetic replay, the file replay, and the missing-file case.

### P8 — Traceability
S2 is covered by the five v2 diagrams and the trace. S1 stays on prototype v1. S3 through S5 are later versions. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The book is `PooledOrderBook::create(64, 128, 90, 110, Direct)`. The symbol is `S`.

1. `replay --synthetic 1` builds 32 named messages for symbol `S`.
2. An `A` buy for order `1` at price `100` and quantity `5` is applied as a `GTC` add.
3. An `A` sell for order `2` at price `101` and quantity `3` rests.
4. A later named `E`, `C`, `X`, `D`, or `U` uses the existing decoder mapping.
5. After the replay, `best_bid`, `best_ask`, and `find_order` show the book produced by the applied messages.
6. `replay --file` of a path that does not exist reports `IoError`, applies nothing, and leaves a fresh book unchanged.
7. The same synthetic seed produces the same 32 messages.

## Out of Scope for this version
- Comparing the replay with `OrderBook`.
- The Epic 3 pipeline.
- Changing the decoder mapping.
- `rdtscp` benchmarks and `perf stat`.
- A historical ITCH file stored in this repository.
