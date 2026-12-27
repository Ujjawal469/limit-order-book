# Prototype v4: E4-S4 Opening and Closing Auction Uncrossing

## Status
Accepted. Pull request 28 merged to `main` at `88cf539`. This version covers **Epic 4 S4 only**. It does not replace prototype v1, v2, or v3.

Pull request: https://github.com/Ujjawal469/limit-order-book/pull/28

## Epic Reference
`pre-prototype/limit_order_book_advanced_epic.md`

## Story Coverage
- **S4:** Opening and closing auction uncrossing at the price that maximizes executable quantity.
- **S1–S3:** already accepted in earlier versions.
- **S5–S7:** later versions.

## Decisions Used
- **D7:** The uncross price maximizes executable quantity. A tie uses the price closest to the reference price, then the higher price. Opening and closing auctions both use this rule. User choice `max_volume`.
- **D31 [P7]:** `start_auction(kind, reference_price)` and `uncross()`, where `kind` is Opening or Closing. User choice.
- **D32 [P2]:** While an auction is open, incoming orders rest and do not match until uncross. User choice.
- **D33 [P2]:** The reference price is supplied on `start_auction`. User choice.
- **D34 [P2]:** During the uncross, a same-participant pair is skipped and matching continues with the next eligible orders. User choice.
- **D35 [P3]:** After the uncross, unmatched quantity stays resting for continuous trading. User choice.

## Diagrams
- [Architecture](mockup/limit_order_book_advanced_arch_v4.svg)
- [Auction flow](mockup/limit_order_book_advanced_flow_v4.svg)
- [Auction states](mockup/limit_order_book_advanced_state_v4.svg)
- [Auction layout](mockup/limit_order_book_advanced_memory_v4.svg)
- [Worked trace](mockup/limit_order_book_advanced_trace_v4.svg)

## Gate Coverage

### P1 — Component boundaries
The caller talks to `PooledOrderBook`. The auction state lives on that book. `OrderBook` stays unchanged. S1–S3 behavior stays while no auction is open.

### P2 — Critical path
`start_auction` opens an opening or closing auction and stores the caller reference price. Incoming orders rest without continuous matching. `uncross` chooses the price with the maximum executable quantity, breaks a tie by closeness to the reference price and then by the higher price, prints trades at that price, and returns the book to continuous trading.

### P3 — State lifecycle
The book is in continuous trading, an open auction, or the uncross of that auction. After uncross, unmatched quantity remains resting and continuous matching resumes.

### P4 — Memory layout
The book keeps whether an auction is open, the auction kind, and the reference price. Resting orders keep their existing fields, including an optional participant id.

### P5 — Concurrency
One caller thread. Start, rest, and uncross run on that thread.

### P6 — Error paths
Existing order rejects stay. Exact reject names for starting an auction while one is open, or uncrossing when none is open, wait for `/specify`. A non-positive reference price is rejected.

### P7 — Interface
- `start_auction(kind, reference_price)`
- `uncross()`

Both return the existing `CommandResult`. Auction kind is Opening or Closing.

### P8 — Traceability
S4 is covered by the five v4 diagrams and the trace. This prototype is submitted on `approval-for-raw-design`.

## Worked Trace
The book is `PooledOrderBook::create(8, 8, 90, 110, Direct)`.

1. `start_auction(Opening, 100)` opens the auction.
2. Buy `#1` at `102` for `10` rests and does not trade.
3. Sell `#2` at `99` for `6` rests and does not trade.
4. Sell `#3` at `101` for `6` rests and does not trade.
5. `uncross` finds maximum executable quantity `10` at prices `101` and `102`. Price `101` is closer to the reference `100`, so the uncross price is `101`. Trades print at `101` for quantity `10`.
6. Unmatched quantity stays resting. Continuous matching resumes.
7. A closing auction uses the same uncross rule.

## Out of Scope for this version
- Multi-instrument routing and risk limits.
- Changing `OrderBook`.
- Locking reject names.
