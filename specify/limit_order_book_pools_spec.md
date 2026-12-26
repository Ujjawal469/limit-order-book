# Specification: E2-S1, E2-S2, E2-S3, E2-S4, and E2-S5 Pre-allocated Pools, Intrusive FIFO, Queries, Flat Ladder, Id Table, and Oracle Checks

## Status
APPROVED

The user approved this specification, including the E2-S5 amendment. The approval message was "ok approve". R1–R41 and AC1–AC54 are the approved text. R1–R33 and AC1–AC44 stay the previously approved text, except R33 is amended only where it said S4 does not add the S5 allocation harness. S5 adds R34–R41 and AC45–AC54. The user locked the S5 choices in prototype v6: the returned event list is excluded from the book-storage allocation check, the test observes allocation by replacing global `operator new` and `operator delete` after `create` returns, the suite re-runs AC1 through AC44 and compares with `OrderBook` only inside capacity and the price window, and the tests run on the Debug build and the sanitizer build. Requirement text was not changed when the status moved from `DRAFT` to `APPROVED`.

## Intent
Add `PooledOrderBook` beside the existing `OrderBook`. Creation takes a maximum resting-order count, a maximum accepted-id count, an inclusive price window, and a ladder kind, and it returns no book when either count is `0` or the window is invalid. After a successful create, a resting order holds one resting slot, and every accepted id occupies one table entry. A command that needs a slot the book does not have is rejected with `CapacityExhausted`, and the book is unchanged. `OrderBook` stays the oracle and is not modified.

S2 keeps each price level's resting orders in time order with 32-bit links in those resting slots, not with `std::list` nodes. A same-price modify that does not increase the remaining quantity keeps the order's place. A larger quantity, or any price change, moves the order to the tail. Matching stays price-time at the maker price. S2 also returns no book when the resting maximum is greater than `4294967295`. `PooledOrderBook` also returns the same query results as `OrderBook` for `best_bid`, `best_ask`, `spread`, `bid_level_count`, `ask_level_count`, `depth`, and `level_at`.

S3 makes create take the inclusive minimum price, the inclusive maximum price, and the ladder kind `Direct` or `Ring`. Price levels live in that ladder. A two-level occupancy bitset finds the best bid and the best ask. An empty level is cleared so the best prices stay exact. An add or modify price outside the window is rejected with `PriceOutsideWindow`, and the book is unchanged. The ladder does not recenter and does not grow. Both ladder kinds use the same window rule. Queries keep the same shapes as `OrderBook`.

S4 replaces the accepted-id slab with one open-addressing table. Resting lookup and accepted-id accounting use that table. A resting id is found without scanning the book. An accepted id stays recorded and cannot be reused. When the table is full, a new add is rejected with `CapacityExhausted`, and the book is unchanged. The table is allocated at create and does not grow. The public methods stay the same.

S5 checks that second book against `OrderBook`. After `create` returns, an `add`, `cancel`, or `modify` does not allocate the book's own storage. The returned event list may allocate and is not counted as book storage. `depth` and `level_at` may allocate for the returned copy. When a command stays inside capacity and the price window, events, sequences, and query results match `OrderBook`. `CapacityExhausted` and `PriceOutsideWindow` leave `PooledOrderBook` unchanged and are not compared with `OrderBook`. The Debug build and the sanitizer build both run these tests. No benchmark is added. `OrderBook` stays unchanged.

Accepted design: `prototype/limit_order_book_pools_prototype_v1.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/10 at `85b827c`. S2 design: `prototype/limit_order_book_pools_prototype_v2.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/11 at `ce8f22b`. Query design: `prototype/limit_order_book_pools_prototype_v3.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/12 at `e790de1`. S3 design: `prototype/limit_order_book_pools_prototype_v4.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/13 at `f1162b5`. S4 design: `prototype/limit_order_book_pools_prototype_v5.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/14 at `049a812`. S5 design: `prototype/limit_order_book_pools_prototype_v6.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/15 at `7164535`.

## Story Coverage
- **S1 (Pre-allocated order pools):** R1, R2, R3, R4, R5, R6, R7, R8
- **S2 (32-bit intrusive FIFO lists):** R9, R10, R11, R12, R13, R14, R15, R16, R17, R18
- **S3 (Flat ladder and occupancy bitset):** R19, R20, R21, R22, R23, R24, R25, R26, R27
- **S4 (Open-addressing id table):** R2, R4, R5, R7, R20, R28, R29, R30, R31, R32, R33
- **S5 (Zero-allocation checks against the oracle):** R34, R35, R36, R37, R38, R39, R40, R41

## Requirements

### R1 - Factory creation
`PooledOrderBook::create` takes the maximum resting-order count, the maximum accepted-id count, the inclusive minimum price, the inclusive maximum price, and the ladder kind. The ladder kind is `Direct` or `Ring`. The two-argument create is not kept. If both counts are greater than `0`, and the window and the ladder kind are valid, it returns a book. If either count is `0`, it returns no book. The other create failures are R20. The result type is `std::optional<PooledOrderBook>`. An empty optional means no book. Creation does not consume a command sequence number.

### R2 - Two capacities
A created book holds at most the requested number of resting orders, and at most the requested number of accepted ids. The resting pool and the id table are internal. The caller uses `add`, `cancel`, and `modify`. The existing `OrderBook` is not changed.

### R3 - Resting slot lifetime
An order that rests holds one resting slot. When that order stops resting, the slot is free again and may hold a later resting order. An accepted order that never rests does not hold a resting slot.

### R4 - Accepted-id slot lifetime
When an id is accepted, it occupies one entry in the id table. That entry stays after the order fills or is cancelled. The id cannot be accepted again. A rejected id that was never accepted does not occupy a table entry.

### R5 - Capacity reject on add
On `add`, the existing checks run first: quantity `0`, a non-positive price, a duplicate accepted id, an invalid time in force, insufficient `FOK` liquidity, and a crossing `PostOnly`. If one of those checks fails, the result keeps that existing reject reason. If those checks pass, `PriceOutsideWindow` does not apply, and the add would accept a new id while the id table is full, or the add would rest a remainder while no resting slot is free, the result is exactly one `Rejected` event with reason `CapacityExhausted`. The book is unchanged. No slot is taken. The rejected id is not accepted.

### R6 - Sequence on a capacity reject
A `CapacityExhausted` reject consumes a sequence number, the same way the other command rejects do. The first command on a created book returns sequence `1`.

### R7 - Cancel and modify do not take a new table entry
`cancel` and `modify` do not accept a new id, so they do not take a new table entry. A `modify` that leaves a resting remainder keeps that order's resting slot. A `modify` or `cancel` that removes the order from the book frees its resting slot. The existing cancel and modify rejects stay unchanged.

### R8 - Commands inside capacity keep the oracle result
If an `add`, `cancel`, or `modify` does not need a slot the book lacks, `PooledOrderBook` returns the same events, the same sequence, and the same query results as `OrderBook` for that command. This story does not add the price-window reject.

### R9 - Resting maximum fits a 32-bit slot index
`create` uses the S3 arguments in R1. Either maximum `0` still returns no book. `create` also returns no book when the resting maximum is greater than `4294967295`. This create result does not consume a command sequence number.

### R10 - Each price level keeps time order with 32-bit links
Each price level keeps its resting orders in the order they joined that level. Those links are 32-bit indices of resting slots. The level FIFO is not a `std::list`. A newly resting order joins the tail of its price level. S3 stores those price levels in the ladder in R21. The links are internal. The caller uses `create`, `add`, `cancel`, `modify`, `find_order`, `total_resting_orders`, and the queries in R17.

### R11 - Matching stays price-time at the maker price
A crossing order matches the best price first. At that price, it matches the order that has been at the head of the level the longest. Each trade uses the maker's price. The time-in-force rules stay the same as `OrderBook`. A maker that is fully filled leaves the level, and its resting slot is free again. A level with no resting orders is removed.

### R12 - A same-price modify that does not increase quantity keeps place
If `modify` is accepted, the new price equals the resting price, and the new quantity is less than or equal to the current remaining quantity, the order stays in its FIFO place. The events, the sequence, and the later match order are the same as `OrderBook`.

### R13 - A larger quantity or a price change moves the order to the tail
If `modify` is accepted, and either the new quantity is greater than the current remaining quantity or the new price differs from the resting price, the order leaves its old FIFO place and joins the tail of the destination price. If that new price crosses, the order matches by R11, and a positive remainder joins the tail of the new price. The events and the sequence are the same as `OrderBook`.

### R14 - Cancel removes one order and keeps the remaining order
Cancel of a resting id removes that order from its price level. The other orders at that price keep their relative order. The cancelled order's resting slot is free again. The id stays accepted.

### R15 - A rejected command leaves FIFO order unchanged
An add, cancel, or modify that is rejected leaves every resting order in the same FIFO place. A later match still follows the order that was already at the head. S1 capacity rejects and the existing add, cancel, and modify rejects stay unchanged.

### R16 - Commands inside capacity keep the oracle result
If an `add`, `cancel`, or `modify` does not need a slot the book lacks, `PooledOrderBook` returns the same events, the same sequence, the same `find_order` result, and the same `total_resting_orders()` result as `OrderBook`. The other query results are R17. S2 does not add `PriceOutsideWindow`. `OrderBook` is not changed.

### R17 - The other OrderBook queries return the same results
`PooledOrderBook` provides `best_bid`, `best_ask`, `spread`, `bid_level_count`, `ask_level_count`, `depth`, and `level_at`. `best_bid` and `best_ask` return the best price, that level's total quantity, and that level's order count, or empty when that side is empty. `spread` returns the best ask price minus the best bid price, or empty when either side is empty. `bid_level_count` and `ask_level_count` return the number of prices on that side. `depth(side, max_levels)` returns no levels when `max_levels` is `0`. Otherwise it returns up to `max_levels` quotes from the best price outward, and each quote is the price, the total quantity, and the order count. `level_at(side, price)` returns an empty view when that price is absent. Otherwise it returns the level total, the level count, and the resting orders in FIFO order. Each returned order has its id, original quantity, remaining quantity, filled quantity, and cancelled quantity. These results use `Quote`, `OrderView`, and `LevelView` declared on `PooledOrderBook`, with those same fields. Inside capacity, each of these results is the same as `OrderBook`.

### R18 - A query does not change the book or the sequence
Each query in R17 is a read. It returns a copy. It does not consume a sequence number and it does not emit an event. It leaves every resting order, price level, and accepted id unchanged. `depth` and `level_at` may allocate for the returned copy. A query after a rejected command returns the same result as before that reject. `check_invariants` is not added.

### R19 - Create takes the price window and the ladder kind
`create` takes the maximum resting-order count, the maximum accepted-id count, the inclusive minimum price, the inclusive maximum price, and the ladder kind `Direct` or `Ring`. The width of the window is the maximum price minus the minimum price, plus `1`. A price equal to the minimum or the maximum is inside the window. The two-argument create is not kept. A successful create allocates the ladder and the occupancy bitset for that window. Creation does not consume a command sequence number.

### R20 - An invalid window or an earlier create failure returns no book
`create` returns no book when either maximum is `0`, when the resting maximum is greater than `4294967295`, when the minimum price or the maximum price is not greater than `0`, when the minimum price is greater than the maximum price, when the window cannot be allocated, or when the id table cannot be allocated. A minimum price equal to the maximum price is valid. This create result does not consume a command sequence number.

### R21 - Price levels live in the chosen ladder
Each side stores its price levels in the ladder chosen at create. The slot index of a price inside the window is that price minus the minimum price. `Direct` stores a flat ladder. `Ring` stores a circular ladder of the same length. Both kinds use that same index. Each occupied level keeps the R10 FIFO, the total quantity, and the order count. The price-level map is not kept. The ladder and the links are internal.

### R22 - The occupancy bitset finds the best prices, and an empty level is cleared
Each side has a two-level occupancy bitset. Level 0 has one bit per price slot, in 64-bit words. Level 1 has one bit per level-0 word. The best ask is the lowest occupied ask price, found from the low end with `std::countr_zero`. The best bid is the highest occupied bid price, found from the high end with `std::countl_zero`. When the last order leaves a price, that level is empty and its occupancy bit is cleared, so the next best price stays exact.

### R23 - Both ladder kinds use the same window, and the ladder does not move
`Direct` and `Ring` use the same inclusive window. A price below the minimum or above the maximum is outside the window. The window and the ladder kind stay fixed for the life of the book. The ladder does not recenter and does not grow. A later command still uses the constructed minimum price and maximum price.

### R24 - An add price outside the window is PriceOutsideWindow
On `add`, the existing checks run first: quantity `0`, a non-positive price, a duplicate accepted id, an invalid time in force, insufficient `FOK` liquidity, and a crossing `PostOnly`. If one of those checks fails, the result keeps that existing reject reason. If those checks pass, and the price is outside the window, the result is exactly one `Rejected` event with reason `PriceOutsideWindow`. That check runs before `CapacityExhausted`. The book is unchanged. No slot is taken. The rejected id is not accepted. A non-positive price stays `InvalidPrice`.

### R25 - A modify price outside the window is PriceOutsideWindow
On `modify`, the existing checks run first: new quantity `0` as `InvalidQuantity`, a non-positive new price as `InvalidPrice`, and an id that is not resting as `UnknownOrderId`. If one of those checks fails, the result keeps that existing reject reason. If those checks pass, and the new price is outside the window, the result is exactly one `Rejected` event with reason `PriceOutsideWindow`. The book is unchanged. The resting order stays at its old price, quantity, and FIFO place. `cancel` has no price and does not return `PriceOutsideWindow`.

### R26 - A price-window reject consumes a sequence and leaves the book unchanged
A `PriceOutsideWindow` reject consumes a sequence number, the same way the other command rejects do. The first command on a created book returns sequence `1`. The reject does not set or clear an occupancy bit, and it does not change a resting order, a price level, or an accepted id.

### R27 - Commands inside the window keep the oracle result, and queries keep their shapes
If an `add`, `cancel`, or `modify` stays inside capacity and inside the window, `PooledOrderBook` returns the same events, the same sequence, and the same query results as `OrderBook`. The queries in R17 keep the same shapes. `level_at` of a price outside the window returns an empty view, the same as a missing price. A query does not reject, does not consume a sequence, and does not change the book. `Direct` and `Ring` return those same results for the same window and the same commands. `OrderBook` is not changed.

### R28 - One open-addressing table replaces the accepted-id slab
The book keeps one open-addressing table keyed by `OrderId`. The accepted-id slab is not kept. Each entry stores the accepted id, whether that id is resting, and the resting slot index when it is. The table slot count equals the accepted-id maximum. The table is full when that many ids are accepted. `std::unordered_map` is not the id index. The table is internal.

### R29 - The table is allocated at create and does not grow
A successful create allocates the table with one slot for each accepted id allowed by the accepted-id maximum. Every table slot starts empty. The table does not grow. A later command still uses the slot count fixed at create. Creation does not consume a command sequence number.

### R30 - Lookup hashes the id and probes the table
Lookup starts at the id modulo the table slot count and probes linearly until the id is found or an empty slot is reached. Each slot has an occupied flag. Order id `0` is a valid id. Deletion uses backward shift and leaves no tombstone. S4 commands do not remove an accepted id from the table.

### R31 - Cancel, modify, duplicate detection, and find_order use the table
Cancel, modify, duplicate detection, and `find_order` look up the id in the table. They do not scan the resting slab. A resting id is found without scanning the book. When an order stops resting, the table entry stays and the resting flag is cleared. `find_order` then returns empty. A never-resting accept stores the id and leaves the resting flag clear. A query does not change a table entry.

### R32 - A full table is CapacityExhausted after the existing add checks and PriceOutsideWindow
On `add`, the existing checks run first: quantity `0`, a non-positive price, a duplicate accepted id, an invalid time in force, insufficient `FOK` liquidity, and a crossing `PostOnly`. If one of those checks fails, the result keeps that existing reject reason. If those checks pass, and the price is outside the window, the result is `PriceOutsideWindow`. If those checks pass and the price is inside the window, and the table is full, the result is exactly one `Rejected` event with reason `CapacityExhausted`. The book is unchanged. The rejected id is not inserted. The reject consumes a sequence number. The first command on a created book returns sequence `1`. `cancel` and `modify` do not accept a new id, so a full table does not reject them. A duplicate accepted id stays `DuplicateOrderId`.

### R33 - Commands inside capacity and the window keep the oracle result
If an `add`, `cancel`, or `modify` stays inside capacity and inside the window, `PooledOrderBook` returns the same events, the same sequence, and the same query results as `OrderBook`. The queries keep the same shapes. A query does not reject, does not consume a sequence, and does not change the book. `Direct` and `Ring` return those same results for the same window and the same commands. `OrderBook` is not changed. Lookup on the command path does not allocate. S4 does not add the S5 allocation harness.

### R34 - The public methods and `CommandResult` stay the same
S5 does not change `create`, `add`, `cancel`, `modify`, `find_order`, `total_resting_orders`, or the queries in R17. `CommandResult` stays a sequence and a `std::vector` of events. `create` takes no custom allocator. `check_invariants` is not added to `PooledOrderBook`. `OrderBook` is not changed.

### R35 - Create may allocate, and the allocation count starts after create
A successful `create` may allocate the resting slab, the id table, both ladders, and both occupancy bitsets. The S5 allocation count starts after `create` returns. `create` does not consume a command sequence number. The first command on a created book returns sequence `1`.

### R36 - After create, add, cancel, and modify do not allocate the book's own storage
After a successful `create`, an `add`, `cancel`, or `modify` does not allocate heap storage for the resting slab, the id table, the ladders, or the occupancy bitsets. This rule covers a successful command and a rejected command. It covers `Direct` and `Ring`. The returned `CommandResult` event list may allocate and is not counted as book storage. A book-storage allocation fails the check even when the events match `OrderBook`.

### R37 - The test observes allocation after create
The S5 test observes allocation by replacing global `operator new` and `operator delete`, and by counting allocations while a `PooledOrderBook` command runs. The count starts after `create` returns. The count is not a method on the book. An allocation made by `OrderBook` during the oracle comparison is not a `PooledOrderBook` book-storage allocation. One `PooledOrderBook` command is measured at a time.

### R38 - A query keeps its allocation rule and does not change the book
A query does not change the book and does not consume a sequence number. `depth` and `level_at` may allocate for the returned copy. Those copies are not book storage. `best_bid`, `best_ask`, `spread`, `bid_level_count`, `ask_level_count`, `find_order`, and `total_resting_orders` return values. A query leaves the next command sequence unchanged.

### R39 - A command inside capacity and the window matches OrderBook
If an `add`, `cancel`, or `modify` stays inside capacity and inside the price window, `PooledOrderBook` returns the same events, the same sequence, and the same query results as `OrderBook`. An existing reject that both books share is compared the same way. The queries keep the shapes in R17.

### R40 - A capacity or price-window reject is checked on PooledOrderBook only
A `CapacityExhausted` reject or a `PriceOutsideWindow` reject leaves `PooledOrderBook` unchanged. The rejected id is not accepted. The reject consumes a sequence number. The book-storage allocation count for that reject is `0`. That reject is not compared with `OrderBook`, because `OrderBook` does not have those rejects.

### R41 - The suite re-runs the Epic 2 cases, and both builds run the tests
The S5 suite re-runs AC1 through AC44 against `PooledOrderBook` and `OrderBook`. AC1 through AC25 are executed with the covering window in AC35. A command inside capacity and the window is compared with `OrderBook`. A `CapacityExhausted` or `PriceOutsideWindow` reject is checked on `PooledOrderBook` only. `Direct` and `Ring` return the same S5 events, sequences, query results, and book-storage allocation counts for the same window and the same commands. The S5 tests run on the existing Debug build and on the existing sanitizer build in `build-san/`. A sanitizer report fails the sanitizer run. No benchmark is added. A check is not weakened to obtain a pass. Epic 1 story cases are not the S5 oracle set. `OrderBook` is not changed.

## Acceptance Criteria

### AC1 - Zero maximum returns no book
Requirements: R1
`PooledOrderBook::create(0, 3)` returns an empty optional. `PooledOrderBook::create(2, 0)` returns an empty optional. No book is produced.

### AC2 - Positive maxima return a book
Requirements: R1, R2
`PooledOrderBook::create(2, 3)` returns a book. The first command on that book returns sequence `1`.

### AC3 - Two resting orders fill the resting capacity
Requirements: R2, R3, R4, R8
On a book from `create(2, 3)`, a `GTC` buy `#1` at `100` for `10` rests, and a `GTC` buy `#2` at `99` for `10` rests. Each add returns `Accepted` and the same events as `OrderBook`. `find_order` finds both ids.

### AC4 - A third resting add is CapacityExhausted
Requirements: R3, R5, R6
After AC3, a `GTC` buy `#3` at `98` for `10` returns exactly one `Rejected` event with reason `CapacityExhausted`. The sequence is the next sequence. `find_order` for `#1` and `#2` is unchanged. `find_order` for `#3` is empty.

### AC5 - Cancel frees a resting slot and keeps the id accepted
Requirements: R3, R4, R7
After AC4, cancel `#1` returns `Cancelled` for `10`. `find_order` for `#1` is empty. A later `GTC` buy `#3` at `98` for `10` rests and returns `Accepted`. A later add of `#1` returns `DuplicateOrderId`.

### AC6 - A full accepted-id capacity rejects a new id
Requirements: R4, R5, R6
On a book from `create(2, 3)`, rest `#1`, `#2`, and, after cancelling `#1`, rest `#3`. Accepted ids are then `#1`, `#2`, and `#3`. Cancel `#2`. A `GTC` buy `#4` at `97` for `10` returns exactly one `Rejected` event with reason `CapacityExhausted`. `find_order` for `#3` is unchanged. `find_order` for `#4` is empty. A resting slot was free, and the reject is because the id table was full.

### AC7 - An existing reject wins over CapacityExhausted
Requirements: R5
On the AC6 book, before the `#4` add, an add of `#3` with quantity `10` returns `DuplicateOrderId`, not `CapacityExhausted`. An add of a new id with quantity `0` returns `InvalidQuantity`, not `CapacityExhausted`.

### AC8 - A never-resting accept uses only a table entry
Requirements: R3, R4, R8
On a book from `create(1, 2)`, a resting `GTC` sell `#1` at `100` for `10`, then an `IOC` buy `#2` at `100` for `10`, fills `#1` and does not rest. After that fill, `total_resting_orders()` is `0`, and `find_order` for `#1` and `#2` is empty. A later `GTC` buy `#3` at `99` for `10` returns exactly one `Rejected` event with reason `CapacityExhausted`. The resting slot is free, and the reject is because `#1` and `#2` already occupy both table entries.

### AC9 - OrderBook is unchanged
Requirements: R2
The same AC3 commands on `OrderBook` still rest `#1` and `#2`. This story does not change `OrderBook` results.

### AC10 - A resting maximum above the 32-bit slot range returns no book
Requirements: R9
`PooledOrderBook::create(4294967296, 5)` returns an empty optional. `PooledOrderBook::create(0, 5)` returns an empty optional. `PooledOrderBook::create(4, 5)` returns a book. The first command on that book returns sequence `1`.

### AC11 - Three orders at one price match in arrival order
Requirements: R10, R11, R16
On a book from `create(4, 5)`, `GTC` buy `#1` at `100` for `10`, `GTC` buy `#2` at `100` for `10`, and `GTC` buy `#3` at `100` for `10` all rest. A `GTC` sell `#4` at `100` for `10` trades with `#1` for `10` at price `100`. `find_order` for `#1` is empty. `find_order` for `#2` and `#3` still shows remaining `10`. Each command returns the same events and the same sequence as `OrderBook`.

### AC12 - A same-price decrease keeps the order in place
Requirements: R12, R16
After the three AC11 buys, and before the sell, modify `#1` to price `100` and quantity `4`. A later `GTC` sell `#4` at `100` for `4` trades with `#1` for `4` at price `100`. `find_order` for `#1` is then empty. The modify and the sell return the same events and the same sequence as `OrderBook`.

### AC13 - A quantity increase moves the order to the tail
Requirements: R13, R16
After the three AC11 buys, and before the sell, modify `#1` to price `100` and quantity `12`. A later `GTC` sell `#4` at `100` for `10` trades with `#2` for `10` at price `100`. `find_order` for `#2` is then empty. `find_order` for `#1` still shows remaining `12`. The modify and the sell return the same events and the same sequence as `OrderBook`.

### AC14 - A price change moves the order to the tail of the new price
Requirements: R13, R16
On a book from `create(4, 5)`, `GTC` buy `#1` at `100` for `10` rests, and `GTC` buy `#2` at `99` for `10` rests. Modify `#1` to price `99` and quantity `10`. A later `GTC` sell `#3` at `99` for `10` trades with `#2` for `10` at price `99`. `find_order` for `#2` is empty. `find_order` for `#1` still shows price `99` and remaining `10`. The modify and the sell return the same events and the same sequence as `OrderBook`.

### AC15 - Cancel removes one order and keeps the others in order
Requirements: R11, R14, R16
After the three AC11 buys, cancel `#2` returns `Cancelled` for `10`. `find_order` for `#2` is empty. A `GTC` sell `#4` at `100` for `10` trades with `#1` for `10` at price `100`. A further `GTC` sell `#5` at `100` for `10` trades with `#3` for `10` at price `100`. These commands return the same events and the same sequence as `OrderBook`.

### AC16 - A rejected add leaves the head in place
Requirements: R15, R16
After the three AC11 buys, an add of a new id with quantity `0` returns `InvalidQuantity`. A later `GTC` sell `#4` at `100` for `10` still trades with `#1` for `10` at price `100`. The reject and the sell return the same events and the same sequence as `OrderBook`.

### AC17 - OrderBook still matches the earliest order first
Requirements: R16
The same AC11 commands on `OrderBook` trade the sell with `#1` for `10` at price `100`. This story does not change `OrderBook` results.

### AC18 - A same-price modify that keeps the quantity keeps place
Requirements: R12, R16
After the three AC11 buys, and before the sell, modify `#1` to price `100` and quantity `10`. A later `GTC` sell `#4` at `100` for `10` trades with `#1` for `10` at price `100`. `find_order` for `#1` is then empty. The modify and the sell return the same events and the same sequence as `OrderBook`.

### AC19 - A crossing price change matches at the maker price
Requirements: R11, R13, R16
On a book from `create(4, 5)`, `GTC` buy `#1` at `100` for `10` rests, and `GTC` sell `#2` at `101` for `10` rests. Modify `#1` to price `101` and quantity `10`. That modify trades with `#2` for `10` at price `101`. `find_order` for `#1` and `#2` is empty. The modify returns the same events and the same sequence as `OrderBook`.

### AC20 - An empty book returns empty query results
Requirements: R17, R18
On a book from `create(4, 5)`, before any command, `best_bid`, `best_ask`, and `spread` are empty. `bid_level_count()` and `ask_level_count()` are `0`. `depth(Buy, 0)` and `depth(Buy, 5)` return no levels. `level_at(Buy, 100)` returns an empty view. The next command returns sequence `1`. Each of these query results is the same as `OrderBook`.

### AC21 - Best bid and level_at follow arrival order
Requirements: R10, R17, R18
On a book from `create(4, 5)`, `GTC` buy `#1` at `100` for `10`, `GTC` buy `#2` at `100` for `10`, and `GTC` buy `#3` at `100` for `10` all rest. `best_bid` is price `100`, total `30`, count `3`. `level_at(Buy, 100)` lists `#1`, then `#2`, then `#3`. Each listed order has original `10`, remaining `10`, filled `0`, and cancelled `0`. The level total is `30` and the count is `3`. These query results are the same as `OrderBook`. The three adds return sequences `1`, `2`, and `3`. The queries leave the next command at sequence `4`.

### AC22 - level_at follows a kept place and a lost place
Requirements: R12, R13, R17
After the three AC21 buys, modify `#2` to price `100` and quantity `4`. `level_at(Buy, 100)` still lists `#1`, then `#2`, then `#3`. `#2` has remaining `4` and cancelled `6`. `best_bid` total is `24`. Then modify `#1` to price `100` and quantity `12`. `level_at(Buy, 100)` lists `#2` remaining `4`, then `#3` remaining `10`, then `#1` remaining `12`. `best_bid` is price `100`, total `26`, count `3`. These query results are the same as `OrderBook`.

### AC23 - Best ask, spread, depth, and a missing price
Requirements: R17, R18
After AC22, a `GTC` sell `#4` at `101` for `5` rests. `best_ask` is price `101`, total `5`, count `1`. `spread` is `1`. `bid_level_count()` is `1`. `ask_level_count()` is `1`. `depth(Buy, 0)` returns no levels. `depth(Buy, 5)` returns one quote, price `100`, total `26`, count `3`. `depth(Sell, 1)` returns one quote, price `101`, total `5`, count `1`. `level_at(Sell, 100)` returns an empty view. On a separate book from `create(4, 5)`, `GTC` buy `#1` at `100` for `10` and `GTC` buy `#2` at `99` for `10` rest, and `depth(Buy, 2)` returns price `100` and then price `99`. These query results are the same as `OrderBook`. The sell returns sequence `6`. The queries leave the next command on the first book at sequence `7`.

### AC24 - A rejected command leaves the query results unchanged
Requirements: R15, R17, R18
After AC23, on the book that holds the sell, an add of a new id with quantity `0` returns `InvalidQuantity`. The query results from AC23 stay the same. The reject returns sequence `7`. A later query does not consume a sequence, and the next command returns sequence `8`.

### AC25 - OrderBook query results are unchanged
Requirements: R17
The same AC21 through AC23 commands on `OrderBook` return the same query results. This story does not change `OrderBook` results.

### AC26 - An invalid S3 create returns no book
Requirements: R1, R9, R19, R20
`create(4, 5, 0, 110, Direct)` returns an empty optional. `create(4, 5, 110, 90, Direct)` returns an empty optional. `create(4, 5, 90, 0, Direct)` returns an empty optional. `create(0, 5, 90, 110, Direct)` returns an empty optional. `create(4, 5, 90, 110, Direct)` returns a book. `create(4, 5, 100, 100, Ring)` returns a book. The first command on each created book returns sequence `1`.

### AC27 - The inclusive window bounds can rest
Requirements: R19, R21, R23, R27
On a book from `create(4, 5, 90, 110, Direct)`, a `GTC` buy `#1` at `90` for `10` rests, and a `GTC` sell `#2` at `110` for `5` rests. `best_bid` is price `90`, total `10`, count `1`. `best_ask` is price `110`, total `5`, count `1`. `spread` is `20`. These commands and query results are the same as `OrderBook`.

### AC28 - An outside-window add is PriceOutsideWindow, and an existing reject still wins
Requirements: R15, R24, R26, R27
On a book from `create(4, 5, 90, 110, Direct)`, a `GTC` buy `#1` at `100` for `10` rests, and a `GTC` buy `#2` at `99` for `10` rests. A `GTC` buy `#3` at `89` for `10` returns exactly one `Rejected` event with reason `PriceOutsideWindow`. The sequence is `3`. `best_bid` stays price `100`, total `10`, count `1`. `bid_level_count()` stays `2`. `find_order` for `#3` is empty. A later `GTC` buy `#3` at `111` for `10` returns `PriceOutsideWindow` at sequence `4`. On that same book, an add of a new id at price `89` with quantity `0` returns `InvalidQuantity`, not `PriceOutsideWindow`. An add of `#1` at price `89` for `10` returns `DuplicateOrderId`, not `PriceOutsideWindow`. On a separate empty book from `create(4, 5, 90, 110, Direct)`, a `FOK` buy at `89` for `10` returns `FokInsufficientLiquidity`, not `PriceOutsideWindow`.

### AC29 - An outside-window price wins over CapacityExhausted
Requirements: R5, R24, R26
On a book from `create(1, 3, 90, 110, Direct)`, a `GTC` buy `#1` at `100` for `10` rests. A `GTC` buy `#2` at `89` for `10` returns `PriceOutsideWindow`, not `CapacityExhausted`. `find_order` for `#1` is unchanged. `find_order` for `#2` is empty. A later `GTC` buy `#2` at `99` for `10` returns `CapacityExhausted`.

### AC30 - An outside-window modify is PriceOutsideWindow, and an existing modify reject still wins
Requirements: R15, R25, R26
On a book from `create(4, 5, 90, 110, Direct)`, a `GTC` buy `#1` at `100` for `10` rests. Modify `#1` to price `89` and quantity `10` returns exactly one `Rejected` event with reason `PriceOutsideWindow`. `find_order` for `#1` still shows price `100` and remaining `10`. Modify `#1` to price `89` and quantity `0` returns `InvalidQuantity`, not `PriceOutsideWindow`. Modify `#1` to price `0` and quantity `10` returns `InvalidPrice`, not `PriceOutsideWindow`. Modify `#2` to price `89` and quantity `10` returns `UnknownOrderId`, not `PriceOutsideWindow`. After those rejects, `#1` still rests at `100` for `10`.

### AC31 - Clearing the best level moves the best price
Requirements: R11, R22, R27
On a book from `create(4, 5, 90, 110, Direct)`, a `GTC` buy `#1` at `100` for `10` rests, and a `GTC` buy `#2` at `99` for `10` rests. Cancel `#1`. `best_bid` becomes price `99`, total `10`, count `1`. `level_at(Buy, 100)` returns an empty view. `bid_level_count()` is `1`. These results are the same as `OrderBook`.

### AC32 - Queries inside the window match OrderBook, and an outside price is an empty view
Requirements: R17, R18, R22, R27
On a book from `create(4, 5, 90, 110, Direct)`, a `GTC` buy `#1` at `100` for `10` rests, a `GTC` buy `#2` at `99` for `10` rests, and a `GTC` sell `#3` at `101` for `5` rests. `best_bid` is price `100`, total `10`, count `1`. `best_ask` is price `101`, total `5`, count `1`. `spread` is `1`. `depth(Buy, 2)` returns price `100` and then price `99`. `level_at(Buy, 100)` lists `#1`. `level_at(Buy, 89)` returns an empty view. On `OrderBook`, the same commands return those same query results, and `level_at(Buy, 89)` is an empty view because that price is absent. The three adds return sequences `1`, `2`, and `3`. The queries leave the next command at sequence `4`.

### AC33 - The ring ladder uses the same window and the same results
Requirements: R21, R23, R27
The AC27, AC28, AC31, and AC32 commands, run on `create` with the same counts and the same window and with ladder kind `Ring`, return the same events, the same sequences, and the same query results as the `Direct` book. After those commands, a `GTC` buy at `89` still returns `PriceOutsideWindow`. The window is still `90` through `110`.

### AC34 - OrderBook is unchanged by the ladder story
Requirements: R27
The same AC27 commands on `OrderBook` rest the buy at `90` and the sell at `110`. This story does not change `OrderBook` results.

### AC35 - Earlier create cases use the S3 create and a covering window
Requirements: R1, R19, R27
AC1, AC2, and AC10 are executed with the S3 create, minimum price `1`, maximum price `1000`, and ladder kind `Direct`. Each other criterion from AC3 through AC25 that creates a book uses that same covering window and `Direct`. Every price named in AC1 through AC25 is inside `1` through `1000`. Those criteria keep their previously approved events, sequences, and query results.

### AC36 - A valid S4 create returns a book and the first command is sequence 1
Requirements: R1, R20, R28, R29
`create(4, 5, 90, 110, Direct)` returns a book. The first command on that book returns sequence `1`. `create(4, 5, 0, 110, Direct)` returns an empty optional. `create(0, 5, 90, 110, Direct)` returns an empty optional.

### AC37 - A colliding id is found, and a cancelled id stays accepted
Requirements: R4, R30, R31, R33
On a book from `create(4, 5, 90, 110, Direct)`, a `GTC` buy `#1` at `100` for `10` rests, and a `GTC` buy `#2` at `99` for `10` rests. Cancel `#1` returns `Cancelled` for `10`. `find_order` for `#1` is empty. A later add of `#1` returns `DuplicateOrderId`. A `GTC` buy `#6` at `100` for `10` rests. `find_order` for `#6` shows price `100` and remaining `10`. `find_order` for `#2` still shows remaining `10`. These commands and `find_order` results are the same as `OrderBook`. The adds, the cancel, and the duplicate reject return sequences `1` through `5`.

### AC38 - Order id 0 can be accepted, found, and cancelled
Requirements: R30, R31, R33
On a book from `create(4, 5, 90, 110, Direct)`, a `GTC` buy `#0` at `100` for `10` rests. `find_order` for `#0` shows price `100` and remaining `10`. Cancel `#0` returns `Cancelled` for `10`. `find_order` for `#0` is then empty. A later add of `#0` returns `DuplicateOrderId`. These commands and `find_order` results are the same as `OrderBook`.

### AC39 - A full table rejects a new id with CapacityExhausted
Requirements: R4, R5, R28, R32
On a book from `create(4, 5, 90, 110, Direct)`, rest `#1` at `100`, rest `#2` at `99`, cancel `#1`, rest `#6` at `100`, rest `#3` at `98`, and rest `#4` at `97`. Five ids are then accepted. Cancel `#2`. A resting slot is free. A `GTC` buy `#7` at `96` for `10` returns exactly one `Rejected` event with reason `CapacityExhausted`. The sequence is `8`. `find_order` for `#6` is unchanged. `find_order` for `#7` is empty. A later add of `#2` returns `DuplicateOrderId`.

### AC40 - An existing reject and PriceOutsideWindow win over a full table
Requirements: R24, R32
On a book prepared as AC39 through the cancel of `#2`, and before a new id is added, an add of `#6` with quantity `10` returns `DuplicateOrderId`, not `CapacityExhausted`. An add of a new id with quantity `0` returns `InvalidQuantity`, not `CapacityExhausted`. A `GTC` buy `#7` at `89` for `10` returns `PriceOutsideWindow`, not `CapacityExhausted`. `find_order` for `#7` is empty.

### AC41 - Cancel and modify of a colliding id keep the oracle result
Requirements: R7, R31, R33
After the AC37 commands, modify `#6` to price `100` and quantity `4`. `find_order` for `#6` shows remaining `4`. Cancel `#6` returns `Cancelled` for `4`. `find_order` for `#6` is then empty. Modify `#1` to price `100` and quantity `10` returns `UnknownOrderId`. These commands return the same events and the same sequence as `OrderBook`.

### AC42 - A never-resting accept occupies a table entry
Requirements: R4, R31, R32
On a book from `create(1, 2, 1, 1000, Direct)`, a resting `GTC` sell `#1` at `100` for `10`, then an `IOC` buy `#2` at `100` for `10`, fills `#1` and does not rest. After that fill, `total_resting_orders()` is `0`, and `find_order` for `#1` and `#2` is empty. A later `GTC` buy `#3` at `99` for `10` returns exactly one `Rejected` event with reason `CapacityExhausted`. The resting slot is free, and the reject is because `#1` and `#2` already occupy both table entries.

### AC43 - Earlier criteria keep their results, and Ring matches Direct
Requirements: R27, R33
AC1 through AC35 keep their previously approved events, sequences, and query results. The AC36 through AC42 commands, run on `create` with the same counts and the same window and with ladder kind `Ring`, return the same events, the same sequences, and the same query results as the `Direct` book.

### AC44 - OrderBook is unchanged by the id-table story
Requirements: R33
The same AC37 commands on `OrderBook` rest `#2` and `#6`, and `find_order` for `#1` is empty. This story does not change `OrderBook` results.

### AC45 - Create may allocate, and the first command is sequence 1
Requirements: R34, R35
`create(4, 5, 90, 110, Direct)` returns a book. Create may allocate the book's storage. The allocation count starts after `create` returns. The first command on that book returns sequence `1`. `create` takes no custom allocator. `check_invariants` is not a method on that book.

### AC46 - Rest, match, modify, and cancel allocate no book storage and match OrderBook
Requirements: R36, R37, R39
On the AC45 book, after the allocation count starts, a `GTC` buy `#1` at `100` for `10` rests at sequence `1`. A `GTC` buy `#2` at `99` for `10` rests at sequence `2`. A `GTC` sell `#3` at `100` for `4` returns sequence `3`, with `Accepted` and one `Trade` of `4` at `100` against `#1`. `find_order` for `#1` then shows remaining `6`. Modify `#2` to price `99` and quantity `6` returns sequence `4`, and `#2` keeps its place. Cancel `#1` returns sequence `5` and `Cancelled` for `6`. After the cancel, `find_order` for `#1` is empty, and `best_bid` is price `99`, total `6`, count `1`. Each of those commands has a book-storage allocation count of `0`. The returned event list may allocate and is not counted. Each command returns the same events, the same sequence, and the same query results as `OrderBook`.

### AC47 - Queries may allocate for the returned copy and leave the sequence
Requirements: R38
After AC46, `depth(Buy, 2)` and `level_at(Buy, 99)` may allocate for the returned copy. Those copies are not book storage. The sequence stays `5`. The book is unchanged. `level_at(Buy, 99)` lists `#2` with remaining `6`. The next command returns sequence `6`. These query results are the same as `OrderBook`.

### AC48 - A shared reject matches OrderBook and allocates no book storage
Requirements: R36, R39, R40
After AC47, a `GTC` buy `#4` with quantity `0` returns exactly one `Rejected` event with reason `InvalidQuantity`. The sequence is `6`. The book is unchanged. `find_order` for `#2` still shows remaining `6`. The book-storage allocation count is `0`. The reject returns the same events and the same sequence as `OrderBook`.

### AC49 - PriceOutsideWindow leaves the book unchanged and is not compared with OrderBook
Requirements: R36, R40
After AC48, a `GTC` buy `#4` at `89` for `10` returns exactly one `Rejected` event with reason `PriceOutsideWindow`. The sequence is `7`. `find_order` for `#4` is empty. `best_bid` stays price `99`, total `6`, count `1`. The book-storage allocation count is `0`. This reject is not compared with `OrderBook`. A later modify of `#2` to price `89` and quantity `6` returns `PriceOutsideWindow` at sequence `8`. `find_order` for `#2` still shows price `99` and remaining `6`. That modify also has a book-storage allocation count of `0`, and it is not compared with `OrderBook`.

### AC50 - CapacityExhausted leaves the book unchanged and is not compared with OrderBook
Requirements: R36, R40
On a separate book from `create(1, 2, 90, 110, Direct)`, a `GTC` buy `#1` at `100` for `10` rests at sequence `1`. A `GTC` buy `#2` at `99` for `10` returns exactly one `Rejected` event with reason `CapacityExhausted`. The sequence is `2`. `find_order` for `#1` still shows remaining `10`. `find_order` for `#2` is empty. The book-storage allocation count for that reject is `0`. This reject is not compared with `OrderBook`.

### AC51 - Ring matches Direct for the S5 trace
Requirements: R36, R41
The AC45 through AC50 commands, run on `create` with the same counts and the same window and with ladder kind `Ring`, return the same events, the same sequences, the same query results, and the same book-storage allocation counts as the `Direct` book.

### AC52 - AC1 through AC44 are re-run against both books
Requirements: R39, R40, R41
The S5 suite re-runs AC1 through AC44. AC1 through AC25 use the covering window in AC35. Each re-run keeps that criterion's approved events, sequences, and query results on `PooledOrderBook`. A command that stays inside capacity and the price window returns the same events, the same sequence, and the same query results as `OrderBook`. A `CapacityExhausted` or `PriceOutsideWindow` reject leaves `PooledOrderBook` unchanged and is not compared with `OrderBook`. Each measured `add`, `cancel`, and `modify` has a book-storage allocation count of `0`.

### AC53 - The Debug build and the sanitizer build both run the S5 tests
Requirements: R41
The AC45 through AC52 checks run on the existing Debug build and on the existing sanitizer build in `build-san/`. A sanitizer report fails the sanitizer run. No benchmark is added. A check is not weakened to obtain a pass.

### AC54 - OrderBook is unchanged by the oracle story
Requirements: R34, R39, R41
The same AC46 commands on `OrderBook` rest `#2` with remaining `6`, and `find_order` for `#1` is empty after the cancel. This story does not change `OrderBook` results.

## Constraints
- ISO C++20. The existing warning flags stay in force.
- One caller thread. No latency target.
- `OrderBook` remains the oracle and is not modified by this story.
- Creation may allocate. The S5 allocation count starts after `create` returns.
- After `create`, `add`, `cancel`, and `modify` do not allocate the book's own storage. The returned event list may allocate and is not counted as book storage.
- The S5 test observes allocation by replacing global `operator new` and `operator delete`.
- The S5 tests run on the existing Debug build and on the existing sanitizer build in `build-san/`. No benchmark is added.
- A check is not weakened to obtain a pass.
- `CapacityExhausted` remains the full-pool reject name, including a full id table.
- `PriceOutsideWindow` is the outside-window reject name.
- S3 stores price levels in the ladder. The price-level map is not kept. `depth` and `level_at` may allocate for the returned copy.
- The ladder and both occupancy bitsets are allocated at create. The ladder does not grow.
- The id table is allocated at create. The table does not grow. Lookup on the command path does not allocate.
- `check_invariants` is not added to `PooledOrderBook`.
- AC1 through AC25 are executed with the S3 create as AC35 states.

## Out of Scope
- `check_invariants` on `PooledOrderBook`.
- Changing `OrderBook`.
- Changing `CommandResult` or the public methods.
- A custom allocator on `create`.
- Counting the returned event list, or the `depth` and `level_at` copies, as book-storage allocations.
- `Market` orders, networking, threads, and benchmarks.
- Recentering or growing the ladder.
- Growing the id table after create.
- Removing an accepted id from the table.
- Epic 1 story cases as the S5 oracle set.
- Weakening a check to obtain a pass.

## Unresolved Ambiguities (if any)
- None for S5. The user locked the prototype v6 choices: the returned event list is excluded from the book-storage allocation check, allocation is observed with global `operator new` and `operator delete` after `create`, AC1 through AC44 are re-run and compared only inside capacity and the price window, and the tests run on the Debug build and the sanitizer build.
