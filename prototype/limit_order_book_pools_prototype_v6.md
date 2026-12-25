# Prototype v6: E2-S5 Zero-Allocation Checks Against the Oracle

## Status
In review. Pull request: https://github.com/Ujjawal469/limit-order-book/pull/15. This version covers **Epic 2 S5 only**. It does not replace Epic 2 prototype v1 through v5, and it does not replace Epic 1 prototype v1 through v5.

## Epic Reference
`pre-prototype/limit_order_book_pools_epic.md`

## Story Coverage
- **S1:** already accepted in prototype v1. This version keeps the resting slab, the factory result, and `CapacityExhausted`.
- **S2:** already accepted in prototype v2 and v3. This version keeps the intrusive FIFO, the modify place rules, and the seven queries.
- **S3:** already accepted in prototype v4. This version keeps the price window, both ladder kinds, the occupancy bitsets, and `PriceOutsideWindow`.
- **S4:** already accepted in prototype v5. This version keeps the open-addressing id table.
- **S5:** GoogleTest compares Epic 2 story cases with `OrderBook`, and checks that add, cancel, and modify do not allocate the book's own storage after construction.

## Decisions Used
- **D1:** Keep `OrderBook` unchanged as the oracle, and add a second book.
- **D2:** Keep the current matching, reject, event, sequence, and query behaviour, except for the new capacity and price-window rejects.
- **D11:** GoogleTest. After construction, add, cancel, and modify do no heap allocation of the book's own storage. Current story cases match the existing book. Sanitizer builds stay. No benchmark.
- **D14:** The second book type is `PooledOrderBook`.
- **D27:** `depth` and `level_at` may allocate for the returned copy. Add, cancel, and modify still do not allocate the book's own storage after construction.
- **D28** through **D39:** The S3 window, ladders, bitsets, and the S4 id table stay.
- **D40 [P7]:** `CommandResult` stays a sequence and a `std::vector` of events. The allocation check covers the book's own storage. The returned event list is excluded, the same way `depth` and `level_at` may allocate for their returned copy. User choice.
- **D41 [P4]:** The test binary replaces global `operator new` and `operator delete`, and counts allocations while a command runs. The counter starts after `create` returns. `create` may still allocate. User choice.
- **D42 [P8]:** The S5 suite re-runs Epic 2 acceptance cases AC1 through AC44 against both books. Events, sequences, and query results are compared only when the command stays inside capacity and the price window. User choice.
- **D43 [P7]:** The S5 tests run on the existing Debug build and on the existing sanitizer build in `build-san/`. No benchmark is added. User choice.

## Diagrams
- [Architecture](mockup/limit_order_book_pools_arch_v6.svg) — P1, P5, P7
- [Check flow](mockup/limit_order_book_pools_flow_v6.svg) — P2, P6
- [Check states](mockup/limit_order_book_pools_state_v6.svg) — P3
- [Allocation boundary](mockup/limit_order_book_pools_memory_v6.svg) — P4
- [Worked trace](mockup/limit_order_book_pools_trace_v6.svg) — P2, with the numbered steps below

## Gate Coverage

### P1 — Component boundaries
The caller talks to `PooledOrderBook` and to `OrderBook`. The pooled book owns the resting slab, the id table, both ladders, and both occupancy bitsets. The GoogleTest suite owns the allocation counter. That counter is not a method on the book. `OrderBook` stays the oracle and is not modified. There is no network module and no second thread. `check_invariants` is not added to `PooledOrderBook`.

### P2 — Critical path
`create` allocates the book's storage. After `create` returns, the suite turns the allocation counter on. A command then runs on `PooledOrderBook`. The suite reads the counter. A book-storage allocation fails the test. The suite then runs the same command on `OrderBook` when that command stays inside capacity and the price window, and it compares events, sequences, and query results. A capacity or price-window reject is checked on `PooledOrderBook` only: the book is unchanged, and the book-storage allocation count is still `0`.

### P3 — State lifecycle
Before `create`, there is no book. `create` may allocate and returns a book or no book. After a successful `create`, the book is ready and the counter may start. A command is measured while it runs. A successful command may change the book. A rejected command leaves the book unchanged. A query does not change the book and does not consume a sequence. The test ends in pass or fail. A book-storage allocation, an oracle mismatch, or a sanitizer report is a fail. The check is not weakened to obtain a pass.

### P4 — Memory layout
The resting slab, the id table, the ladders, and the bitsets are allocated at `create` and do not grow. After `create`, add, cancel, and modify reuse those structures. The allocation counter lives in the test binary. The returned `CommandResult` event list is a caller result, not book storage, and it is not counted. `depth` and `level_at` may allocate for their returned copies. `best_bid`, `best_ask`, `spread`, `bid_level_count`, and `ask_level_count` return values that need no heap copy of a list.

### P5 — Concurrency
One caller thread. No lock, queue, or second writer. The allocation counter is process-wide in the test binary, so one command is measured at a time. The Debug build and the sanitizer build are the same single-threaded program.

### P6 — Error paths
A rejected command leaves the book unchanged. The allocation check still runs on that reject. `CapacityExhausted` and `PriceOutsideWindow` are not compared with `OrderBook`, because `OrderBook` does not have those rejects. An existing reject that both books share is compared. A book-storage allocation fails the test even when the events match. A sanitizer report fails the sanitizer run. Neither result is weakened into a pass.

### P7 — Interface
The factory stays `PooledOrderBook::create` with the maximum resting-order count, the maximum accepted-id count, the minimum price, the maximum price, and the ladder kind. After a successful create, the caller uses the same add, cancel, modify, and query methods as prototype v5.

```text
create(max_resting, max_accepted, min_price, max_price, ladder_kind)
    -> book, or no book
add, cancel, modify
    -> CommandResult with sequence and a vector of events
best_bid, best_ask, spread, bid_level_count, ask_level_count, depth, level_at
    -> the same query shapes as prototype v5
find_order, total_resting_orders
```

The test replaces global `operator new` and `operator delete`. It does not add a custom allocator to `create`. `Quote`, `OrderView`, and `LevelView` stay the prototype v3 types. `check_invariants` is not added. The Debug build stays in `build/` without sanitizers. The sanitizer build stays in `build-san/`.

### P8 — Traceability
S5 is covered by the five v6 diagrams and the trace. S1 through S4 remain the accepted v1 through v5 designs. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The book is `create(4, 5, 90, 110, Direct)`. A command uses the next sequence. A query does not. The first command is sequence `1`. The allocation counter starts after `create` returns.

1. `create(4, 5, 90, 110, Direct)` returns a book. Create may allocate the resting slab, the id table, both ladders, and both bitsets. The counter is off during create.
2. The counter starts. The next command is sequence `1`.
3. `GTC` buy `#1` at `100` for `10` rests. Sequence `1`. Events, sequence, and queries match `OrderBook`. The book-storage allocation count is `0`. The returned event list may allocate and is not counted.
4. `GTC` buy `#2` at `99` for `10` rests. Sequence `2`. The same oracle and allocation checks pass.
5. `GTC` sell `#3` at `100` for `4`. Sequence `3`. `Accepted`, then one `Trade` of `4` at `100` against `#1`. `#1` remains `6`. The result matches `OrderBook`. The book-storage allocation count is `0`.
6. Modify `#2` to price `99` and quantity `6`. Sequence `4`. The order keeps its place. The result matches `OrderBook`. The book-storage allocation count is `0`.
7. Cancel `#1`. Sequence `5`. The result matches `OrderBook`. The book-storage allocation count is `0`.
8. `depth` and `level_at` may allocate for the returned copy. The sequence stays `5`. The book is unchanged.
9. `GTC` buy `#4` with quantity `0`. Sequence `6`. `InvalidQuantity`. The book is unchanged. The book-storage allocation count is `0`. The reject matches `OrderBook`.
10. `GTC` buy `#4` at `89` for `10`. Sequence `7`. `PriceOutsideWindow`. The book is unchanged. The book-storage allocation count is `0`. This reject is not compared with `OrderBook`.
11. On a second book, `create(1, 2, 90, 110, Direct)`, buy `#1` at `100` for `10` rests at sequence `1`. Buy `#2` at `99` for `10` returns `CapacityExhausted` at sequence `2`. The book is unchanged. The book-storage allocation count is `0`. This reject is not compared with `OrderBook`.
12. The same commands on `Ring` return the same events, sequences, query results, and book-storage allocation counts as `Direct`.
13. The same tests run on the Debug build and on the sanitizer build in `build-san/`.

The S5 suite also re-runs AC1 through AC44. A command inside capacity and the price window matches `OrderBook`. A capacity or price-window reject leaves `PooledOrderBook` unchanged. `OrderBook` stays unchanged.

## Out of Scope for this version
- Changing `OrderBook`.
- `check_invariants` on `PooledOrderBook`.
- Changing `CommandResult` or the public methods.
- A custom allocator on `create`.
- Counting the returned event list, or the `depth` and `level_at` copies, as book-storage allocations.
- A benchmark.
- Epic 1 story cases as the S5 oracle set.
