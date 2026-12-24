# Prototype v4: E2-S3 Flat Ladder and Occupancy Bitset

## Status
In review. Pull request: https://github.com/Ujjawal469/limit-order-book/pull/13. This version covers **Epic 2 S3 only**. It does not replace Epic 2 prototype v1, v2, or v3, and it does not replace Epic 1 prototype v1 through v5.

## Epic Reference
`pre-prototype/limit_order_book_pools_epic.md`

## Story Coverage
- **S1:** already accepted in prototype v1. This version keeps the two slabs, the factory result, and `CapacityExhausted`.
- **S2:** already accepted in prototype v2 and v3. This version keeps the intrusive FIFO, the modify place rules, and the seven queries.
- **S3:** the price window, the ladder kind, the flat ladder, the two-level occupancy bitset, and the outside-window reject.
- **S4:** not in this version. The open-addressing id table comes later.
- **S5:** not in this version. Allocation checks and oracle comparison come later. This version only states that the ladder and both bitsets are allocated at create.

## Decisions Used
- **D1:** Keep `OrderBook` unchanged as the oracle, and add a second book.
- **D2:** Keep the current matching, reject, event, sequence, and query behaviour, except for the new capacity and price-window rejects.
- **D3:** Construction takes the maximum resting orders, the maximum accepted ids, and the price window.
- **D4:** The caller chooses a direct-indexed ladder or a ring ladder at construction.
- **D5:** Best-price lookup uses a two-level occupancy bitset and `std::countl_zero` or `std::countr_zero`.
- **D8:** A price outside the window rejects the command and leaves the book unchanged. The ladder does not recenter and does not grow.
- **D13:** `[Domain Best-Practice Default]` The outside-window reason is shown as `PriceOutsideWindow`. `/specify` confirms the name and the reject order.
- **D14:** The second book type is `PooledOrderBook`.
- **D21** through **D23:** The intrusive FIFO, the level head and tail, and the empty link stay.
- **D26** and **D27:** The seven queries and their copy rules stay.
- **D28 [P7]:** The price window is an inclusive minimum price and an inclusive maximum price. The width is the maximum minus the minimum, plus 1. User choice.
- **D29 [P7]:** S3 `create` takes the maximum resting-order count, the maximum accepted-id count, the minimum price, the maximum price, and the ladder kind. The two-argument `create` is not kept. User choice.
- **D30 [P7]:** The ladder kind is a value on `create`, with `Direct` and `Ring`. User choice.
- **D31 [P4]:** Both ladders use index = price minus minimum price. `Direct` stores a flat array. `Ring` stores a circular array of the same length. A best-price scan on the ring may wrap from the last slot to slot 0. The window still rejects a price outside the minimum and maximum, and the ring does not recenter. User choice.
- **D32 [P4]:** Each side has its own ladder and its own two-level occupancy bitset. Level 0 is one bit per price slot, in 64-bit words. Level 1 is one bit per level-0 word. Best ask scans from the low end with `std::countr_zero`. Best bid scans from the high end with `std::countl_zero`. An empty level clears its bit. User choice.
- **D33 [P6]:** `create` returns no book when a window bound is not greater than 0, the minimum is greater than the maximum, or the window cannot be allocated. The existing zero-maximum and resting-index limits stay. User choice.

## Diagrams
- [Architecture](mockup/limit_order_book_pools_arch_v4.svg) — P1, P5, P7
- [Ladder flow](mockup/limit_order_book_pools_flow_v4.svg) — P2, P6
- [Level states](mockup/limit_order_book_pools_state_v4.svg) — P3
- [Ladder layout](mockup/limit_order_book_pools_memory_v4.svg) — P4
- [Worked trace](mockup/limit_order_book_pools_trace_v4.svg) — P2, with the numbered steps below

## Gate Coverage

### P1 — Component boundaries
The caller talks to `PooledOrderBook`. That book owns the resting slab, the accepted-id slab, a bid ladder, an ask ladder, and one occupancy bitset for each side. Each ladder slot holds the S2 level: head, tail, total quantity, and order count. The price-level map is not kept. `OrderBook` stays beside it and is not modified. There is no network module and no second thread. The open-addressing id table is not part of this version.

### P2 — Critical path
`create` allocates both ladders and both bitsets for the chosen window and ladder kind. An add or modify whose price is inside the window uses index = price minus minimum price. A newly occupied level sets its bit. Matching, cancel, and modify still use the intrusive FIFO. When a level becomes empty, its bit is cleared. `best_bid` and `best_ask` find the best occupied price from the bitset, then read that level. `depth` walks occupied prices from the best price outward. `level_at` still walks head, then next.

### P3 — State lifecycle
A ladder slot is empty or occupied. Empty becomes occupied when the first order rests at that price. Occupied becomes empty when the last order leaves that price, and the occupancy bit is cleared. A query does not change either state. The window and the ladder kind stay fixed for the life of the book. The ring does not move its minimum price.

### P4 — Memory layout
Each ladder has one slot per price in the inclusive window. Slot 0 is the minimum price. The last slot is the maximum price. `Direct` is a flat array. `Ring` is a circular array of the same length, so the last slot sits next to slot 0 in storage. Both kinds use the same index. Each side's level-0 bitset has one bit per slot, packed in 64-bit words. Level 1 has one bit per level-0 word. The ladders and bitsets are allocated at create. They do not grow. The resting slab and the accepted-id slab stay as in S1 and S2.

### P5 — Concurrency
One caller thread. No lock, queue, or second writer. Create, each command, and each query run to completion before the caller continues.

### P6 — Error paths
`create` returns no book when either maximum is 0, the resting maximum cannot use a slot index smaller than `4294967295`, a window bound is not greater than 0, the minimum is greater than the maximum, or the window cannot be allocated. An add or modify price below the minimum or above the maximum is rejected, and the book is unchanged. The diagram uses `PriceOutsideWindow` as the default name. `/specify` confirms that name and the order of this reject relative to the existing checks. A rejected command does not set or clear a bit. `CapacityExhausted` stays the full-pool reason. A query of a price outside the window returns an empty view, the same as a missing price. A query has no reject event.

### P7 — Interface
The factory is `PooledOrderBook::create` with the maximum resting-order count, the maximum accepted-id count, the minimum price, the maximum price, and the ladder kind. The ladder kind is `Direct` or `Ring`. The two-argument `create` is not kept. After a successful create, the caller uses the same add, cancel, modify, and query methods as prototype v3.

```text
create(max_resting, max_accepted, min_price, max_price, ladder_kind)
    -> book, or no book
add, cancel, modify
    -> the same events and sequence as prototype v3, plus the outside-window reject
best_bid, best_ask, spread, bid_level_count, ask_level_count, depth, level_at
    -> the same query shapes as prototype v3
find_order, total_resting_orders
```

`Quote`, `OrderView`, and `LevelView` stay the prototype v3 types. `check_invariants` is not added.

### P8 — Traceability
S3 is covered by the five v4 diagrams and the trace. S1 remains the accepted v1 design. The intrusive FIFO and the queries remain the accepted v2 and v3 designs. S4 and S5 are named as later versions. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The book is `create(4, 5, 90, 110, Direct)`. The inclusive window is price 90 through price 110. Width is 21. Slot index is price minus 90. A command uses the next sequence. A query does not. The first command is sequence `1`.

1. `create(4, 5, 0, 110, Direct)` returns no book. `create(4, 5, 110, 90, Direct)` returns no book. `create(0, 5, 90, 110, Direct)` returns no book.
2. `create(4, 5, 90, 110, Direct)` returns a book. `best_bid`, `best_ask`, and `spread` are empty. Both level counts are `0`. The next command is sequence `1`.
3. `GTC` buy `#1` at `100` for `10` rests. Sequence `1`. Slot index `10`. The bid bit for that slot is set. Best bid is price `100`, total `10`, count `1`.
4. `GTC` buy `#2` at `99` for `10` rests. Sequence `2`. Best bid stays price `100`. Bid level count is `2`.
5. `GTC` buy `#3` at `89` for `10` is outside the window. Sequence `3`. The default reason is `PriceOutsideWindow`. The book is unchanged. Best bid stays price `100`. Bid level count stays `2`.
6. `GTC` sell `#4` at `101` for `5` rests. Sequence `4`. Best ask is price `101`, total `5`, count `1`. Spread is `1`.
7. Cancel `#1`. Sequence `5`. Price `100` becomes empty, and its bid bit is cleared. Best bid becomes price `99`, total `10`, count `1`.
8. `level_at(Buy, 100)` is an empty view. `level_at(Buy, 89)` is an empty view. These reads leave the next command at sequence `6`.
9. The same commands on `create(4, 5, 90, 110, Ring)` use the same window and the same slot indexes. Price `100` is still slot `10`. The ring does not recenter. Query results match the direct ladder.

Each successful command inside the window returns the same events and the same sequence as `OrderBook`. Each query returns the same result as `OrderBook`. A rejected command leaves the book unchanged.

## Out of Scope for this version
- Changing `OrderBook`.
- The open-addressing id table.
- `check_invariants` on `PooledOrderBook`.
- Oracle comparison and the zero-allocation test harness.
- The reject order relative to the existing add and modify checks.
