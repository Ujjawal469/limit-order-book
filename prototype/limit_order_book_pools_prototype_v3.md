# Prototype v3: E2-S2 Query Methods on the Intrusive FIFO

## Status
In review. Pull request: https://github.com/Ujjawal469/limit-order-book/pull/12. This version covers the **E2-S2 public queries** that prototype v2 left out. It does not replace Epic 2 prototype v1 or v2, and it does not replace Epic 1 prototype v1 through v5.

## Epic Reference
`pre-prototype/limit_order_book_pools_epic.md`

## Story Coverage
- **S1:** already accepted in prototype v1. This version keeps the two slabs, the factory, and `CapacityExhausted`.
- **S2:** keeps the intrusive FIFO from prototype v2, and adds the other `OrderBook` queries so those results can be read.
- **S3:** not in this version. The price window and the ladder kind come later. The price-level map stays.
- **S4:** not in this version. The open-addressing id table comes later.
- **S5:** not in this version. Allocation checks and oracle comparison come later. This version only states that `depth` and `level_at` may allocate for the returned copy.

## Decisions Used
- **D1:** Keep `OrderBook` unchanged as the oracle, and add a second book.
- **D2:** Keep the current matching, reject, event, sequence, and query behaviour, except for the new capacity and price-window rejects.
- **D14:** The second book type is `PooledOrderBook`.
- **D21:** Each resting slot stores `prev` and `next` 32-bit indices.
- **D22:** Each price level stores a head index, a tail index, the total quantity, and the order count.
- **D23:** The empty link is `4294967295`.
- **D24:** S2 keeps the current price-level map. The flat ladder stays in S3.
- **D25:** Prototype v2 kept the S1 public methods only. This version replaces that public-method limit.
- **D26 [P7]:** `PooledOrderBook` adds `best_bid`, `best_ask`, `spread`, `bid_level_count`, `ask_level_count`, `depth`, and `level_at`. It declares its own `Quote`, `OrderView`, and `LevelView`, with the same fields as `OrderBook`. User choice.
- **D27 [P7]:** Query results match `OrderBook`. `depth` and `level_at` may allocate for the returned copy. Add, cancel, and modify still do not allocate after construction. A query does not change the book and does not consume a sequence. User choice.
- `check_invariants` is not added. It was not part of the query approval.

## Diagrams
- [Architecture](mockup/limit_order_book_pools_arch_v3.svg) — P1, P5, P7
- [Query flow](mockup/limit_order_book_pools_flow_v3.svg) — P2, P6
- [Query states](mockup/limit_order_book_pools_state_v3.svg) — P3
- [Query reads](mockup/limit_order_book_pools_memory_v3.svg) — P4
- [Worked trace](mockup/limit_order_book_pools_trace_v3.svg) — P2, with the numbered steps below

## Gate Coverage

### P1 — Component boundaries
The caller talks to `PooledOrderBook` with the S1 commands and reads, plus the seven queries. The book still owns the resting slab, the accepted-id slab, and the price-level map. Each level FIFO stays in the resting slots. `OrderBook` stays beside it and is not modified. There is no network module and no second thread. The flat ladder and the id table are not part of this version.

### P2 — Critical path
A command still rests, matches, cancels, or modifies as in prototype v2. After that command, a query reads the book and returns a copy. `best_bid` and `best_ask` read the best price on that side. `spread` is the ask price minus the bid price. `depth` walks from the best price outward, up to the requested level count. `level_at` starts at the level head and follows `next`, so the returned orders are in FIFO order. The query does not move a link and does not take the next sequence.

### P3 — State lifecycle
Resting-slot states stay free, linked, and free again, as in prototype v2. A query is not a state change. It leaves every slot, link, head, tail, total, and count as it found them. An empty side, a missing price, or `depth` with a level count of `0` returns an empty result and still leaves the book unchanged.

### P4 — Memory layout
The resting slab, the accepted-id slab, the price-level map, and the 32-bit links stay as in prototype v2. A query reads those structures. It does not add a pool and does not change the slab length. `best_bid`, `best_ask`, `spread`, `bid_level_count`, and `ask_level_count` return values that need no heap copy of a list. `depth` returns a vector of quotes. `level_at` returns a level view whose order list is a copy. Those two copies may allocate. The caller receives copies, not a view into the book.

### P5 — Concurrency
One caller thread. No lock, queue, or second writer. A query runs to completion before the caller continues. It does not run beside a command.

### P6 — Error paths
Create rejects stay as in prototype v2. Command rejects stay unchanged and still leave the FIFO unchanged. A query has no reject event. If a side is empty, `best_bid` or `best_ask` is empty, and `spread` is empty when either side is empty. If the price is absent, `level_at` returns an empty view. If `max_levels` is `0`, `depth` returns no levels. A query after a rejected command returns the same result as before that reject.

### P7 — Interface
The public methods are `create`, `add`, `cancel`, `modify`, `find_order`, `total_resting_orders`, `best_bid`, `best_ask`, `spread`, `bid_level_count`, `ask_level_count`, `depth`, and `level_at`. `create` still takes the maximum resting-order count and the maximum accepted-id count.

```text
best_bid() const                         -> price, total quantity, order count, or empty
best_ask() const                         -> price, total quantity, order count, or empty
spread() const                           -> best ask price minus best bid price, or empty
bid_level_count() const                  -> number of bid prices
ask_level_count() const                  -> number of ask prices
depth(side, max_levels) const            -> up to max_levels quotes, best first; empty when max_levels is 0
level_at(side, price) const              -> total, count, and orders in FIFO order; empty view when the price is absent
find_order(id) const                     -> side, price, initial, remaining, filled, or empty
total_resting_orders() const
```

`Quote` is price, total quantity, and order count. `OrderView` is id, original quantity, remaining quantity, filled quantity, and cancelled quantity. `LevelView` is the order list, the total quantity, and the order count. These types are declared on `PooledOrderBook`. `check_invariants` is not part of this interface. The price window and the ladder kind are not arguments of this version.

### P8 — Traceability
The query addition is covered by the five v3 diagrams and the trace. S1 remains the accepted v1 design. The intrusive FIFO remains the accepted v2 design. S3 through S5 are named as later versions. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The book is `create(4, 5)`. A command uses the next sequence. A query does not. The first command is sequence `1`.

1. `create(4, 5)` returns a book. `best_bid`, `best_ask`, and `spread` are empty. Both level counts are `0`. `depth(Buy, 0)` and `depth(Buy, 5)` return no levels. `level_at(Buy, 100)` is an empty view. The next command is still sequence `1`.
2. `GTC` buy `#1` at `100` for `10` rests. Sequence `1`. Best bid is price `100`, total `10`, count `1`.
3. `GTC` buy `#2` at `100` for `10` rests. Sequence `2`. Best bid is price `100`, total `20`, count `2`.
4. `GTC` buy `#3` at `100` for `10` rests. Sequence `3`. Best bid is price `100`, total `30`, count `3`. `level_at(Buy, 100)` lists `#1`, then `#2`, then `#3`, each with original `10`, remaining `10`, filled `0`, and cancelled `0`. The level total is `30` and the count is `3`.
5. Modify `#2` to price `100` and quantity `4`. Sequence `4`. The FIFO order stays `#1`, `#2`, `#3`. `#2` shows remaining `4` and cancelled `6`. Best bid total becomes `24`.
6. Modify `#1` to price `100` and quantity `12`. Sequence `5`. `#1` moves to the tail. `level_at(Buy, 100)` lists `#2` remaining `4`, then `#3` remaining `10`, then `#1` remaining `12`. Best bid total is `26` and the count is `3`.
7. `GTC` sell `#4` at `101` for `5` rests. Sequence `6`. Best ask is price `101`, total `5`, count `1`. Spread is `1`. Bid levels: `1`. Ask levels: `1`.
8. `depth(Buy, 0)` returns no levels. `depth(Buy, 5)` returns the one bid quote, price `100`, total `26`, count `3`. `level_at(Sell, 100)` is an empty view. These reads leave the next command at sequence `7`.
9. An add of a new id with quantity `0` returns `InvalidQuantity` at sequence `7`. The query results from step 8 stay the same. The next command is sequence `8`.

Each successful command returns the same events and the same sequence as `OrderBook`. Each query returns the same result as `OrderBook`. A rejected command leaves the book unchanged.

## Out of Scope for this version
- Changing `OrderBook`.
- The flat price ladder, the occupancy bitset, and the price-window reject.
- The open-addressing id table.
- `check_invariants` on `PooledOrderBook`.
- Oracle comparison and the zero-allocation test harness.
