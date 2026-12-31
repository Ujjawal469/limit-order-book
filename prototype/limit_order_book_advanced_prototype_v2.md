# Prototype v2: E4-S2 Stop and Stop-Limit

## Status
Accepted. Pull request 26 merged to `main` at `cf146b8`. This version covers **Epic 4 S2 only**. It does not replace prototype v1.

## Epic Reference
`pre-prototype/limit_order_book_advanced_epic.md`

## Story Coverage
- **S2:** Stop and stop-limit entry, trade trigger, triggered entry, cancel of an armed stop, and the worked trace below.
- **S1:** already accepted in prototype v1.
- **S3–S7:** later versions.

## Decisions Used
- **D5:** A stop waits off the book until a trade prints at or through the stop price. A stop-limit then enters as a limit order. A stop then matches at any available price and does not rest.
- **D21 [P7]:** `add_stop(id, side, stop_price, qty)` and `add_stop_limit(id, side, stop_price, limit_price, qty, time_in_force)`. `[Domain Best-Practice Default]`
- **D22 [P2]:** A buy stop triggers when a trade prints at or above its stop price. A sell stop triggers when a trade prints at or below its stop price. `[Domain Best-Practice Default]`
- **D23 [P2]:** A triggered stop-limit uses the time in force supplied on `add_stop_limit`. A `GTC` remainder can rest as a normal limit order. `[Domain Best-Practice Default]`
- **D24 [P6]:** A triggered stop that finds no opposite-side quantity matches nothing, does not rest, and cancels the unfilled quantity. `[Domain Best-Practice Default]`
- **D25 [P6]:** Cancel removes an armed stop and emits `Cancelled` for its full quantity. `[Domain Best-Practice Default]`

## Diagrams
- [Architecture](mockup/limit_order_book_advanced_arch_v2.svg)
- [Stop flow](mockup/limit_order_book_advanced_flow_v2.svg)
- [Stop states](mockup/limit_order_book_advanced_state_v2.svg)
- [Armed-stop layout](mockup/limit_order_book_advanced_memory_v2.svg)
- [Worked trace](mockup/limit_order_book_advanced_trace_v2.svg)

## Gate Coverage

### P1 — Component boundaries
The caller talks to `PooledOrderBook`. Armed stops live beside the visible book and are not part of depth. `OrderBook` stays unchanged. S1 iceberg behavior stays.

### P2 — Critical path
`add_stop` or `add_stop_limit` stores an armed stop. A later trade checks armed stops in arrival order. A buy stop triggers at or above its stop price. A sell stop triggers at or below its stop price. A triggered stop-limit enters as a limit order at its limit price. A triggered stop matches at any available price and does not rest.

### P3 — State lifecycle
A stop is rejected, armed, cancelled, or triggered. A triggered stop-limit then follows the normal limit-order path. A triggered stop ends filled or cancelled.

### P4 — Memory layout
An armed stop keeps id, side, stop price, quantity, and, for a stop-limit, limit price and time in force. It is absent from `depth` and from resting `find_order` until it triggers. Exact query of an armed stop waits for `/specify`.

### P5 — Concurrency
One caller thread. Trigger evaluation runs inside the command that printed the trade.

### P6 — Error paths
A non-positive stop price or quantity is rejected and the book is unchanged. Cancel of an unknown id stays `UnknownOrderId`. A triggered stop with an empty opposite side cancels its unfilled quantity.

### P7 — Interface
The two new methods return the existing `CommandResult`. Reject names wait for `/specify`.

### P8 — Traceability
S2 is covered by the five v2 diagrams and the trace. This prototype is submitted on `approval-for-raw-design`.

## Worked Trace
The book is `PooledOrderBook::create(4, 6, 90, 110, Direct)`.

1. Sell `#1` at `101` for `5`, `GTC` rests.
2. Buy stop `#2`, stop price `101`, quantity `2`. The stop is armed and does not appear in ask depth.
3. Buy `#3` at `100` for `1` does not trade. The stop stays armed.
4. Buy `#4` at `101` for `1` trades at `101`. The buy stop triggers, matches `2` at the maker price, and does not rest.
5. Sell stop-limit `#5`, stop price `100`, limit price `100`, quantity `2`, `GTC`. A later trade at or below `100` triggers it, and a `GTC` remainder can rest at `100`.
6. Cancel of an armed stop emits `Cancelled` for the full quantity and leaves the visible book unchanged.
7. A triggered stop with no opposite quantity cancels its unfilled quantity and does not rest.

## Out of Scope for this version
- Self-trade prevention, auctions, routing, and risk limits.
- Changing `OrderBook`.
- Locking reject names.
