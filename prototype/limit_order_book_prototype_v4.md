# Prototype v4: S4 Queries and Rejections

## Status
In review. Pull request 6: https://github.com/Ujjawal469/limit-order-book/pull/6. This version covers **S4 only**. It does not replace v1, v2, or v3. Not accepted until this version is merged to `main`.

## Epic Reference
`pre-prototype/limit_order_book_epic.md`

## Story Coverage
- **S1:** unchanged. Its accepted walkthrough is `prototype/limit_order_book_prototype_v1.md`.
- **S2:** unchanged. Its accepted walkthrough is `prototype/limit_order_book_prototype_v2.md`.
- **S3:** unchanged. Its accepted walkthrough is `prototype/limit_order_book_prototype_v3.md`.
- **S4:** architecture, query and reject flow, what a query can see, where each read looks, and the worked trace below.
- **S5:** no diagram in v4. `check_invariants()` and the sanitizers stay there.

## Decisions Used
- **D3:** an accepted id is never reusable. A query does not remove an id from the accepted set. `find_order` still returns empty when that id is not resting.
- **D4:** one caller thread. A query finishes before the next call. There is no lock.
- **D6:** the reject reason for a time in force outside `GTC`, `IOC`, `FOK`, and `PostOnly` is `InvalidTimeInForce`. The user confirmed that name for this prototype.
- **D7 / D8:** a command still returns one sequence beside an ordered event list. A query is not a command, so it does not take a sequence and it does not emit an event.
- **D19 [P7]:** `best_bid()` and `best_ask()` return the price, the total quantity, and the order count, or empty when that side is empty. This replaces the price-only readers. User choice.
- **D20 [P7]:** `depth(side, 0)` returns no levels. A request larger than the book returns only the levels that exist, best first. Each level is a price, a total quantity, and an order count. Order ids are not included. User choice.
- **D21 [P6]:** On add, after quantity `0`, a non-positive price, and an already accepted id, an out-of-range time in force is `InvalidTimeInForce`. The id is not stored. The book is unchanged. User choice.

Spread is `best_ask - best_bid`, from `requirements.md`. It is empty when either side is empty.

## Diagrams
- [Architecture](mockup/limit_order_book_arch_v4.svg) — P1, P5, P7
- [Query and reject flow](mockup/limit_order_book_flow_v4.svg) — P2, P6
- [What a query can see](mockup/limit_order_book_state_v4.svg) — P3
- [Where each query reads](mockup/limit_order_book_memory_v4.svg) — P4
- [Worked trace](mockup/limit_order_book_trace_v4.svg) — P2, with the numbered commands below

## Gate Coverage

### P1 — Component boundaries
One `OrderBook` on the caller's thread. Queries are const reads on the containers `add` already maintains. There is no second book, no market-data module, and no network. Cancel, Modify, and match are unchanged. `check_invariants()` is not drawn here.

### P2 — Critical path
A query copies values out and returns. The sequence counter does not move.

- **Best bid / best ask.** An empty side returns empty. Otherwise the result is the best price, that level's total remaining quantity, and that level's order count.
- **Spread.** Empty when either side is empty. Otherwise the best ask price minus the best bid price.
- **Depth.** Walk one side from the best price toward the worst. `max_levels == 0` returns an empty list. If the side ends first, return only the levels that exist. Each level is price, total, and count.
- **Find.** An id that is not in the resting index returns empty. A resting id returns side, price, initial quantity, remaining quantity, and filled quantity.
- **Counts.** Resting orders, bid price levels, and ask price levels match the book exactly.

An add still takes one sequence first. The checks then run in this order, and the first failure returns:

1. Quantity `0` is `InvalidQuantity`.
2. Price less than or equal to `0` is `InvalidPrice`.
3. An id already in the accepted set is `DuplicateOrderId`.
4. A time in force other than `GTC`, `IOC`, `FOK`, or `PostOnly` is `InvalidTimeInForce`. The id is not stored.
5. The existing FOK and PostOnly checks run only after those four.

### P3 — States
- **Resting.** The order is in a level and its remaining quantity is greater than `0`. `find_order` returns the five fields above. A query does not move it.
- **Not resting.** Never accepted, rejected, cancelled, or fully filled. `find_order` returns empty. A closed id stays accepted, so a later add is `DuplicateOrderId`.
- **Empty side.** The best price for that side is empty. Spread is empty when either side is empty. When both sides exist, the best bid price is strictly below the best ask price.

### P4 — Memory
Bids stay ordered highest price first. Asks stay ordered lowest price first. The best price is the first level. Depth walks that order and does not read the order ids in the FIFO list. `find_order` uses the resting index, not the accepted set. Level counts and totals are the ones the level already stores. The number of resting orders is the sum of those counts. The number of levels is the number of prices on that side. Nothing new is allocated for a query, and nothing is erased.

### P5 — Threading
The caller thread runs the query to completion. There is no queue, lock, or second thread. A query cannot overlap an add, a cancel, or a modify.

### P6 — Rejects
| Call | Condition | Result |
|---|---|---|
| `add` | quantity is `0` | `Rejected` / `InvalidQuantity` |
| `add` | price is not positive, and the quantity was not `0` | `Rejected` / `InvalidPrice` |
| `add` | id was already accepted | `Rejected` / `DuplicateOrderId` |
| `add` | time in force is not one of the four, and the three checks above passed | `Rejected` / `InvalidTimeInForce` |

Each of these leaves the book unchanged and does not store the id, except that a duplicate id was already stored by the earlier accept. Quantity `0` wins over an invalid time in force. A duplicate id wins over an invalid time in force. Cancel and Modify do not use `InvalidTimeInForce`.

### P7 — API for S4
```text
best_bid() const   -> price, total quantity, order count, or empty
best_ask() const   -> price, total quantity, order count, or empty
spread() const     -> best ask price minus best bid price, or empty
depth(side, max_levels) const
                   -> levels best first; each is price, total, count
find_order(id) const
                   -> side, price, initial, remaining, filled, or empty
total_resting_orders() const
bid_level_count() const
ask_level_count() const
```

The values are returned by copy. The caller does not receive a view into the book. `Rejected` gains the reason `InvalidTimeInForce`, appended after the reasons v1–v3 already use. The event kinds and their fields stay as they are. A command result stays one sequence plus an ordered event list.

### P8 — Traceability
S4 is mapped by the five files in `prototype/mockup/` named `limit_order_book_*_v4.svg`. S1 stays on the v1 files. S2 stays on the v2 files. S3 stays on the v3 files. S5 is intentionally absent.

## Worked Trace
The picture is `mockup/limit_order_book_trace_v4.svg`. One fresh book. A command uses the next sequence. A query does not.

| Step | Call | Result |
|---|---|---|
| 1 | Buy `#1`, `100 x 50`, `GTC` | `Accepted`. Best bid is price `100`, total `50`, count `1`. There is no ask. Spread is empty. |
| 2 | Buy `#2`, `100 x 30`, `GTC` | `Accepted`. Best bid is price `100`, total `80`, count `2`. |
| 3 | Buy `#3`, `102 x 20`, `GTC` | `Accepted`. Best bid is price `102`, total `20`, count `1`. Depth of two bid levels is `102` then `100`. |
| 4 | Sell `#4`, `105 x 40`, `GTC` | `Accepted`. Best ask is price `105`, total `40`, count `1`. Spread is `3`. |
| — | `depth(Buy, 0)`, then `depth(Buy, 5)` | No levels, then the two real levels. The next sequence is still `5`. |
| 5 | Modify `#1` to `100 x 40` | `Modified(#1, 100, 100, 50, 40, true)`. `find #1` is Buy, price `100`, initial `50`, remaining `40`, filled `0`. Cancelled `10` is not in that result. Best bid stays `102`. Level `100` totals `70`. |
| 6 | Buy `#5`, quantity `0` | Sequence `6`. Only `InvalidQuantity`. The book is unchanged. |
| 7 | Buy `#5`, price `0`, quantity `10` | Sequence `7`. Only `InvalidPrice`. `#5` is not stored. |
| 8 | Add `#1` again with a time in force outside the four | Sequence `8`. Only `DuplicateOrderId`. The duplicate check wins. |
| 9 | Buy `#8`, `100 x 10`, time in force outside the four | Sequence `9`. Only `InvalidTimeInForce`. `find #8` is empty. `#8` is not accepted. |
| 10 | Buy `#8`, `100 x 10`, `GTC` | Sequence `10`. `Accepted`. Level `100` is `#1` remaining `40`, `#2` remaining `30`, then `#8` remaining `10`. Total `80`, count `3`. Best bid stays `102`. |
| 11 | Cancel `#2` | Sequence `11`. `Cancelled(#2, 30)`. `find #2` is empty. Level `100` is `#1` then `#8`, total `50`, count `2`. |
| 12 | Buy `#2` again, `100 x 10`, `GTC` | Sequence `12`. Only `DuplicateOrderId`. `find #2` stays empty. |

After step 12 the best bid is price `102`, total `20`, count `1`. The next bid level is price `100`, total `50`, count `2`. The best ask is price `105`, total `40`, count `1`. Spread is `3`. Resting orders: `4`. Bid levels: `2`. Ask levels: `1`. Another read does not move the next command off sequence `13`.
