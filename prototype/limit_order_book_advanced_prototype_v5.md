# Prototype v5: E4-S5 Multi-Instrument Routing

## Status
Accepted. Pull request 29 merged to `main` at `4a42296`. This version covers **Epic 4 S5 only**. It does not replace prototype v1, v2, v3, or v4.

Pull request: https://github.com/Ujjawal469/limit-order-book/pull/29

## Epic Reference
`pre-prototype/limit_order_book_advanced_epic.md`

## Story Coverage
- **S5:** Multi-instrument routing. One book per instrument. Books do not match across instruments.
- **S1–S4:** already accepted in earlier versions.
- **S6–S7:** later versions.

## Decisions Used
- **D3:** One book per instrument. A router sends each command to that instrument's book. User choice `one_book_each`.
- **D36 [P7]:** The instrument id is `uint64_t`. User choice.
- **D37 [P1]:** A new `InstrumentRouter` owns one `PooledOrderBook` per instrument. User choice.
- **D38 [P6]:** A command for an unknown instrument is rejected with `UnknownInstrument` and leaves every book unchanged. User choice.
- **D39 [P7]:** The router accepts add, cancel, modify, iceberg, stop, stop-limit, `start_auction`, and `uncross`, each naming an instrument. User choice.
- **D40 [P4]:** Router create takes the instrument ids plus one shared `PooledOrderBook` create parameter set. User choice.

## Diagrams
- [Architecture](mockup/limit_order_book_advanced_arch_v5.svg)
- [Routing flow](mockup/limit_order_book_advanced_flow_v5.svg)
- [Routing states](mockup/limit_order_book_advanced_state_v5.svg)
- [Routing layout](mockup/limit_order_book_advanced_memory_v5.svg)
- [Worked trace](mockup/limit_order_book_advanced_trace_v5.svg)

## Gate Coverage

### P1 — Component boundaries
The caller talks to `InstrumentRouter`. The router owns one `PooledOrderBook` per instrument id. Each book keeps its own S1–S4 behavior. `OrderBook` stays unchanged. Risk limits stay out of this version.

### P2 — Critical path
Router create builds the books. A command that names a known instrument is forwarded to that book and returns that book's `CommandResult`. A command that names an unknown instrument is rejected and no book changes.

### P3 — State lifecycle
Each instrument book has its own continuous or auction state. Routing does not add a shared matching state across instruments.

### P4 — Memory layout
The router stores the instrument id and the book for that id. Create uses one shared resting maximum, accepted-id maximum, price window, and ladder kind for every book.

### P5 — Concurrency
One caller thread. Routing and the chosen book command run on that thread.

### P6 — Error paths
Existing book rejects stay on the chosen book. An unknown instrument is `UnknownInstrument`. That reject leaves every book unchanged.

### P7 — Interface
- `InstrumentRouter::create(instrument_ids, max_resting, max_accepted, min_price, max_price, ladder_kind)`
- Each current `PooledOrderBook` command, with a leading `instrument_id`

Each command returns the existing `CommandResult`.

### P8 — Traceability
S5 is covered by the five v5 diagrams and the trace. This prototype is submitted on `approval-for-raw-design`.

## Worked Trace
The router is created with instruments `1` and `2`, and shared book parameters `create(8, 8, 90, 110, Direct)`.

1. Add sell `#1` at `100` for `5` on instrument `1`. It rests on book `1`.
2. Add buy `#2` at `100` for `5` on instrument `2`. It rests on book `2` and does not trade with sell `#1`.
3. Add buy `#3` at `100` for `5` on instrument `1`. It trades with sell `#1` on book `1`.
4. A command for instrument `9` returns `UnknownInstrument`. Both books stay unchanged.

## Out of Scope for this version
- Pre-trade risk limits.
- Changing `OrderBook`.
- Matching across instruments.
