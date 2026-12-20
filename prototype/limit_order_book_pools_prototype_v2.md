# Prototype v2: E2-S2 32-bit Intrusive FIFO Lists

## Status
In review. Pull request: https://github.com/Ujjawal469/limit-order-book/pull/11. This version covers **Epic 2 S2 only**. It does not replace Epic 2 prototype v1, and it does not replace Epic 1 prototype v1 through v5.

## Epic Reference
`pre-prototype/limit_order_book_pools_epic.md`

## Story Coverage
- **S1:** already accepted in prototype v1. S2 keeps the two slabs, the factory, and `CapacityExhausted`.
- **S2:** intrusive FIFO links, level head and tail, price-time order, and the modify place rules below.
- **S3:** not in this version. The price window and the ladder kind come later. S2 keeps the current price-level map.
- **S4:** not in this version. The open-addressing id table comes later.
- **S5:** not in this version. Allocation checks and oracle comparison come later.

## Decisions Used
- **D1:** Keep `OrderBook` unchanged as the oracle, and add a second book.
- **D2:** Keep the current matching, reject, event, sequence, and query behaviour, except for the new capacity and price-window rejects.
- **D5:** Each price level's FIFO uses 32-bit intrusive links, not `std::list` nodes.
- **D14:** The second book type is `PooledOrderBook`.
- **D15:** Resting slots are addressed by a 32-bit index.
- **D21 [P4]:** Each resting slot stores `prev` and `next` 32-bit indices. Cancel and a partial unlink use those links and do not scan the level. User choice.
- **D22 [P4]:** Each price level stores a head index, a tail index, the total quantity, and the order count. User choice.
- **D23 [P4]:** The empty link is `4294967295`. `create` returns no book when the resting maximum cannot be named by a slot index smaller than that value. User choice.
- **D24 [P1]:** S2 keeps the current price-level map. Only each level's `std::list` is replaced by the intrusive FIFO. The flat ladder stays in S3. User choice.
- **D25 [P7]:** This version keeps the S1 public methods only: `create`, `add`, `cancel`, `modify`, `find_order`, and `total_resting_orders`. The other `OrderBook` queries are not added in S2. User choice.

## Diagrams
- [Architecture](mockup/limit_order_book_pools_arch_v2.svg) — P1, P5, P7
- [FIFO flow](mockup/limit_order_book_pools_flow_v2.svg) — P2, P6
- [Link states](mockup/limit_order_book_pools_state_v2.svg) — P3
- [FIFO layout](mockup/limit_order_book_pools_memory_v2.svg) — P4
- [Worked trace](mockup/limit_order_book_pools_trace_v2.svg) — P2, with the numbered steps below

## Gate Coverage

### P1 — Component boundaries
The caller still talks only to `PooledOrderBook`. The book owns the resting slab, the accepted-id slab, and the price-level map. Each level's FIFO lives in the resting slots as `prev` and `next` indices. `OrderBook` stays beside it and is not modified. There is no network module and no second thread. The flat ladder is not part of this version.

### P2 — Critical path
A resting remainder takes a free resting slot and is appended at the tail of its price level. Matching starts at the head of the best price and follows `next`. A same-price quantity decrease changes the slot quantity and leaves `prev` and `next` unchanged. A larger quantity, or any price change, unlinks the slot and appends it at the tail of the destination level. A fill or a cancel unlinks the slot and returns the resting index. The accepted-id record stays.

### P3 — State lifecycle
A resting slot is free or linked into one price level. A linked slot has a `prev` and a `next`, each either another slot index or `4294967295`. Unlink returns the slot to free and clears its links. A price level exists only while its head is not empty. The accepted-id record stays kept after the order stops resting.

### P4 — Memory layout
The resting slab is unchanged in length after create. Each occupied slot stores the order fields plus `prev` and `next`. Each price level stores head, tail, total quantity, and order count. Slot indices run from `0` through the resting maximum minus `1`. `4294967295` is never a slot index. The price-level map stays. `std::list` nodes are not used for the FIFO.

### P5 — Concurrency
One caller thread. No lock, queue, or second writer. Create and each command run to completion before the caller continues.

### P6 — Error paths
If either maximum is `0`, the factory returns no book. If the resting maximum is greater than `4294967295`, the factory returns no book, because a slot index could not stay smaller than the empty link. Existing add, cancel, and modify rejects stay unchanged. A full slab still returns `CapacityExhausted` and leaves the book unchanged. A rejected command does not change any FIFO link.

### P7 — Interface
The public methods stay `create`, `add`, `cancel`, `modify`, `find_order`, and `total_resting_orders`. `create` still takes the maximum resting-order count and the maximum accepted-id count. The price window and the ladder kind are not S2 arguments. This version does not add `best_bid`, `best_ask`, `spread`, `bid_level_count`, `ask_level_count`, `depth`, or `level_at`.

### P8 — Traceability
S2 is covered by the five v2 diagrams and the trace. S1 remains the accepted v1 design. S3 through S5 are named as later versions. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The book is `create(4, 5)`. Resting slot indices are `0` through `3`. The empty link is `4294967295`.

1. `create(4294967296, 5)` returns no book. `create(0, 5)` returns no book.
2. `create(4, 5)` returns a book. Every resting slot is free.
3. `GTC` buy `#1` at `100` for `10` rests in slot `0`. Level `100` head and tail are both `0`. Slot `0` has empty `prev` and empty `next`.
4. `GTC` buy `#2` at `100` for `10` rests in slot `1`. Level `100` head is `0` and tail is `1`. The FIFO order is `#1`, then `#2`.
5. `GTC` buy `#3` at `100` for `10` rests in slot `2`. Level `100` head is `0` and tail is `2`. The FIFO order is `#1`, `#2`, `#3`. The level total is `30` and the count is `3`.
6. Modify `#2` to price `100` and quantity `4`. This is a same-price decrease. Slot `1` stays between slot `0` and slot `2`. The level total becomes `24`.
7. Modify `#1` to price `100` and quantity `12`. The quantity is larger, so slot `0` is unlinked and appended at the tail. The FIFO order is `#2`, `#3`, `#1`. Head is `1` and tail is `0`.
8. `GTC` sell `#4` at `100` for `4` matches the head, `#2`, at the maker price `100`. `#2` is filled and unlinked. Slot `1` becomes free. Head becomes `2`.
9. Modify `#3` to price `99` and quantity `10`. The price changes, so slot `2` leaves level `100` and is appended at the tail of level `99`. Level `100` then holds only `#1`.
10. Cancel `#1`. Slot `0` is unlinked and freed. Level `100` becomes empty and is removed. `#1` stays accepted.

Each successful command returns the same events and the same sequence as `OrderBook`. A command that is rejected leaves every `prev`, `next`, head, and tail unchanged.

## Out of Scope for this version
- Changing `OrderBook`.
- The flat price ladder, the occupancy bitset, and the price-window reject.
- The open-addressing id table.
- The other `OrderBook` queries.
- Oracle comparison and the zero-allocation test harness.
