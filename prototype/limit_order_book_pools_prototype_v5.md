# Prototype v5: E2-S4 Open-Addressing Id Table

## Status
In review. Pull request: https://github.com/Ujjawal469/limit-order-book/pull/14. This version covers **Epic 2 S4 only**. It does not replace Epic 2 prototype v1 through v4, and it does not replace Epic 1 prototype v1 through v5.

## Epic Reference
`pre-prototype/limit_order_book_pools_epic.md`

## Story Coverage
- **S1:** already accepted in prototype v1. This version keeps the resting slab, the factory result, and `CapacityExhausted`. The accepted-id slab is replaced by the id table.
- **S2:** already accepted in prototype v2 and v3. This version keeps the intrusive FIFO, the modify place rules, and the seven queries.
- **S3:** already accepted in prototype v4. This version keeps the price window, both ladder kinds, the occupancy bitsets, and `PriceOutsideWindow`.
- **S4:** one open-addressing table for resting lookup and accepted-id accounting, with linear probing and backward-shift deletion.
- **S5:** not in this version. Allocation checks and oracle comparison come later. This version only states that the table is allocated at create, and that lookup on the command path does not allocate.

## Decisions Used
- **D1:** Keep `OrderBook` unchanged as the oracle, and add a second book.
- **D2:** Keep the current matching, reject, event, sequence, and query behaviour, except for the new capacity and price-window rejects.
- **D5:** Resting lookup and accepted-id accounting use an open-addressing table with backward-shift deletion.
- **D7:** A full table rejects the command and leaves the book unchanged.
- **D13:** `[Domain Best-Practice Default]` The full-table reason is shown as `CapacityExhausted`. `/specify` confirms the name.
- **D14:** The second book type is `PooledOrderBook`.
- **D28** through **D33:** The S3 window, ladder kind, ladders, bitsets, and invalid-create rules stay.
- **D34 [P4]:** One table is keyed by `OrderId`. Each entry stores the accepted id, whether that id is resting, and the resting slot index when it is. User choice.
- **D35 [P4]:** The table slot count equals the accepted-id maximum. The table is full when that many ids are accepted. The table does not grow. User choice.
- **D36 [P4]:** The hash is the id modulo the slot count. Collisions use linear probing. Deletion uses backward shift. User choice.
- **D37 [P4]:** Each slot has an occupied flag. Order id `0` stays a valid id. User choice.
- **D38 [P4]:** The open-addressing table replaces the accepted-id slab. Accepted-id accounting lives in the table. User choice.
- **D39 [P6]:** `create` returns no book when the id table cannot be allocated. User choice.

## Diagrams
- [Architecture](mockup/limit_order_book_pools_arch_v5.svg) — P1, P5, P7
- [Id-table flow](mockup/limit_order_book_pools_flow_v5.svg) — P2, P6
- [Id states](mockup/limit_order_book_pools_state_v5.svg) — P3
- [Table layout](mockup/limit_order_book_pools_memory_v5.svg) — P4
- [Worked trace](mockup/limit_order_book_pools_trace_v5.svg) — P2, with the numbered steps below

## Gate Coverage

### P1 — Component boundaries
The caller talks to `PooledOrderBook`. That book owns the resting slab, one id table, a bid ladder, an ask ladder, and one occupancy bitset for each side. The accepted-id slab is not kept. The table is not a public type. `OrderBook` stays beside it and is not modified. There is no network module and no second thread. `std::unordered_map` is not the id index.

### P2 — Critical path
`create` allocates the table with one slot per accepted id. Lookup starts at id modulo the slot count and probes linearly until the id is found or an empty slot is reached. A new accept inserts one entry. Cancel, modify, duplicate detection, and `find_order` use that lookup. They do not scan the resting slab. When an order stops resting, the entry stays and the resting flag is cleared. `find_order` then returns empty.

### P3 — State lifecycle
A table slot is empty, accepted and resting, or accepted only. Empty becomes accepted when a new id is accepted. Accepted and resting becomes accepted only when the order stops resting. Accepted only is terminal for that id. A never-resting accept goes from empty to accepted only. A query does not change a slot. A rejected id is not inserted.

### P4 — Memory layout
The table is a fixed array allocated at create. Slot count equals the accepted-id maximum. Each slot stores an occupied flag, the `OrderId`, a resting flag, and the resting slot index. Hash is id modulo slot count. Linear probing resolves collisions. Backward-shift deletion is the removal method and leaves no tombstone. S4 commands do not remove an accepted id. The resting slab, the ladders, and the bitsets stay as in S2 and S3.

### P5 — Concurrency
One caller thread. No lock, queue, or second writer. Create, each command, and each query run to completion before the caller continues.

### P6 — Error paths
`create` returns no book when the table cannot be allocated. The existing create failures stay. When the table is full, a new add is rejected, the id is not inserted, and the book is unchanged. The diagram uses `CapacityExhausted` as the default name. `/specify` confirms that name. A duplicate accepted id stays `DuplicateOrderId`. Cancel or modify of an id that is not resting stays `UnknownOrderId`. `find_order` of an id that is not resting returns empty. A query has no reject event.

### P7 — Interface
The factory stays `PooledOrderBook::create` with the maximum resting-order count, the maximum accepted-id count, the minimum price, the maximum price, and the ladder kind. After a successful create, the caller uses the same add, cancel, modify, and query methods as prototype v4.

```text
create(max_resting, max_accepted, min_price, max_price, ladder_kind)
    -> book, or no book
add, cancel, modify
    -> the same events and sequence as prototype v4
best_bid, best_ask, spread, bid_level_count, ask_level_count, depth, level_at
    -> the same query shapes as prototype v4
find_order, total_resting_orders
```

`Quote`, `OrderView`, and `LevelView` stay the prototype v3 types. `check_invariants` is not added. The table is not part of the public interface.

### P8 — Traceability
S4 is covered by the five v5 diagrams and the trace. S1 remains the accepted v1 design, except that the accepted-id slab is replaced by the table. The intrusive FIFO, the queries, and the ladder remain the accepted v2, v3, and v4 designs. S5 is named as a later version. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The book is `create(4, 5, 90, 110, Direct)`. The table has 5 slots. Hash is id modulo 5. A command uses the next sequence. A query does not. The first command is sequence `1`.

1. `create` returns no book when the table cannot be allocated. The existing create failures stay.
2. `create(4, 5, 90, 110, Direct)` returns a book. Five table slots are empty. The next command is sequence `1`.
3. `GTC` buy `#1` at `100` for `10` rests. Sequence `1`. Id `1` is stored at table slot `1`. `find_order` finds `#1`.
4. `GTC` buy `#2` at `99` for `10` rests. Sequence `2`. Id `2` is stored at table slot `2`. `find_order` finds `#2`.
5. Cancel `#1`. Sequence `3`. Table slot `1` stays occupied. The resting flag is clear. `find_order` of `#1` is empty.
6. Add `#1` again. Sequence `4`. `DuplicateOrderId`. The table is unchanged.
7. `GTC` buy `#6` at `100` for `10` rests. Sequence `5`. Hash `1` is occupied, so id `6` probes to table slot `3`.
8. `GTC` buy `#3` at `98` for `10` rests. Sequence `6`. Id `3` hashes to slot `3`, which is occupied, and probes onward.
9. `GTC` buy `#4` at `97` for `10` rests. Sequence `7`. Five ids are accepted. The table is full. Resting count is `4`.
10. Cancel `#2`. Sequence `8`. A resting slot is free. Table slot `2` stays occupied. Accepted count stays `5`.
11. `GTC` buy `#7` at `96` for `10`. Sequence `9`. `CapacityExhausted`. Id `7` is not inserted. `find_order` of `#7` is empty.
12. `find_order` of `#6` still finds the resting buy. The lookup starts at slot `1` and probes to slot `3`.

Each successful command inside capacity and the window returns the same events and the same sequence as `OrderBook`. Each query returns the same result as `OrderBook`. A rejected command leaves the book unchanged. Id `0` remains a valid id.

## Out of Scope for this version
- Changing `OrderBook`.
- `check_invariants` on `PooledOrderBook`.
- Oracle comparison and the zero-allocation test harness.
- Growing the table after create.
- Removing an accepted id from the table.
