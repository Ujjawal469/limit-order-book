# Prototype v1: E5-S1 Differential Fuzzer

## Status
Accepted. Pull request 33 merged to `main` at `a60f5c0`: https://github.com/Ujjawal469/limit-order-book/pull/33. This version covers **Epic 5 S1 only**. It does not replace Epic 1 prototype v1 through v5, Epic 2 prototype v1 through v6, Epic 3 prototype v1 through v5, or Epic 4 prototype v1 through v7.

## Epic Reference
`pre-prototype/limit_order_book_fuzz_epic.md`

## Story Coverage
- **S1:** Differential fuzzer. A seeded generator produces add, cancel, and modify commands. `PooledOrderBook` and `OrderBook` must return the same sequence, events, and query results.
- **S2:** not in this version. ITCH replay comes later.
- **S3:** not in this version. `rdtscp` benchmarks come later.
- **S4:** not in this version. `perf stat` comes later.
- **S5:** not in this version. The combined Epic 5 checks come later.

## Decisions Used
- **D2:** `PooledOrderBook` is the optimized engine. `OrderBook` is the oracle. The comparison uses add, cancel, and modify inside capacity and the price window.
- **D3:** After each compared command, the sequence number, the events, and the query results must match.
- **D5:** A disagreement fails the run and keeps the seed and the command sequence.
- **D8:** GoogleTest covers this correctness check. The command-line harness is for later replay and measurement stories.
- **D14 [P4]:** The fuzz seed is `uint64_t`. A disagreement prints the seed and the full command sequence. User choice.
- **D15 [P2]:** The run uses 32 sequences of 64 commands, with seeds `1` through `32`. User choice.
- **D16 [P4]:** The pooled book is `PooledOrderBook::create(64, 128, 90, 110, Direct)`. User choice.
- **D17 [P7]:** After each compared command, these queries must match: `best_bid`, `best_ask`, `spread`, `total_resting_orders`, `bid_level_count`, `ask_level_count`, `depth` for both sides, and `find_order` for each id used in the sequence. User choice.
- **D18 [P6]:** The generator may produce valid add, cancel, and modify commands, and the shared Epic 1 rejects. It does not produce `CapacityExhausted` or `PriceOutsideWindow`. User choice.
- **D19 [P6]:** A disagreement prints the seed and the full command sequence, then fails. User choice.

## Diagrams
- [Architecture](mockup/limit_order_book_fuzz_arch_v1.svg) — P1, P5, P7
- [Fuzzer flow](mockup/limit_order_book_fuzz_flow_v1.svg) — P2, P6
- [Sequence states](mockup/limit_order_book_fuzz_state_v1.svg) — P3
- [Compared results](mockup/limit_order_book_fuzz_memory_v1.svg) — P4
- [Worked trace](mockup/limit_order_book_fuzz_trace_v1.svg) — P2, with the numbered steps below

## Gate Coverage

### P1 — Component boundaries
The GoogleTest fuzzer owns the generator and the comparison. It creates one `PooledOrderBook` and one `OrderBook` for each sequence. Both books receive the same command. `OrderBook` is not modified. Replay, `rdtscp`, and `perf stat` are later stories.

### P2 — Critical path
Each sequence starts from an empty pooled book and an empty oracle. The generator uses the sequence seed and emits 64 commands. Each command is applied to both books. The fuzzer compares the sequence number, the event list, and the chosen queries. A match continues. A mismatch prints the seed and the full command sequence, then fails.

### P3 — State lifecycle
A sequence is not started, running, matched, or failed. Each command leaves both books either matched or failed. A failed sequence is terminal for that run. The next seed starts new empty books only when the current sequence matched.

### P4 — Memory layout
The seed is `uint64_t`. A command records its kind, order id, side, price, quantity, time in force, and modify fields. `Price` stays `int64_t`. `Quantity` stays `uint64_t`. `OrderId` stays `uint64_t`. The pooled book keeps its existing capacity of 64 resting orders and 128 accepted ids, and its window `90` through `110`.

### P5 — Concurrency
S1 runs on one caller thread. One command finishes on both books before the comparison. The Epic 3 pipeline is not used.

### P6 — Error paths
Shared rejects stay in the comparison: quantity `0`, a non-positive price, a duplicate id, an invalid time in force, insufficient `FOK` liquidity, a crossing `PostOnly`, and an unknown cancel or modify id. Valid prices stay inside `90` through `110`. The generator does not emit a positive price outside that window, and it does not emit a command that would exhaust resting capacity or accepted-id capacity. A disagreement prints the seed and the full command sequence, then fails.

### P7 — Interface
GoogleTest runs the 32 sequences. `depth` uses `max_levels` `21`, which covers the window. `find_order` is compared for every id that the sequence has used. No command-line flag is added in S1.

### P8 — Traceability
S1 is covered by the five diagrams and the trace. S2 through S5 are named as later versions. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
Each sequence uses `PooledOrderBook::create(64, 128, 90, 110, Direct)` and a fresh `OrderBook`. The first command is sequence `1`.

1. Seed `1` starts both books empty.
2. Add buy `#1` at `100` for `5`, `GTC`. Both books return sequence `1` and `Accepted`. Best bid is `100` with quantity `5`.
3. Add sell `#2` at `101` for `3`, `GTC`. Both books return sequence `2` and `Accepted`. Best ask is `101` with quantity `3`. The book stays uncrossed.
4. Add sell `#3` at `100` for `2`, `GTC`. Both books trade `2` at the maker price `100`. `#1` remains `3`.
5. Cancel `#1`. Both books return the same `Cancelled` quantity and the same queries.
6. Modify unknown id `#9`. Both books return `UnknownOrderId`.
7. Add with quantity `0` returns `InvalidQuantity` on both books.
8. Add with price `0` returns `InvalidPrice` on both books.
9. A positive price outside `90` through `110` is not generated.
10. After every command, `best_bid`, `best_ask`, `spread`, `total_resting_orders`, `bid_level_count`, `ask_level_count`, both `depth` sides, and `find_order` for each used id match.
11. Seeds `1` through `32` each run 64 commands. Any mismatch prints that seed and the full command sequence, then fails.

## Out of Scope for this version
- Changing `OrderBook` or the matching rules of `PooledOrderBook`.
- Epic 4 commands in the oracle comparison.
- `Ring` in this story.
- ITCH replay, `rdtscp` benchmarks, and `perf stat`.
- A command-line harness for S1.
- A latency bound.
