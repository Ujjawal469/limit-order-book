# Prototype v3: S3 Cancel and Modify

## Status
Accepted. Merged to `main` by https://github.com/Ujjawal469/limit-order-book/pull/5 at `1538d41`. This version covers **S3 only**. It does not replace v1 or v2. S4 and S5 are not in these diagrams.

## Epic Reference
`pre-prototype/limit_order_book_epic.md`

## Story Coverage
- **S1:** unchanged. Its accepted walkthrough is `prototype/limit_order_book_prototype_v1.md`.
- **S2:** unchanged. Its accepted walkthrough is `prototype/limit_order_book_prototype_v2.md`.
- **S3:** architecture, cancel and modify flow, order states, memory layout, and the worked trace below.
- **S4–S5:** no diagram in v3.

## Decisions Used
- **D3:** an accepted id is never reusable. Cancel does not remove it from the accepted set. A filled modify does not either.
- **D4:** one caller thread. Cancel finds a resting order in average O(1) time through the existing index.
- **D5:** `new_qty == 0` is a reject, not a cancel. The book is unchanged.
- **D7 / D8:** one sequence number beside an ordered event list. Cancel and Modify use the same counter as add. The first command on a new book is sequence `1`. A reject still consumes one sequence.
- **D12:** a full fill emits no `Cancelled`. A crossing modify keeps that rule.
- **D15 [P2]:** A modify that keeps the same price and the same remaining quantity emits one `Modified` event with priority preserved. The book is otherwise unchanged. User choice.
- **D16 [P4]:** Filled quantity stays, except when a later trade on that same modify increases it. A decrease adds the difference to cancelled and leaves initial unchanged. An increase adds the difference to initial and leaves cancelled unchanged. Modify emits no `Cancelled` event. User choice.
- **D17 [P2]:** A crossing modify emits `Modified` with priority lost, then one `Trade` per fill at the maker price. A remainder rests at the tail of the new price. A full fill does not rest and emits no `Cancelled`. User choice.
- **D18 [P6]:** Modify checks run in order. `new_qty == 0` is `InvalidQuantity`. Then `new_price <= 0` is `InvalidPrice`. Then an id that is not resting is `UnknownOrderId`. Each reject leaves the book unchanged. User choice.

`old_qty` and `new_qty` on `Modified` are remaining quantities. `new_qty` is the remaining quantity after the amendment and before any trade on that command.

## Diagrams
- [Architecture](mockup/limit_order_book_arch_v3.svg) — P1, P5, P7
- [Cancel and modify flow](mockup/limit_order_book_flow_v3.svg) — P2, P6
- [Order states](mockup/limit_order_book_state_v3.svg) — P3
- [Memory layout](mockup/limit_order_book_memory_v3.svg) — P4
- [Worked trace](mockup/limit_order_book_trace_v3.svg) — P2, with the numbered commands below

## Gate Coverage

### P1 — Component boundaries
One `OrderBook` on the caller's thread. `cancel` and `modify` use the resting index that `add` already maintains. There is no second matcher, no network, and no new module. `add` is unchanged.

### P2 — Critical path
The sequence number is taken before the checks.

- **Cancel.** If the id is not resting, return one `Rejected` / `UnknownOrderId` and leave the book unchanged. Otherwise unlink that order, subtract its remaining quantity from the level, and erase the level if it is empty. Cancelled quantity increases by that remaining quantity. Remaining becomes `0`. Filled quantity stays. Emit one `Cancelled` event for that remaining quantity. The id stays accepted.
- **Modify, same price, new remaining less than or equal to the old remaining.** The order stays in its FIFO place. Priority preserved is true. If the new remaining is smaller, cancelled quantity increases by the difference and initial quantity stays. If it is equal, the quantity fields stay as they are. Emit one `Modified` event. There is no trade and no `Cancelled` event.
- **Modify, larger remaining, or any new price.** Priority preserved is false. The order leaves its old place. Apply the quantity rule from D16, then match if the new price crosses. Matching is the S1 rule: a buy takes asks at or below the new price, lowest first; a sell takes bids at or above the new price, highest first; the head of a level is first; the trade price is the maker price. A remainder rests at the tail of the new price with no further event. A full fill does not rest and emits no `Cancelled`. The event list is `Modified`, then one `Trade` per fill.
- A resting `PostOnly` whose new price would trade uses that same match. It is not rejected with `PostOnlyWouldCross`.

### P3 — States
- **Resting.** Remaining quantity is greater than `0` and the order is in a level. A same-place modify stays here. A move that does not fully fill stays here, at the tail of the target price.
- **Closed by Cancel.** Not resting. The id stays accepted. Remaining is `0`. Cancelled quantity includes the quantity that was still resting.
- **Closed by a full fill.** A crossing modify traded the whole amended size. Not resting. No `Cancelled` event. The id stays accepted.
- **Rejected command.** The book does not change. An id that is not resting cannot be cancelled or modified.

### P4 — Memory
The S1 layout is unchanged: bids highest-first, asks lowest-first, a FIFO list per level, a resting index, and the set of accepted ids.

Cancel and Modify find the FIFO node through the resting index. A same-place modify keeps that node and lowers its remaining quantity in place. A move removes the node and inserts it at the tail of the target level, or does not insert it when the match leaves remaining `0`. The accepted set does not lose the id.

Filled plus remaining plus cancelled equals initial after the command returns.

### P5 — Concurrency
One caller thread. The caller waits until `cancel` or `modify` returns. The lookup, the unlink, and any match are on that same call. There is no lock, queue, or second thread between them.

### P6 — Rejects
The book does not change.

| Command | Condition | Result |
|---|---|---|
| `cancel` | id is not resting | `Rejected` / `UnknownOrderId` |
| `modify` | `new_qty == 0` | `Rejected` / `InvalidQuantity` |
| `modify` | `new_price <= 0`, and the quantity was not `0` | `Rejected` / `InvalidPrice` |
| `modify` | id is not resting, and the two checks above passed | `Rejected` / `UnknownOrderId` |

An id that was never accepted, an id that already filled, and an id that was already cancelled are all not resting. They use `UnknownOrderId`. A zero quantity is not a cancel.

### P7 — API for S3
```text
CommandResult cancel(OrderId id)
CommandResult modify(OrderId id, Price new_price, Quantity new_qty)

CommandResult
  sequence
  events    ordered vector
```

Event fields used here:

- `Cancelled(order_id, cancelled_qty)` with the remaining quantity removed from the book
- `Modified(order_id, old_price, new_price, old_qty, new_qty, priority_preserved)` with old and new remaining quantities
- `Trade(maker_id, taker_id, taker_side, price, qty, maker_remaining, taker_remaining)` with the maker's price
- `Rejected(order_id, reason)` with `InvalidQuantity`, `InvalidPrice`, or `UnknownOrderId`

`priority_preserved` is true only when the order stays in place. Queries stay out of this version.

### P8 — Traceability
S3 is mapped by the five files in `prototype/mockup/` named `limit_order_book_*_v3.svg`. S1 stays on the v1 files. S2 stays on the v2 files. S4 and S5 are intentionally absent.

## Worked Trace
The picture is `mockup/limit_order_book_trace_v3.svg`. One fresh book. Each step is the next sequence number.

| Step | Command | Result |
|---|---|---|
| 1 | Buy #1, 100 x 50, GTC | `Accepted`. Rests at 100. |
| 2 | Buy #2, 100 x 30, GTC | `Accepted`. Level 100 is #1, then #2. |
| 3 | Buy #3, 100 x 20, GTC | `Accepted`. Level 100 is #1, #2, #3. |
| 4 | Cancel #3 | `Cancelled(#3, 20)`. Level 100 is #1, #2. #3 is accepted and not resting. |
| 5 | Buy #4, 100 x 10, GTC | `Accepted`. Level 100 is #1, #2, #4. |
| 6 | Cancel #2 | `Cancelled(#2, 30)`. Level 100 is #1, then #4. |
| 7 | Cancel #1 | `Cancelled(#1, 50)`. Level 100 is #4 remaining 10. |
| 8 | Modify #4 to 100 x 10 | `Modified(#4, 100, 100, 10, 10, true)`. Same place. Quantities unchanged. |
| 9 | Modify #4 to 100 x 6 | `Modified(#4, 100, 100, 10, 6, true)`. Still the only order at 100. Filled 0, remaining 6, cancelled 4, initial 10. |
| 10 | Buy #5, 100 x 15, GTC | `Accepted`. Level 100 is #4 remaining 6, then #5 remaining 15. |
| 11 | Modify #4 to 100 x 9 | `Modified(#4, 100, 100, 6, 9, false)`. Level 100 is #5, then #4. #4 initial is 13, cancelled 4, remaining 9. |
| 12 | Modify #5 to 99 x 15 | `Modified(#5, 100, 99, 15, 15, false)`. No trade. #5 rests alone at 99. Bid 100 is only #4. |
| 13 | Sell #6, 105 x 40, GTC | `Accepted`. #6 rests at 105. The bids are unchanged. |
| 14 | Modify #5 to 105 x 15 | `Modified(#5, 99, 105, 15, 15, false)`, then a trade of 15 at 105 against #6. Maker remaining 25. Taker remaining 0. No `Cancelled`. #5 does not rest. |
| 15 | Modify #4 to 105 x 4 | `Modified(#4, 100, 105, 9, 4, false)`, then a trade of 4 at 105 against #6. Maker remaining 21. Taker remaining 0. No `Cancelled`. No bid remains. |
| 16 | Modify #4 to 100 x 0 | `InvalidQuantity`. #6 is still remaining 21. |
| 17 | Modify #4 to price 0 x 5 | `InvalidPrice`. The book is unchanged. |
| 18 | Modify #4 to 100 x 5 | `UnknownOrderId`. #4 is not resting. |
| 19 | Cancel #4 | `UnknownOrderId`. The book is unchanged. |
| 20 | Cancel #99 | `UnknownOrderId`. The book is unchanged. |
| 21 | Sell #10, 110 x 10, PostOnly | `Accepted` only. Asks are #6 at 105 for 21, then #10 at 110 for 10. |
| 22 | Buy #11, 100 x 10, GTC | `Accepted`. #11 rests at 100. Best ask 105 does not cross. |
| 23 | Modify #10 to 100 x 10 | `Modified(#10, 110, 100, 10, 10, false)`, then a trade of 10 at 100 against #11. Both remainings are 0. No `Cancelled`. #10 does not rest. This is not `PostOnlyWouldCross`. |

After step 23 the only resting order is #6 at 105 for 21. There is no bid. Accepted ids are #1 through #6, #10, and #11. #4 has filled 4, cancelled 9, remaining 0, and initial 13. #10 has filled 10 and cancelled 0. #6 was not cancelled or modified.
