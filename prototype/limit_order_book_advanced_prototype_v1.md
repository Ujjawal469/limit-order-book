# Prototype v1: E4-S1 Iceberg and Reserve

## Status
In review as pull request 25: https://github.com/Ujjawal469/limit-order-book/pull/25. This version covers **Epic 4 S1 only**. It does not replace Epic 1 prototype v1 through v5, Epic 2 prototype v1 through v6, or Epic 3 prototype v1 through v5.

## Epic Reference
`pre-prototype/limit_order_book_advanced_epic.md`

## Story Coverage
- **S1:** Iceberg and reserve entry, display matching, tail replenishment, display-only queries, cancel of the full remainder, and the worked trace below.
- **S2:** not in this version. Stop and stop-limit come later.
- **S3:** not in this version. Self-trade prevention comes later.
- **S4:** not in this version. Auction uncrossing comes later.
- **S5:** not in this version. Multi-instrument routing comes later.
- **S6:** not in this version. Pre-trade risk limits come later.
- **S7:** not in this version. The GoogleTest suite comes later.

## Decisions Used
- **D2:** New commands run on `PooledOrderBook`. `OrderBook` stays unchanged.
- **D4:** When the display slice is fully filled, replenish the display quantity from the reserve and place the new slice at the tail.
- **D10:** The command stays synchronous on the caller thread.
- **D15 [P7]:** `add_iceberg(id, side, price, display_qty, total_qty, time_in_force)` returns the existing `CommandResult`. User choice.
- **D16 [P4]:** `depth` and `find_order` show only the current display quantity. The hidden reserve stays out of those queries until it is replenished. User choice.
- **D17 [P2]:** The full total quantity can match. Only an unfilled display quantity rests. User choice.
- **D18 [P6]:** Reject when display quantity is `0`, total quantity is `0`, or display quantity is greater than total quantity. Existing price, duplicate-id, and time-in-force rejects still apply. User choice.
- **D19 [P2]:** An iceberg may use `GTC`, `IOC`, `FOK`, or `PostOnly`. Only a `GTC` remainder can rest as an iceberg. User choice.
- **D20 [P6]:** Cancel removes the display slice and the hidden reserve, and emits `Cancelled` for the full remaining quantity. User choice.

## Diagrams
- [Architecture](mockup/limit_order_book_advanced_arch_v1.svg) — P1, P5, P7
- [Iceberg flow](mockup/limit_order_book_advanced_flow_v1.svg) — P2, P6
- [Iceberg states](mockup/limit_order_book_advanced_state_v1.svg) — P3
- [Display and reserve layout](mockup/limit_order_book_advanced_memory_v1.svg) — P4
- [Worked trace](mockup/limit_order_book_advanced_trace_v1.svg) — P2, with the numbered steps below

## Gate Coverage

### P1 — Component boundaries
The caller talks to `PooledOrderBook`. `add_iceberg` is a new method on that book. Existing `add`, `cancel`, `modify`, and queries stay. `OrderBook` stays beside the book and is not modified. Stops, self-trade prevention, auctions, routing, and risk limits are later stories.

### P2 — Critical path
The caller submits `add_iceberg`. The book checks the iceberg quantities, then the existing add checks. The full total quantity can match by price-time at the maker price. A `GTC` remainder rests only its display quantity. When a later trade fully fills that display slice and reserve remains, the book replenishes the display quantity, or the smaller remaining reserve, and places that slice at the tail of the price level.

### P3 — State lifecycle
An iceberg is rejected, or accepted. An accepted iceberg may trade immediately. A `GTC` remainder rests with a visible display and a hidden reserve. A partial fill of the display leaves the same slice in place. A full fill of the display replenishes from the reserve and moves the new slice to the tail. When display and reserve are both gone, the order leaves the book. Cancel removes both the display and the reserve.

### P4 — Memory layout
The resting iceberg keeps order id, side, price, display quantity, hidden reserve, and the original total. Visible remaining quantity is the display quantity. Hidden reserve is not part of `depth` or `find_order`. Price stays integer ticks. Quantity stays an unsigned integer.

### P5 — Concurrency
S1 is one caller thread. The command runs to completion before the next call. The Epic 3 pipeline is unchanged and does not carry `add_iceberg`.

### P6 — Error paths
Display quantity `0`, total quantity `0`, or display quantity greater than total quantity rejects the iceberg and leaves the book unchanged. A non-positive price, a duplicate id, and an invalid time in force keep the existing rejects. A crossing `PostOnly` iceberg is rejected and leaves the book unchanged. A `FOK` iceberg that cannot fill its total quantity is rejected and leaves the book unchanged. Cancel of an unknown id stays `UnknownOrderId`.

### P7 — Interface
`add_iceberg` takes order id, side, price, display quantity, total quantity, and time in force. It returns the existing `CommandResult` and event list. `cancel` of a resting iceberg cancels the full remaining quantity. Exact reject names for the new quantity checks wait for `/specify`.

### P8 — Traceability
S1 is covered by the five diagrams and the trace. S2 through S7 are named as later versions. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The book is `PooledOrderBook::create(4, 5, 90, 110, Direct)`. The first command is sequence `1`.

1. `add_iceberg` sell `#1` at `100`, display `4`, total `10`, `GTC`. Sequence `1`. Display `4` rests. Hidden reserve is `6`. The ask depth at `100` shows quantity `4`.
2. Buy `#2` at `100` for `4`, `GTC`. Sequence `2`. The display slice of `#1` fills. `#1` replenishes display `4` from the reserve and joins the tail. Hidden reserve is `2`. Ask depth at `100` shows quantity `4`.
3. Buy `#3` at `100` for `2`, `GTC`. Sequence `3`. The display of `#1` falls to `2`. No replenishment occurs, because the display slice is not fully filled. Hidden reserve stays `2`.
4. Buy `#4` at `100` for `2`, `GTC`. Sequence `4`. The display slice fills. `#1` replenishes the remaining reserve `2` and joins the tail. Hidden reserve is `0`.
5. Cancel `#1`. Sequence `5`. `Cancelled` reports quantity `2`, the full remaining quantity. The book is empty.
6. `add_iceberg` with display `5` and total `3` is rejected. The book is unchanged.
7. `add_iceberg` with display `0` is rejected. The book is unchanged.
8. A `PostOnly` iceberg that would cross is rejected. The book is unchanged.
9. An `IOC` iceberg matches its total quantity and does not rest a reserve.
10. `find_order` of a resting iceberg returns the current display quantity. It does not return the hidden reserve.

## Out of Scope for this version
- Changing `OrderBook`.
- Stop orders, self-trade prevention, auctions, multi-instrument routing, and risk limits.
- Carrying `add_iceberg` on the Epic 3 pipeline.
- Locking the new reject names.
- Benchmarks.
