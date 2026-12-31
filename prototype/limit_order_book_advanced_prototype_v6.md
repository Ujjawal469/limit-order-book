# Prototype v6: E4-S6 Pre-Trade Risk Limits

## Status
Accepted. Pull request 30 merged to `main` at `9a14af4`. This version covers **Epic 4 S6 only**. It does not replace prototype v1, v2, v3, v4, or v5.

Pull request: https://github.com/Ujjawal469/limit-order-book/pull/30

## Epic Reference
`pre-prototype/limit_order_book_advanced_epic.md`

## Story Coverage
- **S6:** Pre-trade risk limits. A caller-set maximum order quantity, maximum notional, or price collar rejects a breaching order and leaves the book unchanged.
- **S1–S5:** already accepted in earlier versions.
- **S7:** later version.

## Decisions Used
- **D8:** Caller-set maximum order quantity, maximum notional, and price collar. A breach rejects the order and leaves the book unchanged. User choice `qty_notional_collar`.
- **D11:** New methods on `PooledOrderBook`. User choice `book_methods`.
- **D41 [P1]:** Setters live on `PooledOrderBook`. `InstrumentRouter` forwards them with a leading instrument id. User choice.
- **D42 [P7]:** Current create signatures stay. Limits are set after create. User choice.
- **D43 [P2]:** The price collar uses the last trade price on that book. If no trade has printed, the collar check is skipped. User choice.
- **D44 [P6]:** Reject names are `MaxQuantityExceeded`, `MaxNotionalExceeded`, and `PriceOutsideCollar`. User choice.
- **D45 [P6]:** Risk checks run after `InvalidQuantity`, `InvalidPrice`, `DuplicateOrderId`, and `InvalidTimeInForce`, then the window and capacity checks. User choice.
- **D46 [P2]:** `add`, `add_iceberg` using total quantity, `add_stop`, `add_stop_limit`, and `modify` are checked. Cancel, `start_auction`, and `uncross` are not checked. User choice.
- **D47 [P3]:** A limit of `0` disables that check. A new book starts with all three checks off. User choice.
- **D48 [P7]:** The setter is `set_risk_limits(max_quantity, max_notional, price_collar)` and returns `CommandResult`. `[Domain Best-Practice Default]`
- **D49 [P2]:** The collar is an absolute tick distance. A checked price outside `last_trade ± collar` is `PriceOutsideCollar`. `[Domain Best-Practice Default]`
- **D50 [P2]:** Notional is the integer product of the checked price and the checked quantity. An iceberg uses total quantity. A stop uses the stop price. A stop-limit uses the limit price. Modify uses the new price and new quantity. `[Domain Best-Practice Default]`
- **D51 [P6]:** A risk reject consumes one sequence and leaves the book unchanged. `[Domain Best-Practice Default]`
- **D52 [P6]:** A router `set_risk_limits` for an unknown instrument returns sequence `0` and `UnknownInstrument`. `[Domain Best-Practice Default]`

## Diagrams
- [Architecture](mockup/limit_order_book_advanced_arch_v6.svg)
- [Risk flow](mockup/limit_order_book_advanced_flow_v6.svg)
- [Risk states](mockup/limit_order_book_advanced_state_v6.svg)
- [Risk layout](mockup/limit_order_book_advanced_memory_v6.svg)
- [Worked trace](mockup/limit_order_book_advanced_trace_v6.svg)

## Gate Coverage

### P1 — Component boundaries
The caller sets limits on `PooledOrderBook`, or on one instrument through `InstrumentRouter`. Each book stores its own limits and last trade price. `OrderBook` stays unchanged. S1–S5 behavior stays when every limit is `0`.

### P2 — Critical path
`set_risk_limits` stores the three limits. A checked command first runs the existing quantity, price, duplicate-id, and time-in-force rejects. Then quantity, notional, and collar are checked. A breach rejects and leaves the book unchanged. A passing order continues to the window and capacity checks and then to the existing S1–S5 behavior.

### P3 — State lifecycle
A new book has all three limits at `0`, so the checks are off. `set_risk_limits` replaces all three values. A later setter can turn a check off again by storing `0`. The last trade price updates only when a trade prints.

### P4 — Memory layout
Each book stores `max_quantity`, `max_notional`, `price_collar`, and the last trade price. The router does not keep a second copy of those limits.

### P5 — Concurrency
One caller thread. Setting limits and checking an order run on that thread.

### P6 — Error paths
A quantity breach is `MaxQuantityExceeded`. A notional breach is `MaxNotionalExceeded`. A collar breach is `PriceOutsideCollar`. The first failing risk check wins, in that order. The book stays unchanged. An unknown router instrument stays `UnknownInstrument`.

### P7 — Interface
- `set_risk_limits(max_quantity, max_notional, price_collar)` on `PooledOrderBook`
- `set_risk_limits(instrument_id, max_quantity, max_notional, price_collar)` on `InstrumentRouter`

Both return the existing `CommandResult`. Create signatures stay unchanged.

### P8 — Traceability
S6 is covered by the five v6 diagrams and the trace. This prototype is submitted on `approval-for-raw-design`.

## Worked Trace
The book is `PooledOrderBook::create(8, 8, 90, 110, Direct)`.

1. `set_risk_limits(5, 1000, 2)` stores the three limits.
2. Sell `#1` at `100` for `3` rests. No trade has printed, so the collar check is skipped.
3. Buy `#2` at `100` for `3` trades at `100`. The last trade price is `100`.
4. Buy `#3` at `100` for `6` is `MaxQuantityExceeded`. The book stays unchanged.
5. Buy `#4` at `103` for `4` is `PriceOutsideCollar`, because `103` is more than `2` ticks from `100`. The book stays unchanged.
6. Buy `#5` at `101` for `4` rests. Quantity `4`, notional `404`, and collar distance `1` all pass.

## Out of Scope for this version
- Changing `OrderBook`.
- Risk checks on cancel, `start_auction`, or `uncross`.
- S7 suite shape.
