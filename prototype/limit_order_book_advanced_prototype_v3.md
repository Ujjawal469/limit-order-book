# Prototype v3: E4-S3 Self-Trade Prevention

## Status
Accepted. Pull request 27 merged to `main` at `d4683e0`. This version covers **Epic 4 S3 only**. It does not replace prototype v1 or v2.

Pull request: https://github.com/Ujjawal469/limit-order-book/pull/27

## Epic Reference
`pre-prototype/limit_order_book_advanced_epic.md`

## Story Coverage
- **S3:** Self-trade prevention. A same-participant resting order is cancelled and the incoming order continues.
- **S1 and S2:** already accepted in prototype v1 and v2.
- **S4–S7:** later versions.

## Decisions Used
- **D6:** When an incoming order would trade with a resting order from the same participant, the resting order is cancelled and the incoming order continues. User choice `cancel_resting`.
- **D26 [P7]:** Keep the current `add`, `add_iceberg`, `add_stop`, and `add_stop_limit` signatures, and add overloads that also take a `participant_id`. User choice.
- **D27 [P4]:** The participant id is `uint64_t`, the same width as `OrderId`. User choice.
- **D28 [P6]:** An order entered without a participant id does not participate in self-trade prevention. User choice.
- **D29 [P2]:** A same-participant resting iceberg is cancelled in full, display plus hidden reserve, and the incoming order continues. User choice.
- **D30 [P2]:** A triggered stop or stop-limit applies the same self-trade rule as a normal incoming order. User choice.

## Diagrams
- [Architecture](mockup/limit_order_book_advanced_arch_v3.svg)
- [Self-trade flow](mockup/limit_order_book_advanced_flow_v3.svg)
- [Self-trade states](mockup/limit_order_book_advanced_state_v3.svg)
- [Participant layout](mockup/limit_order_book_advanced_memory_v3.svg)
- [Worked trace](mockup/limit_order_book_advanced_trace_v3.svg)

## Gate Coverage

### P1 — Component boundaries
The caller talks to `PooledOrderBook`. Participant ids live on accepted orders inside that book. `OrderBook` stays unchanged. S1 iceberg behavior and S2 stop behavior stay, except that a triggered stop now applies the S3 self-trade rule when both orders carry a participant id.

### P2 — Critical path
An entry overload stores the participant id. Before a trade with a resting order, the book compares participant ids. If both ids are present and equal, the resting order is cancelled in full and the incoming order continues to the next resting order. A different participant, or a missing participant id, matches as before.

### P3 — State lifecycle
A resting order is either matched, left resting, or cancelled by self-trade prevention. A self-trade cancel is terminal for that resting order. The incoming order may still trade, rest, or cancel under its own time in force.

### P4 — Memory layout
An accepted order may keep an optional `uint64_t` participant id. An armed stop keeps the same optional participant id until it triggers. Depth does not show the participant id.

### P5 — Concurrency
One caller thread. Self-trade checks run inside the command that would otherwise trade.

### P6 — Error paths
Existing quantity, price, duplicate-id, time-in-force, window, and capacity rejects stay. A missing participant id is not a reject. Self-trade prevention does not reject the incoming order.

### P7 — Interface
The new overloads are:
- `add(id, side, price, qty, time_in_force, participant_id)`
- `add_iceberg(id, side, price, display_qty, total_qty, time_in_force, participant_id)`
- `add_stop(id, side, stop_price, qty, participant_id)`
- `add_stop_limit(id, side, stop_price, limit_price, qty, time_in_force, participant_id)`

Each returns the existing `CommandResult`. The earlier signatures stay and do not participate in self-trade prevention.

### P8 — Traceability
S3 is covered by the five v3 diagrams and the trace. This prototype is submitted on `approval-for-raw-design`.

## Worked Trace
The book is `PooledOrderBook::create(4, 8, 90, 110, Direct)`.

1. Sell `#1` at `100` for `5`, `GTC`, participant `7` rests.
2. Sell `#2` at `100` for `3`, `GTC`, participant `8` rests behind `#1`. Ask depth at `100` is `8`.
3. Buy `#3` at `100` for `4`, `GTC`, participant `7`. Resting `#1` is the same participant, so `#1` is cancelled for `5`. Buy `#3` continues and trades `3` with `#2`. The remainder `1` rests as a buy at `100`.
4. A later order entered without a participant id matches a resting order normally, even if that resting order has a participant id.
5. A same-participant resting iceberg is cancelled for its display plus hidden reserve.
6. A triggered stop with a participant id cancels a same-participant resting order and then continues.

## Out of Scope for this version
- Opening and closing auctions, including self-trade during an uncross.
- Multi-instrument routing and risk limits.
- Changing `OrderBook`.
- Locking reject names.
