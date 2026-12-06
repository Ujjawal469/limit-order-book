# Prototype v2: S2 IOC, FOK, and PostOnly

## Status
Accepted. Merged to `main` by https://github.com/Ujjawal469/limit-order-book/pull/3 at `6d726f764b1c`. This version covers **S2 only**. It does not replace v1. S3, S4, and S5 are not in these diagrams.

## Epic Reference
`pre-prototype/limit_order_book_epic.md`

## Story Coverage
- **S1:** unchanged. Its accepted walkthrough is `prototype/limit_order_book_prototype_v1.md`.
- **S2:** architecture, add flow, order states, memory layout, and the worked trace below.
- **S3–S5:** no diagram in v2.

## Decisions Used
- **D2:** price-time priority at the maker price. No `Market` order.
- **D3:** an accepted id is never reusable. A rejected id is not stored.
- **D4:** one caller thread. The S1 containers stay.
- **D7 / D8:** one sequence number beside an ordered event list. The same counter as S1. The first add on a new book is still sequence `1`.
- **D12:** a full fill emits no `Cancelled`. S2 keeps that for a complete IOC fill and for a successful FOK.
- **D14 [P2]:** A valid IOC emits `Accepted` for the original quantity, then one `Trade` per fill, then `Cancelled` for any unfilled remainder, including the whole quantity when nothing matches. The id is accepted and cannot be reused. The order never rests. User choice.

## Diagrams
- [Architecture](mockup/limit_order_book_arch_v2.svg) — P1, P5, P7
- [Add flow](mockup/limit_order_book_flow_v2.svg) — P2, P6
- [Order states](mockup/limit_order_book_state_v2.svg) — P3
- [Memory layout](mockup/limit_order_book_memory_v2.svg) — P4
- [Worked trace](mockup/limit_order_book_trace_v2.svg) — P2, with the eight adds in numbers

## Gate Coverage

### P1 — Component boundaries
One `OrderBook` on the caller's thread. `add` still validates, matches, and rests. IOC, FOK, and PostOnly are branches inside that call. There is no second matcher, no network, and no new module.

### P2 — Critical path
After the sequence number and the three S1 rejects:

- **IOC.** Emit `Accepted` for the original quantity and store the id. Match what crosses, at the maker price, oldest order first inside a price. Append one `Trade` per fill. If quantity remains, append `Cancelled` for that remainder. If nothing remains, do not append `Cancelled`. Do not rest in either case.
- **FOK.** Before any trade and before `Accepted`, sum the resting quantity at crossing prices. If it is smaller than the order, return one `Rejected` / `FokInsufficientLiquidity` and leave the book unchanged. If it is enough, emit `Accepted` and fill the whole order. Do not rest. Do not emit `Cancelled`.
- **PostOnly.** If a buy is at or above the best ask, or a sell is at or below the best bid, return one `Rejected` / `PostOnlyWouldCross` and leave the book unchanged. Otherwise emit `Accepted` and rest at the tail of that price. An empty opposite side does not cross. There is no trade.

A GTC add is still the v1 path.

### P3 — States
- **Rejected.** Terminal. The id is not stored. This covers the three S1 rejects, a FOK without enough size, and a PostOnly that would trade.
- **Resting.** In a FIFO level with remaining quantity greater than 0. A PostOnly that does not cross enters this state. An IOC never does. A FOK never does.
- **Closed, not resting.** The id was accepted. Remaining quantity is 0. Cancelled quantity is 0 after a full fill. Cancelled quantity is greater than 0 after an IOC remainder, including a zero-fill IOC. The order is not in the resting index.

S2 does not cancel a resting order and does not modify one. Those stay in S3.

### P4 — Memory
The S1 layout is unchanged: bids highest-first, asks lowest-first, a FIFO list per level, a resting index of orders still in a level, and the set of accepted ids.

An order’s cancelled quantity, which S1 left at 0, is what an IOC remainder writes. Filled plus remaining plus cancelled equals the original quantity. A cancelled IOC id is in the accepted set and not in the resting index. A failed FOK and a crossing PostOnly insert nothing.

### P5 — Concurrency
One caller thread. The caller waits until `add` returns. The FOK size check and the following fill are on that same call, with no lock, queue, or second thread between them. The IOC match and its `Cancelled` event are on that same call.

### P6 — Rejects
Before `Accepted` and before any book change:

| Condition | Result |
|---|---|
| `qty == 0` | `Rejected` / `InvalidQuantity` |
| `price <= 0` | `Rejected` / `InvalidPrice` |
| id already accepted | `Rejected` / `DuplicateOrderId` |
| `FOK` and crossing size is too small | `Rejected` / `FokInsufficientLiquidity` |
| `PostOnly` and the price would trade | `Rejected` / `PostOnlyWouldCross` |

The sequence number is still returned. The id from any of these rejects is not stored. An IOC is not in this table: once it passes the three S1 checks it is accepted, and a later cancel of its remainder is not a reject.

### P7 — API for S2
```text
CommandResult add(OrderId id, Side side, Price price, Quantity qty, TimeInForce tif)

CommandResult
  sequence
  events    ordered vector
```

S2 calls this with `IOC`, `FOK`, or `PostOnly`. Event fields used here:

- `Accepted(order_id, side, price, qty, time_in_force)` with the original quantity
- `Rejected(order_id, reason)`
- `Trade(maker_id, taker_id, taker_side, price, qty, maker_remaining, taker_remaining)` with the maker's price
- `Cancelled(order_id, cancelled_qty)` for an IOC remainder only

No new command is added. Cancel, Modify, and the read-only queries stay out of this version.

### P8 — Traceability
S2 is mapped by the five files in `prototype/mockup/` named `limit_order_book_*_v2.svg`. S1 stays on the v1 files. S3–S5 are intentionally absent, so this version is not the prototype for the whole epic.

## Worked Trace
The picture is `mockup/limit_order_book_trace_v2.svg`.

| Step | Command | Result |
|---|---|---|
| 1 | Sell #1, 100 x 20, GTC | Rests at 100. |
| 2 | Sell #2, 105 x 40, GTC | Rests at 105. Best ask is 100. |
| 3 | Buy #3, 100 x 50, IOC | `Accepted`, trade 20 at 100 against #1, `Cancelled` 30. #3 does not rest. Ask 105 remains. |
| 4 | Buy #4, 105 x 50, FOK | `FokInsufficientLiquidity`. Book unchanged. #4 is not stored. |
| 5 | Buy #5, 105 x 40, FOK | `Accepted`, trade 40 at 105 against #2. No `Cancelled`. The book is empty. |
| 6 | Sell #6, 110 x 15, PostOnly | `Accepted` only. #6 rests at 110. |
| 7 | Buy #7, 110 x 10, PostOnly | `PostOnlyWouldCross`. #6 is unchanged. #7 is not stored. |
| 8 | Buy #8, 100 x 12, IOC | `Accepted`, then `Cancelled` 12. No trade. #8 does not rest. |

After step 8 the only resting order is #6 at 110 for 15. Accepted ids are #1, #2, #3, #5, #6, and #8. #3 has filled 20 and cancelled 30. #8 has cancelled 12. The eight adds use sequences 1 through 8.
