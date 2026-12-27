# Prototype v5: E3-S5 Tests

## Status
In review. Pull request 24 is https://github.com/Ujjawal469/limit-order-book/pull/24. This version covers **Epic 3 S5 only**. It does not replace Epic 1 prototype v1 through v5, Epic 2 prototype v1 through v6, or Epic 3 prototype v1 through v4. Prototype v4 for E3-S4 is accepted at `990caf6`. E3-S1 verification stays `UNVERIFIED`.

## Epic Reference
`pre-prototype/limit_order_book_itch_epic.md`

## Story Coverage
- **S1:** already covered by prototype v1. S5 re-runs those tests and does not weaken AC7.
- **S2:** already covered by prototype v2. S5 re-runs the gap and bad-packet cases.
- **S3:** already covered by prototype v3. S5 re-runs the queue tests.
- **S4:** already covered by prototype v4. S5 runs the pipeline cases.
- **S5:** GoogleTest with crafted binary messages, gap cases, bad-message cases, the Debug build, and the existing sanitizer builds.

## Decisions Used
- **D8:** Record a sequence gap and continue applying later messages.
- **D9:** Report a bad message, do not apply it, and leave the book unchanged.
- **D12:** GoogleTest, crafted binary messages, gap cases, and the existing sanitizer builds. No benchmark. Historical ITCH replay stays in Epic 5.
- **D41 [P7]:** `[Domain Best-Practice Default]` S5 adds a pipeline GoogleTest suite and re-runs the existing Epic 3 tests. The user left the suite shape open and asked the epic to proceed.
- **D42 [P8]:** `[Domain Best-Practice Default]` The Debug build and the existing sanitizer build both run the S5 suite and the earlier Epic 3 tests. A test does not weaken a check to obtain a pass.
- **D43 [P6]:** `[Domain Best-Practice Default]` E3-S1 R9 and AC7 stay `UNVERIFIED`. S5 does not rewrite AC7 and does not mark E3-S1 `PASS`.

## Diagrams
- [Architecture](mockup/limit_order_book_itch_arch_v5.svg) — P1, P5, P7
- [Test flow](mockup/limit_order_book_itch_flow_v5.svg) — P2, P6
- [Suite states](mockup/limit_order_book_itch_state_v5.svg) — P3
- [Build layout](mockup/limit_order_book_itch_memory_v5.svg) — P4
- [Worked trace](mockup/limit_order_book_itch_trace_v5.svg) — P2, with the numbered steps below

## Gate Coverage

### P1 — Component boundaries
The S5 suite owns the crafted cases. It calls `ItchPipeline` and the earlier Epic 3 types. It does not change `OrderBook` or `PooledOrderBook` matching rules. The Debug build stays in `build/`. The sanitizer build stays in `build-san/`.

### P2 — Critical path
The developer builds Debug, runs the S5 suite and the earlier Epic 3 tests, then builds the sanitizer tree and runs the same tests. A gap case records the gap and still applies the later message. A bad-message case reports the error and leaves the book unchanged.

### P3 — State lifecycle
A case is crafted, run, and observed. A passing case does not rewrite its precondition. AC7 stays unverified when its truncated buffer cannot also hold a later complete message.

### P4 — Memory layout
Tests use crafted binary messages in memory or a temporary file. No historical ITCH file is required. No benchmark counter is added.

### P5 — Concurrency
Pipeline cases start the two S4 threads and join them before reading the book. The suite starts no extra matcher thread of its own beyond that pipeline.

### P6 — Error paths
A gap is recorded and later messages continue. A bad message is reported, is not applied, and leaves the book unchanged. A failed check stays failed. The suite does not relax AC7.

### P7 — Interface
GoogleTest is the suite. The developer runs the Debug binaries and the sanitizer binaries. There is no benchmark command.

### P8 — Traceability
S5 is covered by the five diagrams and the trace. S1 through S4 stay on their own versions. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The book is `create(4, 5, 90, 110, Direct)`. The symbol is `S`. The queue capacity is `4`. The cores are `0` and `1`.

1. The Debug build runs a pipeline case whose sequence `1` packet rests buy `#1`.
2. A later packet at sequence `3` records a gap and still rests `#2`.
3. A short packet is reported and leaves that book unchanged.
4. The sanitizer build runs the same three cases and prints no sanitizer report.
5. The earlier Epic 3 tests still run. AC7 is not rewritten. E3-S1 stays `UNVERIFIED`.

## Out of Scope for this version
- A benchmark, `rdtscp`, or `perf`.
- Historical ITCH replay.
- Changing `OrderBook` or `PooledOrderBook` matching rules.
- Marking E3-S1 verification `PASS`.
- Weakening a check to obtain a pass.
