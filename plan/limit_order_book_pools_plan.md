# Implementation Plan: E2-S1, E2-S2, E2-S3, E2-S4, and E2-S5 Pre-allocated pools, intrusive FIFO, queries, flat ladder, id table, and oracle checks

## Scope
- Specification: `specify/limit_order_book_pools_spec.md` (`APPROVED`)
- Sub-Tasks: `specify/limit_order_book_pools_subtasks.md`
- ST1 is already planned and implemented: R1, R2, AC1, AC2, and AC9. Those sections stay.
- ST2 is already planned and implemented: R3, R4, R5, R6, R7, R8, and AC3 through AC8. Those sections stay.
- ST3 is already planned and implemented: R9, R10, R11, R14, R15, R16, and AC10, AC11, AC15, and AC16. Those sections stay.
- ST4 is already planned and implemented: R12, R13, R16, and AC12, AC13, AC14, AC17, AC18, and AC19. Those sections stay.
- ST5 is already planned and implemented: R17, R18, and AC20, AC21, AC22, AC23, AC24, and AC25. Those sections stay.
- `/verify` ST5 on 24 Dec 2026 is `PASS`. R1–R18 and AC1–AC25 passed.
- ST6 is already planned and implemented: R1, R9, R19, R20, AC26, and AC35. Those sections stay.
- `/verify` ST6 on 25 Dec 2026 is `UNVERIFIED`. R1–R9 and R11–R20 passed. AC1–AC27, AC34, and AC35 passed. R10 and R21–R27 are UNVERIFIED. AC28–AC33 are UNVERIFIED. No executed check failed.
- ST7 is already planned and implemented: R10, R21, R22, R23, R27, AC27, AC31, AC32, AC33, and AC34. Those sections stay.
- `/verify` ST7 on 25 Dec 2026 is `UNVERIFIED`. R1–R23 and R27 passed. AC1–AC27, AC31, AC32, AC34, and AC35 passed. R24–R26 are UNVERIFIED. AC28–AC30 and AC33 are UNVERIFIED. No executed check failed.
- ST8 is already planned and implemented: R24, R25, R26, R27, AC28, AC29, and AC30. Those sections stay.
- `/verify` ST8 on 25 Dec 2026 is `PASS`. R1–R27 and AC1–AC35 passed. No executed check failed.
- ST9 is already planned and implemented: R2, R4, R20, R28, R29, R30, R31, and AC36, AC37, AC38, and AC43. Those sections stay.
- `/verify` ST9 on 25 Dec 2026 is `PASS`. R1–R33 and AC1–AC44 passed. No executed check failed.
- ST10 is already planned and implemented: R5, R7, R32, R33, and AC39, AC40, AC41, AC42, and AC44. Those sections stay.
- `/verify` ST10 on 25 Dec 2026 is `PASS`. R1–R33 and AC1–AC44 passed. No executed check failed.
- ST11 is already planned and implemented: R34, R35, R36, R37, R38, and AC45, AC46, AC47, AC48, AC49, AC50, and AC51. Those sections stay.
- `/verify` ST11 on 25 Dec 2026 is `UNVERIFIED`. R1–R40 passed. AC1–AC51 and AC54 passed. R41, AC52, and AC53 are UNVERIFIED. No executed check failed.
- This update plans **ST12 only**: R39, R40, R41, and AC52, AC53, and AC54. ST12 keeps AC1 through AC51 passing.
- The ST1 and ST3 sections below still describe the earlier two-argument `create`. ST6 replaced that create. The earlier sections stay as the record of those steps.
- The ST3 R10 section still stores price levels in the bid map and the ask map. ST7 moved those levels onto the ladder. The earlier R10 section stays as the record of ST3.
- The ST5 R17 section still reads `best_bid`, `best_ask`, level counts, `depth`, and `level_at` from the maps. ST7 reads those queries from the ladder and the occupancy bitset. The earlier R17 section stays as the record of ST5.
- The ST7 sections still say ST7 does not add `PriceOutsideWindow`. ST8 adds that reject. The ST7 sections stay as the record of ST7.
- The ST2 R4 section still stores accepted ids in the accepted-id slab. ST9 replaces that slab with the id table. The earlier R4 section stays as the record of ST2.
- `OrderBook` is not modified.
- `PooledOrderBook::create` already takes the two maxima, the inclusive window, and `Direct` or `Ring`. Price levels already live in the ladder. The occupancy bitset already finds the best prices. Add already checks quantity `0`, a non-positive price, a duplicate id, an invalid time in force, insufficient `FOK` liquidity, a crossing `PostOnly`, `PriceOutsideWindow`, and then `CapacityExhausted`. Modify already checks `InvalidQuantity`, `InvalidPrice`, `UnknownOrderId`, and `PriceOutsideWindow`. `RejectReason` ends at `PriceOutsideWindow`.
- Duplicate detection, `find_order`, `cancel`, and `modify` already look up the id table. `accepted_records_` is gone. Id lookup does not scan `resting_slots_`.
- ST8 already appended `PriceOutsideWindow`. ST9 and ST10 do not change that reject order.
- A `PriceOutsideWindow` reject consumes a sequence and leaves the book unchanged. The ladder does not recenter or grow. `level_at` of a price outside the window stays an empty view and does not reject.
- Commands inside capacity and inside the window still match `OrderBook`. An outside-window add or modify is a pooled reject. `OrderBook` still accepts those prices, so those commands are not compared with `OrderBook`.
- ST9 replaced the accepted-id slab with one open-addressing table. The table slot count equals the accepted-id maximum. Lookup hashes the id modulo that count and probes linearly. Each slot has an occupied flag, so order id `0` stays valid. Cancel or fill clears the resting flag and keeps the accepted entry. `create` returns no book when the table cannot be allocated.
- ST9 kept the existing `CapacityExhausted` path, using the table as the accepted-id bound. ST10 keeps that path and adds the dedicated full-table cases AC39, AC40, AC41, AC42, and AC44, and the AC43 Ring sentences for those cases.
- The approved AC39 full-table reject is sequence `8`. Prototype v5 step 11 names sequence `9` because that walkthrough also re-adds `#1` before the later rests. ST10 follows the approved specification.
- `check_invariants` stays out. ST10 left the S5 allocation harness out. ST11 adds that harness.
- ST11 does not change `create`, `add`, `cancel`, `modify`, or the queries. `CommandResult` stays a sequence and a `std::vector` of events. `create` takes no custom allocator.
- After `create`, the current command path writes into the resting slab, the id table, the ladders, and the occupancy bitsets. It does not grow those containers. The heap allocations on `add`, `cancel`, and `modify` are the returned event list. `depth` and `level_at` allocate for the returned copy.
- ST11 adds the allocation counter in the test binary. The counter starts after `create` returns. A book-storage allocation fails the test. The returned event list is excluded. `depth` and `level_at` copies are excluded.
- AC46, AC47, and AC48 compare the named commands with `OrderBook`, because those criteria say so. ST11 left the full AC1 through AC44 re-run, the sanitizer build, and AC52 through AC54 for ST12.
- R39, R40, and R41 stay grouped with ST12. ST11 still executes the AC46 through AC51 sentences that cite those requirements.
- ST12 re-runs AC1 through AC44 in the S5 suite. AC1 through AC25 use the covering window `1` through `1000` and `Direct`. Each measured `add`, `cancel`, and `modify` has a book-storage allocation count of `0`.
- A command inside capacity and the window is compared with `OrderBook`. A `CapacityExhausted` or `PriceOutsideWindow` reject is checked on `PooledOrderBook` only.
- AC33 and AC43 are re-run on `Ring`. `Ring` returns the same events, sequences, query results, and book-storage allocation counts as `Direct`.
- AC45 through AC52 run on the Debug build and on the sanitizer build in `build-san/`. A sanitizer report fails that run. No benchmark is added. A check is not weakened.
- The ST12 test is `tests/e2_st12_oracle.cpp`, ctest `e2_st12`. The ST11 test stays. `OrderBook` is not modified.
- Compile in the open project folder. Do not create a `build/` directory in the session worktree. Patch each `CMakeLists.txt` in place. Do not copy the session `CMakeLists.txt` over the open-folder file, which still has `LOB_SANITIZE` and `st15`.

## R1 - Factory creation (Sub-Task: ST1)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st1_create.cpp`
- `CMakeLists.txt`

### Changes
- Already implemented. `PooledOrderBook::create` takes the two maxima and returns `std::optional<PooledOrderBook>`. Either maximum `0` returns an empty optional. Creation does not consume a sequence number. The price window and the ladder kind are not arguments.
- ST2 does not change `create`.

### Tests
- `tests/e2_st1_create.cpp` stays. `create(0, 3)` and `create(2, 0)` are empty. `create(2, 3)` holds a book.

### Verification
- `./build/e2_st1_create`

## R2 - Two capacities (Sub-Task: ST1)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st1_create.cpp`

### Changes
- Already implemented for creation. A successful `create` stores both maxima and allocates the two private slabs. The public commands are `add`, `cancel`, and `modify`.
- ST2 uses those slabs as the capacity bound. A created book holds at most `max_resting` resting orders and at most `max_accepted` accepted ids. The pools stay private.
- The ST1 quantity-`0` add still returns sequence `1` and `InvalidQuantity`, and it still does not take a slot.

### Tests
- `tests/e2_st1_create.cpp` stays.
- The ST2 tests below rest orders up to each capacity and then show the next add is rejected. Those runs are the capacity observation for R2.

### Verification
- `./build/e2_st1_create`
- `./build/e2_st2_slots`

## R3 - Resting slot lifetime (Sub-Task: ST2)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st2_slots.cpp`
- `CMakeLists.txt`

### Changes
- A resting slot holds one resting order. Taking a slot marks one free resting index occupied. The slot stores the order fields needed to match, cancel, modify, and answer `find_order`.
- When that order stops resting, its resting slot becomes free and a later resting order may use it. A fill, a cancel, and a modify that leaves no remainder all free the slot.
- An accepted order that never rests does not take a resting slot. An `IOC` remainder, a complete fill, and a `FOK` fill take no resting slot.
- Before any book change, an `add` that would rest a remainder while no resting slot is free is rejected. The match is not applied.
- `CMakeLists.txt` adds executable `e2_st2_slots` from `tests/e2_st2_slots.cpp`, linked to `lob` and `GTest::gtest_main`, with the existing warning flags, and ctest name `e2_st2`. Existing targets stay.

### Tests
- AC3 rests `#1` and `#2` on `create(2, 3)` and finds both ids.
- AC4 then shows a third rest is rejected while those two still rest.
- AC5 cancels `#1` and rests `#3` in the freed slot.
- AC8 fills the only resting slot, then shows `total_resting_orders()` is `0` and a later rest is rejected only because accepted ids are full.

### Verification
- `./build/e2_st2_slots`
- `ctest --test-dir build -R e2_st2`

## R4 - Accepted-id slot lifetime (Sub-Task: ST2)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `include/lob/types.hpp`
- `tests/e2_st2_slots.cpp`

### Changes
- Append `CapacityExhausted` after `InvalidTimeInForce`. Do not reorder the existing reject reasons.
- When an id is accepted, it occupies one accepted-id record. That record stays after the order fills or is cancelled. The index is not returned to the free accepted count.
- A later add of that id is `DuplicateOrderId`. The duplicate check reads accepted-id records, including ids that are no longer resting.
- A rejected id that was never accepted does not occupy an accepted-id record. A later valid add may use that id.
- An `IOC` or `FOK` accept that never rests still occupies one accepted-id record.

### Tests
- AC5 re-adds `#1` after the cancel and expects `DuplicateOrderId`.
- AC6 fills all three accepted-id records, frees a resting slot, and expects the next new id to be `CapacityExhausted`.
- AC7 adds the already accepted `#3` and expects `DuplicateOrderId`.
- AC8 accepts `#1` and `#2` without leaving either id resting, then rejects `#3` because both accepted-id records are kept.

### Verification
- `./build/e2_st2_slots`

## R5 - Capacity reject on add (Sub-Task: ST2)

### Files
- `include/lob/types.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st2_slots.cpp`

### Changes
- `PooledOrderBook::add` takes one sequence first, then runs the existing checks in the current `OrderBook` order: quantity `0`, a non-positive price, a duplicate accepted id, an invalid time in force, insufficient `FOK` liquidity, and a crossing `PostOnly`. A failed check keeps that existing reason and takes no slot.
- Only after those checks pass, reject with exactly one `Rejected` event and reason `CapacityExhausted` when the add would accept a new id and no accepted-id record is free, or when the add would rest a remainder and no resting slot is free.
- Decide whether a remainder would rest before changing the book. `GTC` and a non-crossing `PostOnly` rest a positive remainder. `IOC` and `FOK` do not rest. A complete fill does not rest.
- A `CapacityExhausted` reject leaves the book unchanged. No slot is taken. The rejected id is not accepted. Resting orders and their `find_order` results stay as they were.
- If both slabs have a free record when the add needs them, apply the same accept, match, `IOC` cancel, and rest results as `OrderBook`. A maker that is fully filled frees its resting slot. The taker takes a resting slot only when a remainder rests.

### Tests
- AC4: after AC3, `GTC` buy `#3` at `98` for `10` returns one `CapacityExhausted` reject. `find_order` for `#1` and `#2` is unchanged. `find_order` for `#3` is empty.
- AC6: after the accepted-id records are full and a resting slot is free, `GTC` buy `#4` at `97` for `10` returns one `CapacityExhausted` reject. `find_order` for `#3` is unchanged. `find_order` for `#4` is empty.
- AC7: on that AC6 book, before the `#4` add, an add of `#3` with quantity `10` returns `DuplicateOrderId`, and an add of a new id with quantity `0` returns `InvalidQuantity`.
- AC8: on `create(1, 2)`, after the `IOC` fill, `GTC` buy `#3` at `99` for `10` returns one `CapacityExhausted` reject.

### Verification
- `./build/e2_st2_slots`

## R6 - Sequence on a capacity reject (Sub-Task: ST2)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st2_slots.cpp`

### Changes
- Every `add`, `cancel`, and `modify` takes the next sequence before its checks, including a `CapacityExhausted` reject. The first command on a created book returns sequence `1`.
- A capacity reject does not roll the sequence back.

### Tests
- AC3 compares each pooled add sequence with the same add on `OrderBook`. The two rests are sequences `1` and `2`.
- AC4 asserts the `#3` reject is the next sequence, which is `3` on that book.
- AC6 asserts the `#4` reject is the next sequence on the AC6 book.
- AC8 asserts the `#3` reject is sequence `3` on the `create(1, 2)` book.
- The ST1 test still shows the first command on `create(2, 3)` returns sequence `1`.

### Verification
- `./build/e2_st2_slots`
- `./build/e2_st1_create`

## R7 - Cancel and modify do not take a new accepted-id record (Sub-Task: ST2)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st2_slots.cpp`

### Changes
- `cancel` and `modify` keep the current `OrderBook` reject order and reasons. `cancel` of a non-resting id is `UnknownOrderId`. `modify` checks quantity `0`, then a non-positive price, then a non-resting id.
- Neither command accepts a new id, so neither takes a new accepted-id record. Neither returns `CapacityExhausted`.
- A successful cancel frees that order's resting slot and keeps the id accepted.
- A modify that leaves a resting remainder keeps that order's resting slot. A modify that removes the order from the book frees its resting slot.
- Modify results otherwise match `OrderBook`: same-price quantity decrease keeps place, a price change or quantity increase loses place, and a crossing modify matches and rests a positive remainder.

### Tests
- AC5 cancels `#1`, expects `Cancelled` for `10`, expects `find_order` for `#1` to be empty, and then rests `#3`.
- One further check, on `create(1, 2)`, rests one order, modifies it in place, and finds it still resting. A later modify that fully fills it frees the resting slot, and a new id can then rest. That check is for R7. It is not a new acceptance criterion.

### Verification
- `./build/e2_st2_slots`

## R8 - Commands inside capacity keep the oracle result (Sub-Task: ST2)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st2_slots.cpp`

### Changes
- When an `add`, `cancel`, or `modify` does not need a slot the book lacks, `PooledOrderBook` returns the same events and the same sequence as `OrderBook` for that command.
- Add `find_order` and `total_resting_orders` on `PooledOrderBook`. `find_order` returns side, price, initial, remaining, and filled for a resting id, or empty when the id is not resting. `total_resting_orders` returns the number of occupied resting slots. Both reads leave the book and the sequence unchanged.
- AC3 compares the two resting adds with `OrderBook`, including events, sequences, and `find_order`.
- AC8 compares the sell rest and the `IOC` fill with `OrderBook`, then reads `total_resting_orders()` and `find_order`.
- Do not add the other `OrderBook` reads in this step. The ST2 acceptance criteria name `find_order` and `total_resting_orders`.
- Do not change `OrderBook`.

### Tests
- AC3 runs the two `GTC` buys on both books and compares events, sequences, and `find_order`.
- AC8 runs the resting sell and the `IOC` buy on both books and compares events and sequences. On the pooled book, `total_resting_orders()` is `0`, and `find_order` for `#1` and `#2` is empty.
- The R7 modify check compares the pooled modify events with `OrderBook`.

### Verification
- `./build/e2_st2_slots`
- `./build/st2_rest` stays the existing `OrderBook` rest suite and is not edited.

## R9 - Resting maximum fits a 32-bit slot index (Sub-Task: ST3)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st3_fifo.cpp`
- `CMakeLists.txt`

### Changes
- `PooledOrderBook::create` still takes the maximum resting-order count and the maximum accepted-id count. Either maximum `0` still returns an empty optional.
- Before allocating the slabs, `create` also returns an empty optional when the resting maximum is greater than `4294967295`. That value cannot be a slot index smaller than the empty link `4294967295`.
- A resting maximum of `4294967295` is inside the allowed range. This step does not require a test to allocate that many slots. AC10 checks the reject above the range and a normal `create(4, 5)`.
- This create result does not consume a command sequence number. The price window and the ladder kind stay out of `create`.

### Tests
- Add `tests/e2_st3_fifo.cpp`. AC10 calls `create(4294967296, 5)` and `create(0, 5)` and expects an empty optional. It calls `create(4, 5)`, expects a book, and uses a first command, a quantity-`0` add, to show sequence `1`.
- `CMakeLists.txt` adds executable `e2_st3_fifo` from `tests/e2_st3_fifo.cpp`, linked to `lob` and `GTest::gtest_main`, with the existing warning flags, and ctest name `e2_st3`. On the open-folder file, the new target also calls `lob_apply_sanitizers`. Existing targets stay.

### Verification
- `./build/e2_st3_fifo`
- `./build/e2_st1_create`

## R10 - Each price level keeps time order with 32-bit links (Sub-Task: ST3)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st3_fifo.cpp`

### Changes
- Each resting slot stores `prev` and `next` as 32-bit indices. The empty link is `4294967295`. A free slot is not linked into a level.
- Each price level stores a head index, a tail index, the total quantity, and the order count. The level no longer stores `std::list`.
- The bid map and the ask map stay. A newly resting order takes a free resting slot and is appended at the tail of its price level. The previous tail's `next` becomes the new slot, and the new slot's `prev` becomes the previous tail.
- Matching, cancel, and modify walk or unlink these links. They do not scan a `std::list`.
- The links stay private. The public methods stay `create`, `add`, `cancel`, `modify`, `find_order`, and `total_resting_orders`.
- Remove the `std::list` include from the pooled header once the level no longer uses it.

### Tests
- AC11 rests three buys at price `100` and then sells `10`. The sell trades with `#1`, which is the order that joined first. That trade is the observable FIFO order, because `level_at` is not on `PooledOrderBook`.
- After implementation, read `include/lob/pooled_order_book.hpp` and `src/pooled_order_book.cpp` and confirm the level FIFO is head, tail, `prev`, and `next`, and that the level does not use `std::list`.

### Verification
- `./build/e2_st3_fifo`
- Read the pooled header and source for the link fields and for the absence of `std::list` on the level.

## R11 - Matching stays price-time at the maker price (Sub-Task: ST3)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st3_fifo.cpp`

### Changes
- A crossing order still matches the best price first. At that price, matching starts at the level head and follows `next`.
- Each trade still uses the maker price. The time-in-force rules stay the same as the current pooled book and as `OrderBook`.
- A maker that is fully filled is unlinked from the level, and its resting slot is freed. A level whose head becomes empty is removed from the price map.
- A partial fill stays at the head. The next match at that price still starts with that same order.

### Tests
- AC11: on `create(4, 5)`, buys `#1`, `#2`, and `#3` at `100` for `10` rest. Sell `#4` at `100` for `10` trades with `#1` for `10` at price `100`. `find_order` for `#1` is empty. `find_order` for `#2` and `#3` still shows remaining `10`.
- AC15 then sells the next `10` and expects the trade with the order that is then at the head.

### Verification
- `./build/e2_st3_fifo`
- `./build/e2_st2_slots`


## R12 - A same-price modify that does not increase quantity keeps place (Sub-Task: ST4)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st4_modify.cpp`
- `CMakeLists.txt`

### Changes
- `modify` stays on the existing intrusive links. A rejected modify still returns before any link changes.
- If the modify is accepted, the new price equals the resting price, and the new quantity is less than or equal to the current remaining quantity, the slot stays in its FIFO place. `prev`, `next`, head, and tail stay unchanged.
- A same-price decrease updates the slot remaining quantity and the level total. The same quantity leaves the remaining quantity unchanged.
- The `Modified` event reports that priority was preserved, the same way `OrderBook` does.
- The resting slot stays occupied. This modify does not take a new accepted-id record.
- ST3 already uses this keep-place rule. ST4 keeps it and does not change the rule.

### Tests
- Add `tests/e2_st4_modify.cpp`.
- AC12: on `create(4, 5)`, rest the three AC11 buys at `100`. Modify `#1` to price `100` and quantity `4`. A later `GTC` sell `#4` at `100` for `4` trades with `#1` for `4` at price `100`. `find_order` for `#1` is then empty.
- AC18: on the same three buys, modify `#1` to price `100` and quantity `10`. A later `GTC` sell `#4` at `100` for `10` trades with `#1` for `10` at price `100`. `find_order` for `#1` is then empty.
- `CMakeLists.txt` adds executable `e2_st4_modify` from `tests/e2_st4_modify.cpp`, linked to `lob` and `GTest::gtest_main`, with the existing warning flags, and ctest name `e2_st4`. On the open-folder file, the new target also calls `lob_apply_sanitizers`. Existing targets stay. Patch each `CMakeLists.txt` in place.

### Verification
- `./build/e2_st4_modify`

## R13 - A larger quantity or a price change moves the order to the tail (Sub-Task: ST4)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st4_modify.cpp`

### Changes
- If the modify is accepted, and either the new quantity is greater than the current remaining quantity or the new price differs from the resting price, the slot leaves its old FIFO place.
- The slot is unlinked from the old level. A level that becomes empty is removed.
- If the new price does not cross, the same slot joins the tail of the destination price. A same-price quantity increase joins the tail of the current level. The other orders keep their relative order ahead of it.
- If the new price crosses, the amended order matches by R11: best price first, then the head of that level, at the maker price. A maker that is fully filled is unlinked and its slot is freed.
- A positive remainder after that match joins the tail of the new price, in the same resting slot. A zero remainder frees that slot.
- The `Modified` event reports that priority was not preserved, the same way `OrderBook` does. Any trades follow that event.
- ST3 already uses this move-to-tail rule. ST4 keeps it and does not change the rule.

### Tests
- AC13: after the three AC11 buys, modify `#1` to price `100` and quantity `12`. A later `GTC` sell `#4` at `100` for `10` trades with `#2` for `10` at price `100`. `find_order` for `#2` is empty. `find_order` for `#1` still shows remaining `12`.
- AC14: on `create(4, 5)`, `GTC` buy `#1` at `100` for `10` rests, and `GTC` buy `#2` at `99` for `10` rests. Modify `#1` to price `99` and quantity `10`. A later `GTC` sell `#3` at `99` for `10` trades with `#2` for `10` at price `99`. `find_order` for `#2` is empty. `find_order` for `#1` still shows price `99` and remaining `10`.
- AC19: on `create(4, 5)`, `GTC` buy `#1` at `100` for `10` rests, and `GTC` sell `#2` at `101` for `10` rests. Modify `#1` to price `101` and quantity `10`. That modify trades with `#2` for `10` at price `101`. `find_order` for `#1` and `#2` is empty.
- R13 also requires a positive remainder after a crossing modify to join the tail of the new price. AC19 is the full-fill case. The implementation keeps that remainder path. This plan does not add a new acceptance criterion for the remainder.

### Verification
- `./build/e2_st4_modify`
- `./build/e2_st3_fifo`

## R14 - Cancel removes one order and keeps the remaining order (Sub-Task: ST3)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st3_fifo.cpp`

### Changes
- Cancel of a resting id unlinks that slot by its `prev` and `next`. The other orders at that price keep their relative order. The level total and count are updated. An empty level is removed.
- The cancelled slot is freed. The id stays accepted.
- Cancel of an id that is not resting stays `UnknownOrderId`.

### Tests
- AC15: after the three AC11 buys, cancel `#2` returns `Cancelled` for `10`, and `find_order` for `#2` is empty. Sell `#4` at `100` for `10` trades with `#1`. Sell `#5` at `100` for `10` trades with `#3`.

### Verification
- `./build/e2_st3_fifo`

## R15 - A rejected command leaves FIFO order unchanged (Sub-Task: ST3)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st3_fifo.cpp`

### Changes
- An add, cancel, or modify that is rejected returns before any link, head, tail, or slot change. A later match still starts at the order that was already at the head.
- Existing add, cancel, and modify rejects keep their current reasons and order. A full slab still returns `CapacityExhausted` after those existing add checks, and the book stays unchanged.

### Tests
- AC16: after the three AC11 buys, an add of a new id with quantity `0` returns `InvalidQuantity`. Sell `#4` at `100` for `10` still trades with `#1`.
- The existing ST2 tests still cover `CapacityExhausted` and the other existing rejects. ST3 keeps those tests passing after the FIFO replacement.

### Verification
- `./build/e2_st3_fifo`
- `./build/e2_st2_slots`

## R16 - Commands inside capacity keep the oracle result (Sub-Task: ST3)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st3_fifo.cpp`

### Changes
- For the ST3 commands, `PooledOrderBook` returns the same events, the same sequence, the same `find_order` result, and the same `total_resting_orders()` result as `OrderBook`.
- ST3 does not add `best_bid`, `best_ask`, `spread`, `bid_level_count`, `ask_level_count`, `depth`, or `level_at`. ST5 adds those queries.
- Do not add `PriceOutsideWindow`.
- Do not change `OrderBook`.
- `modify` keeps its current place rules while it moves onto the intrusive links, so the existing ST2 modify check still matches `OrderBook`. The ST4 modify cases are not part of this step.

### Tests
- AC11, AC15, and AC16 run the same commands on `OrderBook` and compare events, sequences, and the named `find_order` results.
- AC11 also compares `total_resting_orders()` after the three buys and after the sell.
- The existing `tests/e2_st2_slots.cpp` oracle comparisons stay and are not edited except where a compile fix is required. Prefer leaving that file unchanged.

### Verification
- `./build/e2_st3_fifo`
- `./build/e2_st2_slots`
- `./build/st2_rest` stays the existing `OrderBook` rest suite and is not edited.


## R16 - Commands inside capacity keep the oracle result (Sub-Task: ST4)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st4_modify.cpp`

### Changes
- For the ST4 modify commands, `PooledOrderBook` returns the same events, the same sequence, the same `find_order` result, and the same `total_resting_orders()` result as `OrderBook`.
- ST4 does not add `best_bid`, `best_ask`, `spread`, `bid_level_count`, `ask_level_count`, `depth`, or `level_at`. ST5 adds those queries.
- Do not add `PriceOutsideWindow`.
- Do not change `OrderBook`.

### Tests
- AC12, AC13, AC14, AC18, and AC19 run the same commands on `OrderBook` and compare events and sequences. Each case also compares the named `find_order` results and `total_resting_orders()`.
- AC17 runs the AC11 commands on `OrderBook` only. The sell trades with `#1` for `10` at price `100`.
- The existing `tests/e2_st1_create.cpp`, `tests/e2_st2_slots.cpp`, and `tests/e2_st3_fifo.cpp` stay and are not edited except where a compile fix is required. Prefer leaving those files unchanged.

### Verification
- `./build/e2_st4_modify`
- `./build/e2_st3_fifo`
- `./build/st2_rest` stays the existing `OrderBook` rest suite and is not edited.


## R17 - The other OrderBook queries return the same results (Sub-Task: ST5)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st5_queries.cpp`
- `CMakeLists.txt`

### Changes
- Declare `Quote`, `OrderView`, and `LevelView` on `PooledOrderBook` with the same fields as `OrderBook`.
- Add const `best_bid`, `best_ask`, `spread`, `bid_level_count`, `ask_level_count`, `depth`, and `level_at`.
- `best_bid` and `best_ask` read the first entry of the corresponding map and return the price, the level total, and the level count, or empty when that side is empty.
- `spread` returns the ask price minus the bid price, or empty when either side is empty.
- `bid_level_count` and `ask_level_count` return the map sizes.
- `depth(side, max_levels)` returns no quotes when `max_levels` is `0`. Otherwise it walks that side from the best price and returns at most `max_levels` quotes.
- `level_at(side, price)` returns an empty view when the price is absent. Otherwise it returns the level total and count, and walks `head` and then `next` so the copied orders are in FIFO order. Each copy has id, original, remaining, filled, and cancelled.
- Do not add `check_invariants`. Do not change matching, cancel, modify, or the slabs.
- Do not change `OrderBook`.

### Tests
- Add `tests/e2_st5_queries.cpp` as ctest `e2_st5`. Patch each `CMakeLists.txt` in place. The open-folder target also calls `lob_apply_sanitizers`.
- AC20: `create(4, 5)` returns empty best prices, empty spread, zero level counts, empty depth, and an empty `level_at(Buy, 100)`. The next command is sequence `1`. Compare with `OrderBook`.
- AC21: three buys at `100` for `10`. Best bid is price `100`, total `30`, count `3`. `level_at` lists `#1`, `#2`, `#3`, each with original `10`, remaining `10`, filled `0`, and cancelled `0`. Sequences are `1`, `2`, and `3`. Queries leave the next command at sequence `4`.
- AC22: modify `#2` to quantity `4`, then modify `#1` to quantity `12`. `level_at` keeps `#1`, `#2`, `#3` after the decrease, with `#2` remaining `4` and cancelled `6`. After the increase, `level_at` lists `#2` remaining `4`, `#3` remaining `10`, and `#1` remaining `12`. Best bid totals are `24` and then `26`.
- AC23: sell `#4` at `101` for `5`. Best ask is price `101`, total `5`, count `1`. Spread is `1`. Both level counts are `1`. `depth(Buy, 0)` is empty. `depth(Buy, 5)` returns the one bid quote. `depth(Sell, 1)` returns the ask quote. `level_at(Sell, 100)` is empty. A second book checks that `depth(Buy, 2)` returns price `100` and then price `99`. The sell is sequence `6`, and queries leave the next command at sequence `7`.
- AC25: the same AC21 through AC23 commands on `OrderBook` return those query results. `OrderBook` sources stay unchanged.
- Existing `tests/e2_st1_create.cpp`, `tests/e2_st2_slots.cpp`, `tests/e2_st3_fifo.cpp`, and `tests/e2_st4_modify.cpp` stay.

### Verification
- `./build/e2_st5_queries`
- `ctest --test-dir build -R e2_st5`

## R18 - A query does not change the book or the sequence (Sub-Task: ST5)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st5_queries.cpp`

### Changes
- Each new query is const, returns a copy, does not increment `next_sequence_`, and does not emit an event.
- A query does not change slots, links, level totals, level counts, or accepted ids.
- `depth` and `level_at` may allocate for the returned copy. This step does not add an allocation harness.

### Tests
- AC20, AC21, and AC23 check that queries leave the next command sequence unchanged.
- AC24: after AC23, a quantity-`0` add returns `InvalidQuantity` at sequence `7`. The AC23 query results stay the same. A later query does not consume a sequence, and the next command is sequence `8`.
- After the AC22 queries, `find_order` and `total_resting_orders` still match `OrderBook`.

### Verification
- `./build/e2_st5_queries`

## R1 - Factory creation (Sub-Task: ST6)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st1_create.cpp`
- `tests/e2_st6_create.cpp`
- `CMakeLists.txt`

### Changes
- Replace the two-argument `PooledOrderBook::create` with `create(max_resting, max_accepted, min_price, max_price, ladder_kind)`. The two-argument create is not kept.
- Declare `LadderKind` on `PooledOrderBook` with `Direct` and `Ring`.
- The result type stays `std::optional<PooledOrderBook>`. An empty optional means no book.
- If both maxima are greater than `0`, and the window and the ladder kind are valid, `create` returns a book. If either maximum is `0`, it returns no book. The other create failures are R20.
- Creation does not consume a command sequence number. The first command on a created book returns sequence `1`.
- ST6 stores the window and the ladder kind. Add, cancel, modify, and the queries keep the current price-level maps until ST7.

### Tests
- AC35: `tests/e2_st1_create.cpp` calls the S3 create with minimum price `1`, maximum price `1000`, and `Direct`. `create(0, 3, 1, 1000, Direct)` and `create(2, 0, 1, 1000, Direct)` return no book. `create(2, 3, 1, 1000, Direct)` returns a book whose first command, a quantity-`0` add, returns sequence `1`.
- AC26 valid creates are covered under R20.
- `CMakeLists.txt` adds executable `e2_st6_create` from `tests/e2_st6_create.cpp`, linked to `lob` and `GTest::gtest_main`, with the existing warning flags, and ctest name `e2_st6`. On the open-folder file, the new target also calls `lob_apply_sanitizers`. Existing targets stay.

### Verification
- `./build/e2_st1_create`
- `./build/e2_st6_create`

## R9 - Resting maximum fits a 32-bit slot index (Sub-Task: ST6)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st3_fifo.cpp`

### Changes
- `create` uses the S3 arguments in R1. Either maximum `0` still returns no book.
- `create` also returns no book when the resting maximum is greater than `4294967295`.
- A resting maximum of `4294967295` stays inside the allowed range. This step does not require a test to allocate that many slots.
- This create result does not consume a command sequence number.

### Tests
- AC35: `tests/e2_st3_fifo.cpp` calls `create(4294967296, 5, 1, 1000, Direct)` and `create(0, 5, 1, 1000, Direct)` and expects no book. It calls `create(4, 5, 1, 1000, Direct)`, expects a book, and uses a first command, a quantity-`0` add, to show sequence `1`.
- The other AC11, AC15, and AC16 creates in that file use the same covering window and `Direct`. Their events and sequences stay the previously approved results.

### Verification
- `./build/e2_st3_fifo`

## R19 - Create takes the price window and the ladder kind (Sub-Task: ST6)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st2_slots.cpp`
- `tests/e2_st4_modify.cpp`
- `tests/e2_st5_queries.cpp`
- `tests/e2_st6_create.cpp`

### Changes
- `create` takes the maximum resting-order count, the maximum accepted-id count, the inclusive minimum price, the inclusive maximum price, and the ladder kind `Direct` or `Ring`.
- The width of the window is the maximum price minus the minimum price, plus `1`. A price equal to the minimum or the maximum is inside the window.
- A successful create stores the minimum price, the maximum price, and the ladder kind. Those values stay fixed for the life of the book.
- A successful create allocates one bid ladder and one ask ladder of that width, and one two-level occupancy bitset per side. Both ladder kinds use that same length. `Direct` storage is a flat ladder. `Ring` storage is a circular ladder of the same length. Slot index `0` is the minimum price, and the last slot is the maximum price.
- Each side's level-0 bitset has one bit per price slot, packed in 64-bit words. Level 1 has one bit per level-0 word. The ladders and bitsets are empty after create. They do not grow.
- The resting slab and the accepted-id slab stay as in S1 and S2.
- ST6 does not move price levels onto the ladder and does not read the bitset for `best_bid` or `best_ask`. Add, cancel, modify, and the queries keep the current price-level maps. ST7 makes the ladder and the bitset the live price index.
- Creation does not consume a command sequence number.

### Tests
- AC26: `create(4, 5, 90, 110, Direct)` returns a book. The window width is `21`. `create(4, 5, 100, 100, Ring)` returns a book. The window width is `1`.
- The first command on each of those books returns sequence `1`.
- AC35: every create in `tests/e2_st2_slots.cpp`, `tests/e2_st4_modify.cpp`, and `tests/e2_st5_queries.cpp` uses minimum price `1`, maximum price `1000`, and `Direct`. Those criteria keep their previously approved events, sequences, and query results. Every price named in AC1 through AC25 is inside `1` through `1000`.
- After implementation, read `include/lob/pooled_order_book.hpp` and `src/pooled_order_book.cpp` and confirm a successful create allocates both ladders and both bitsets for the window, and that the two-argument create is gone.

### Verification
- `./build/e2_st6_create`
- `./build/e2_st2_slots`
- `./build/e2_st4_modify`
- `./build/e2_st5_queries`

## R20 - An invalid window or an earlier create failure returns no book (Sub-Task: ST6)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st6_create.cpp`

### Changes
- `create` returns no book when either maximum is `0`, when the resting maximum is greater than `4294967295`, when the minimum price or the maximum price is not greater than `0`, when the minimum price is greater than the maximum price, or when the window cannot be allocated.
- A ladder kind other than `Direct` or `Ring` returns no book.
- A minimum price equal to the maximum price is valid.
- Compute the width without overflowing. If the width cannot be represented, or allocation of a ladder, a bitset, or an earlier slab fails, return no book.
- This create result does not consume a command sequence number.
- ST6 does not reject a later command price with `PriceOutsideWindow`.

### Tests
- Add `tests/e2_st6_create.cpp`.
- AC26: `create(4, 5, 0, 110, Direct)`, `create(4, 5, 110, 90, Direct)`, `create(4, 5, 90, 0, Direct)`, and `create(0, 5, 90, 110, Direct)` return no book.
- AC26: `create(4, 5, 90, 110, Direct)` and `create(4, 5, 100, 100, Ring)` return a book. The first command on each created book, a quantity-`0` add, returns sequence `1`.
- AC35 keeps the earlier zero-maximum and 32-bit create cases on the covering window.

### Verification
- `./build/e2_st6_create`
- `./build/e2_st1_create`
- `./build/e2_st3_fifo`

## R10 - Each price level keeps time order with 32-bit links (Sub-Task: ST7)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st3_fifo.cpp`
- `tests/e2_st5_queries.cpp`
- `tests/e2_st7_ladder.cpp`

### Changes
- Keep the ST3 FIFO. Each resting slot still stores `prev` and `next` as 32-bit indices. The empty link stays `4294967295`. Each occupied level still stores head, tail, total quantity, and order count. The level FIFO is not a `std::list`.
- S3 stores those price levels in the ladder in R21. A newly resting order still joins the tail of its price level. The previous tail's `next` becomes the new slot, and the new slot's `prev` becomes the previous tail.
- `link_tail` and `unlink` use the ladder level for that price. They do not insert into or erase from a price-level map.
- Matching still starts at the level head and follows `next`. Cancel still unlinks one slot and keeps the other orders in order.
- A same-price modify that does not increase quantity still keeps place. A larger quantity or a price change still leaves the old place and joins the tail of the destination price.
- The links stay private. The public methods stay `create`, `add`, `cancel`, `modify`, `find_order`, `total_resting_orders`, and the R17 queries.

### Tests
- The existing AC11, AC15, AC21, and AC22 cases stay on the covering window `1` through `1000` and `Direct`. They still show arrival order, cancel order, and `level_at` FIFO order after the levels move onto the ladder.
- AC32: `level_at(Buy, 100)` lists `#1` after the three AC32 adds.
- After implementation, read `include/lob/pooled_order_book.hpp` and `src/pooled_order_book.cpp` and confirm the level FIFO is still head, tail, `prev`, and `next`, and that the level does not use `std::list`.

### Verification
- `./build/e2_st3_fifo`
- `./build/e2_st5_queries`
- `./build/e2_st7_ladder`
- Read the pooled header and source for the link fields and for the absence of `std::list` on the level.

## R21 - Price levels live in the chosen ladder (Sub-Task: ST7)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st7_ladder.cpp`
- `CMakeLists.txt`

### Changes
- Remove `bids_` and `asks_`. The price-level map is not kept. Remove the `std::map` and `std::functional` includes from the pooled header once nothing in that header uses them.
- Each side stores its price levels in the ladder chosen at create. `bid_ladder_` and `ask_ladder_` are already allocated at create. ST7 makes those ladders the live levels.
- A price inside the inclusive window uses slot index equal to that price minus the minimum price. Slot `0` is the minimum price. The last slot is the maximum price. A price equal to either bound is inside the window.
- `Direct` stores a flat ladder. `Ring` stores a circular ladder of the same length. Both kinds use that same index. The ring does not change the index.
- Each occupied level keeps the R10 FIFO, the total quantity, and the order count. An empty ladder slot has an empty head and tail, total `0`, and count `0`.
- Resting a remainder writes that order into the ladder level for its price. Matching, cancel, and modify read and update that same level.
- A same-price modify that keeps place updates the remaining quantity and the ladder level total. It does not look the level up in a map.
- `crossing_quantity` walks the occupied opposite levels from the best price and adds each level total while that price still crosses.
- A crossing `PostOnly` and a crossing modify use the best opposite price from the occupancy bitset in R22.
- The ladder and the links stay internal. The caller still uses `create`, `add`, `cancel`, `modify`, and the queries.
- ST7 tests keep every command price inside the constructed window. A command path does not compute a ladder index for a price outside that window. ST8 adds `PriceOutsideWindow` before an out-of-window add or modify can rest or move.
- `level_at` of a price outside the window is R27. That query does not index the ladder.

### Tests
- Add `tests/e2_st7_ladder.cpp`.
- AC27: on `create(4, 5, 90, 110, Direct)`, a `GTC` buy `#1` at `90` for `10` rests, and a `GTC` sell `#2` at `110` for `5` rests. `best_bid` is price `90`, total `10`, count `1`. `best_ask` is price `110`, total `5`, count `1`. `spread` is `20`. These commands and query results are the same as `OrderBook`.
- AC33 runs those same AC27 commands on `create(4, 5, 90, 110, Ring)` and expects the same events, sequences, and query results as the `Direct` book.
- `CMakeLists.txt` adds executable `e2_st7_ladder` from `tests/e2_st7_ladder.cpp`, linked to `lob` and `GTest::gtest_main`, with the existing warning flags, and ctest name `e2_st7`. Patch each `CMakeLists.txt` in place. On the open-folder file, the new target also calls `lob_apply_sanitizers`. Existing targets stay.
- After implementation, read `include/lob/pooled_order_book.hpp` and `src/pooled_order_book.cpp` and confirm `bids_` and `asks_` are gone, and that rest, match, cancel, modify, and the queries use the ladder.

### Verification
- `./build/e2_st7_ladder`
- Read the pooled header and source and confirm the price-level maps are gone.

## R22 - The occupancy bitset finds the best prices, and an empty level is cleared (Sub-Task: ST7)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st7_ladder.cpp`

### Changes
- Each side keeps the two-level occupancy bitset allocated at create. Level 0 has one bit per price slot, in 64-bit words. Level 1 has one bit per level-0 word.
- When the first order rests at a price, set that slot's level-0 bit. If that level-0 word was zero, set the matching level-1 bit.
- When the last order leaves a price, that level is empty. Clear its level-0 bit. If that level-0 word becomes zero, clear the matching level-1 bit. Reset the empty level's head, tail, total, and count.
- A fill, a cancel, or a modify that removes the last order at a price clears that bit. A partial fill or a same-price decrease that leaves the level occupied does not clear it.
- A rejected command does not set or clear an occupancy bit.
- The best ask is the lowest occupied ask price. Find it from the low end with `std::countr_zero`, then read that ask level.
- The best bid is the highest occupied bid price. Find it from the high end with `std::countl_zero`, then read that bid level. Unused bits above the window width stay clear, so the high-end scan does not report a price outside the window.
- Include `<bit>` for `std::countr_zero` and `std::countl_zero`.
- `best_bid` and `best_ask` return the best price, that level's total quantity, and that level's order count, or empty when that side has no occupied level.
- `spread` stays the best ask price minus the best bid price, or empty when either side is empty.
- `bid_level_count` and `ask_level_count` return the number of occupied prices on that side.
- `depth(side, max_levels)` returns no levels when `max_levels` is `0`. Otherwise it walks occupied prices from the best price outward and returns up to `max_levels` quotes.
- `level_at` of an inside-window price reads the ladder level at that price's slot index. An empty level returns an empty view. An occupied level still walks head and then `next`.
- Matching finds the best opposite price from the bitset, then matches the head of that level.
- The query shapes stay the R17 shapes. A query does not change a bit, a level, or the sequence.

### Tests
- AC31: on `create(4, 5, 90, 110, Direct)`, a `GTC` buy `#1` at `100` for `10` rests, and a `GTC` buy `#2` at `99` for `10` rests. Cancel `#1`. `best_bid` becomes price `99`, total `10`, count `1`. `level_at(Buy, 100)` returns an empty view. `bid_level_count()` is `1`. These results are the same as `OrderBook`.
- AC32: on `create(4, 5, 90, 110, Direct)`, a `GTC` buy `#1` at `100` for `10` rests, a `GTC` buy `#2` at `99` for `10` rests, and a `GTC` sell `#3` at `101` for `5` rests. `best_bid` is price `100`, total `10`, count `1`. `best_ask` is price `101`, total `5`, count `1`. `spread` is `1`. `depth(Buy, 2)` returns price `100` and then price `99`. `level_at(Buy, 100)` lists `#1`.
- AC27 checks that the window bounds are occupied and become the best bid and the best ask.
- After implementation, read `src/pooled_order_book.cpp` and confirm `best_bid` and `best_ask` use `std::countl_zero` and `std::countr_zero`, and that an empty level clears its occupancy bit.

### Verification
- `./build/e2_st7_ladder`
- `./build/e2_st5_queries`
- Read the pooled source for the bitset scans and for clearing an empty level.

## R23 - Both ladder kinds use the same window, and the ladder does not move (Sub-Task: ST7)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st7_ladder.cpp`

### Changes
- `Direct` and `Ring` use the same inclusive window stored at create. A price below the minimum or above the maximum is outside the window.
- The window and the ladder kind stay fixed for the life of the book. The ladder does not recenter and does not grow. A later command still uses the constructed minimum price and maximum price.
- Both kinds use slot index equal to price minus the minimum price. On the worked window `90` through `110`, price `100` is slot `10` on both kinds.
- The prototype allows a ring best-price scan to wrap from the last slot to slot `0`. The window does not move, so every occupied price stays between slot `0` and the last slot. The best-price scan stays inside that constructed window and does not treat a wrapped slot as a new minimum.
- ST7 does not add the `PriceOutsideWindow` reject. ST7 still does not recenter or grow the ladder when a later command names a price. ST7 tests do not send an out-of-window command. ST8 adds that reject and checks that the window is unchanged after it.

### Tests
- AC27 rests the inclusive bounds `90` and `110` on the `Direct` book.
- AC33 runs the AC27, AC31, and AC32 commands on `create` with the same counts, the same window `90` through `110`, and ladder kind `Ring`. The events, sequences, and query results match the `Direct` book. After those commands, `level_at(Buy, 89)` is still an empty view, and the best prices still come from the same window. The later buy at `89` that returns `PriceOutsideWindow` stays for ST8.
- AC33 does not run the AC28 commands in ST7, because those commands require `PriceOutsideWindow`.

### Verification
- `./build/e2_st7_ladder`

## R27 - Commands inside the window keep the oracle result, and queries keep their shapes (Sub-Task: ST7)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st1_create.cpp`
- `tests/e2_st2_slots.cpp`
- `tests/e2_st3_fifo.cpp`
- `tests/e2_st4_modify.cpp`
- `tests/e2_st5_queries.cpp`
- `tests/e2_st6_create.cpp`
- `tests/e2_st7_ladder.cpp`

### Changes
- If an `add`, `cancel`, or `modify` stays inside capacity and inside the window, `PooledOrderBook` returns the same events, the same sequence, and the same query results as `OrderBook`.
- The queries in R17 keep the same shapes: `Quote`, `OrderView`, and `LevelView`, and the same `best_bid`, `best_ask`, `spread`, `bid_level_count`, `ask_level_count`, `depth`, and `level_at` results.
- `level_at` of a price outside the window returns an empty view, the same as a missing price. That query does not reject, does not consume a sequence, and does not change the book.
- A query does not reject, does not consume a sequence, and does not change the book.
- `Direct` and `Ring` return those same results for the same window and the same commands.
- `OrderBook` is not changed. Do not add `check_invariants` to `PooledOrderBook`.
- ST7 does not add `PriceOutsideWindow`. Existing add and modify reject order stays. `CapacityExhausted` stays the full-pool reason.
- AC1 through AC25 keep their previously approved events, sequences, and query results on the covering window `1` through `1000` and `Direct`.

### Tests
- AC32: the three adds return sequences `1`, `2`, and `3`. The queries leave the next command at sequence `4`. `level_at(Buy, 89)` returns an empty view. On `OrderBook`, the same commands return those same query results, and `level_at(Buy, 89)` is an empty view because that price is absent.
- AC27 and AC31 compare the named query results with `OrderBook`.
- AC33 compares the `Ring` book with the `Direct` book for the AC27, AC31, and AC32 commands.
- AC34: the same AC27 commands on `OrderBook` rest the buy at `90` and the sell at `110`.
- Re-run `tests/e2_st1_create.cpp` through `tests/e2_st6_create.cpp`. Those files stay, except where a compile fix is required after the maps are removed. Prefer leaving those files unchanged.
- `tests/e2_st7_ladder.cpp` covers AC27, AC31, AC32, the ST7 part of AC33, and AC34.

### Verification
- `./build/e2_st7_ladder`
- `./build/e2_st5_queries`
- `./build/e2_st1_create`
- `./build/st2_rest`

## R24 - An add price outside the window is PriceOutsideWindow (Sub-Task: ST8)

### Files
- `include/lob/types.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st8_window.cpp`
- `CMakeLists.txt`

### Changes
- Append `PriceOutsideWindow` to `RejectReason` after `CapacityExhausted`. The earlier reject reasons stay in their current order. `OrderBook` does not return this reason.
- On `add`, keep the current checks and their order: quantity `0` as `InvalidQuantity`, a non-positive price as `InvalidPrice`, a duplicate accepted id as `DuplicateOrderId`, an invalid time in force as `InvalidTimeInForce`, insufficient `FOK` liquidity as `FokInsufficientLiquidity`, and a crossing `PostOnly` as `PostOnlyWouldCross`.
- If one of those checks fails, return that existing reason. Do not replace it with `PriceOutsideWindow`.
- A non-positive price stays `InvalidPrice`, including price `0` and a negative price. Those prices are also outside the window, and the existing price check runs first.
- After those checks pass, if the price is below the stored minimum or above the stored maximum, return exactly one `Rejected` event with reason `PriceOutsideWindow`. A price equal to the minimum or the maximum is inside the window and does not take this reject.
- That `PriceOutsideWindow` check runs before `CapacityExhausted`. A full book still returns `PriceOutsideWindow` when the add price is outside the window.
- The reject leaves the book unchanged. No resting slot is taken. No accepted-id record is taken. The rejected id is not accepted. Occupancy bits, ladder levels, and FIFO links stay as they were.
- The reject returns before matching and before resting, so an outside price is not used as a ladder index on the add path.
- `cancel` has no price and does not return `PriceOutsideWindow`.
- `level_at` of a price outside the window stays a query. It returns an empty view and does not reject.

### Tests
- Add `tests/e2_st8_window.cpp`.
- AC28: on `create(4, 5, 90, 110, Direct)`, a `GTC` buy `#1` at `100` for `10` rests, and a `GTC` buy `#2` at `99` for `10` rests. A `GTC` buy `#3` at `89` for `10` returns exactly one `Rejected` event with reason `PriceOutsideWindow`. The sequence is `3`. `best_bid` stays price `100`, total `10`, count `1`. `bid_level_count()` stays `2`. `find_order` for `#3` is empty. A later `GTC` buy `#3` at `111` for `10` returns `PriceOutsideWindow` at sequence `4`.
- On that same book, an add of a new id at price `89` with quantity `0` returns `InvalidQuantity`, not `PriceOutsideWindow`. An add of `#1` at price `89` for `10` returns `DuplicateOrderId`, not `PriceOutsideWindow`.
- On a separate empty book from `create(4, 5, 90, 110, Direct)`, a `FOK` buy at `89` for `10` returns `FokInsufficientLiquidity`, not `PriceOutsideWindow`.
- AC29: on `create(1, 3, 90, 110, Direct)`, a `GTC` buy `#1` at `100` for `10` rests. A `GTC` buy `#2` at `89` for `10` returns `PriceOutsideWindow`, not `CapacityExhausted`. `find_order` for `#1` is unchanged. `find_order` for `#2` is empty. A later `GTC` buy `#2` at `99` for `10` returns `CapacityExhausted`.
- R24 also names an invalid time in force and a crossing `PostOnly`. On a book from `create(4, 5, 90, 110, Direct)`, an add at price `89` with time in force `4` returns `InvalidTimeInForce`, not `PriceOutsideWindow`. After a resting sell at `110`, a `PostOnly` buy at `111` returns `PostOnlyWouldCross`, not `PriceOutsideWindow`.
- An add at price `0` or at a negative price still returns `InvalidPrice`.
- `CMakeLists.txt` adds executable `e2_st8_window` from `tests/e2_st8_window.cpp`, linked to `lob` and `GTest::gtest_main`, with the existing warning flags, and ctest name `e2_st8`. Patch each `CMakeLists.txt` in place. On the open-folder file, the new target also calls `lob_apply_sanitizers`. Existing targets stay.

### Verification
- `./build/e2_st8_window`
- Read `include/lob/types.hpp` and confirm `PriceOutsideWindow` follows `CapacityExhausted`.
- Read `src/pooled_order_book.cpp` and confirm the add checks stay in the R24 order, and that `PriceOutsideWindow` runs before `CapacityExhausted`.

## R25 - A modify price outside the window is PriceOutsideWindow (Sub-Task: ST8)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st8_window.cpp`

### Changes
- On `modify`, keep the current checks and their order: new quantity `0` as `InvalidQuantity`, a non-positive new price as `InvalidPrice`, and an id that is not resting as `UnknownOrderId`.
- If one of those checks fails, return that existing reason. Do not replace it with `PriceOutsideWindow`.
- A non-positive new price stays `InvalidPrice`.
- After those checks pass, if the new price is below the stored minimum or above the stored maximum, return exactly one `Rejected` event with reason `PriceOutsideWindow`.
- The book is unchanged. The resting order stays at its old price, its old remaining quantity, and its FIFO place. The reject returns before the order is unlinked, matched, or moved.
- A same-price modify, and a modify to another price inside the window, keep the current place rules.
- `cancel` does not return `PriceOutsideWindow`. A cancel of an id that is not resting stays `UnknownOrderId`.

### Tests
- AC30: on `create(4, 5, 90, 110, Direct)`, a `GTC` buy `#1` at `100` for `10` rests. Modify `#1` to price `89` and quantity `10` returns exactly one `Rejected` event with reason `PriceOutsideWindow`. `find_order` for `#1` still shows price `100` and remaining `10`. Modify `#1` to price `89` and quantity `0` returns `InvalidQuantity`, not `PriceOutsideWindow`. Modify `#1` to price `0` and quantity `10` returns `InvalidPrice`, not `PriceOutsideWindow`. Modify `#2` to price `89` and quantity `10` returns `UnknownOrderId`, not `PriceOutsideWindow`. After those rejects, `#1` still rests at `100` for `10`.
- After the AC30 rejects, `level_at(Buy, 100)` still lists `#1`, so the FIFO place is unchanged.
- A modify of `#1` to price `111` also returns `PriceOutsideWindow`, and `#1` still rests at `100`.
- Cancel of an id that is not resting still returns `UnknownOrderId`.

### Verification
- `./build/e2_st8_window`
- Read `src/pooled_order_book.cpp` and confirm modify checks `InvalidQuantity`, `InvalidPrice`, and `UnknownOrderId` before `PriceOutsideWindow`.

## R26 - A price-window reject consumes a sequence and leaves the book unchanged (Sub-Task: ST8)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st8_window.cpp`

### Changes
- `add` and `modify` already take the next sequence before their checks. A `PriceOutsideWindow` reject uses that sequence, the same way the other command rejects do.
- The first command on a created book returns sequence `1`, including a first command that is an outside-window add.
- The reject does not set or clear an occupancy bit. It does not change a resting order, a price level, an accepted id, a resting slot, or a FIFO link.
- A later command uses the following sequence. A query after the reject returns the same result as before the reject, and the query does not consume a sequence.

### Tests
- AC28 observes sequence `3` for the buy at `89` and sequence `4` for the later buy at `111`.
- AC29 observes that `find_order` for `#1` is unchanged and `find_order` for `#2` is empty after the outside-window reject.
- AC30 observes that `#1` still rests at `100` for `10` after the modify rejects.
- On a fresh `create(4, 5, 90, 110, Direct)`, a first `GTC` buy at `89` returns `PriceOutsideWindow` at sequence `1`. The book stays empty. The next command returns sequence `2`.
- After the AC28 reject at sequence `3`, `best_bid` and `bid_level_count()` are reads. Those reads do not consume a sequence. The later buy at `111` is sequence `4`.

### Verification
- `./build/e2_st8_window`

## R27 - Commands inside the window keep the oracle result, and queries keep their shapes (Sub-Task: ST8)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st1_create.cpp`
- `tests/e2_st2_slots.cpp`
- `tests/e2_st3_fifo.cpp`
- `tests/e2_st4_modify.cpp`
- `tests/e2_st5_queries.cpp`
- `tests/e2_st6_create.cpp`
- `tests/e2_st7_ladder.cpp`
- `tests/e2_st8_window.cpp`

### Changes
- If an `add`, `cancel`, or `modify` stays inside capacity and inside the window, `PooledOrderBook` still returns the same events, the same sequence, and the same query results as `OrderBook`.
- The queries in R17 keep the same shapes. `level_at` of a price outside the window still returns an empty view. A query does not reject, does not consume a sequence, and does not change the book.
- `Direct` and `Ring` return those same results for the same window and the same commands, including the `PriceOutsideWindow` rejects.
- An outside-window add or modify is not compared with `OrderBook`. `OrderBook` has no price window and still accepts those prices. This story does not change `OrderBook`.
- AC1 through AC25 keep their previously approved events, sequences, and query results on the covering window `1` through `1000` and `Direct`. Every price named in those criteria is inside that window, so the new reject does not change them.
- Do not add `check_invariants` to `PooledOrderBook`. Do not change the ladder layout, the occupancy bitset, or `create`.

### Tests
- Re-run `tests/e2_st1_create.cpp` through `tests/e2_st7_ladder.cpp`. Those files stay, except where a compile fix is required after `PriceOutsideWindow` is appended. Prefer leaving those files unchanged.
- AC28 includes `level_at` only through the unchanged book: after the reject, `best_bid` and `bid_level_count()` stay the pre-reject results. `level_at(Buy, 89)` stays an empty view.
- AC33: run the AC27, AC28, AC31, and AC32 commands on `create` with the same counts, the same window `90` through `110`, and ladder kind `Ring`. The events, sequences, and query results match the `Direct` book. After those commands, a `GTC` buy at `89` still returns `PriceOutsideWindow`. The window is still `90` through `110`: a later buy at `89` still rejects, and the best prices still come from the constructed window.
- The existing ST7 AC33 test stays. It still runs the AC27, AC31, and AC32 commands on `Ring`. The ST8 test adds the AC28 commands and the later buy at `89`.
- `OrderBook` sources stay unchanged. AC34 stays the ST7 check that `OrderBook` still rests the AC27 bounds.

### Verification
- `./build/e2_st8_window`
- `./build/e2_st7_ladder`
- `./build/e2_st1_create`
- `./build/st2_rest`
- Confirm `include/lob/order_book.hpp` and `src/order_book.cpp` are unchanged.


## R2 - Two capacities (Sub-Task: ST9)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st9_table.cpp`

### Changes
- A created book still holds at most the requested number of resting orders and at most the requested number of accepted ids.
- The resting slab stays. The accepted-id bound is the id table from R28, not a second public capacity.
- The resting pool and the id table stay internal. The caller still uses `add`, `cancel`, and `modify`.
- `OrderBook` is not changed.

### Tests
- AC36 creates `create(4, 5, 90, 110, Direct)` and shows the first command returns sequence `1`.
- AC43 re-runs the earlier capacity cases. Those cases keep their previously approved results.

### Verification
- `./build/e2_st9_table`
- `./build/e2_st1_create`
- `./build/e2_st2_slots`

## R4 - Accepted-id slot lifetime (Sub-Task: ST9)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st9_table.cpp`

### Changes
- When an id is accepted, insert one table entry. That entry stays after the order fills or is cancelled.
- A later add of that id is `DuplicateOrderId`. The duplicate check looks up the table. It does not scan the accepted-id slab, because that slab is not kept.
- A rejected id that was never accepted is not inserted. A later valid add may use that id.
- A never-resting accept inserts the id and leaves the resting flag clear.

### Tests
- AC37 cancels `#1`, then shows `find_order` for `#1` is empty and a later add of `#1` returns `DuplicateOrderId`.
- AC38 does the same for order id `0`.

### Verification
- `./build/e2_st9_table`

## R20 - An invalid window or an earlier create failure returns no book (Sub-Task: ST9)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st9_table.cpp`
- `tests/e2_st6_create.cpp`

### Changes
- Keep every existing create failure: either maximum `0`, resting maximum greater than `4294967295`, a window bound not greater than `0`, minimum greater than maximum, an invalid ladder kind, or a window that cannot be allocated.
- Also return no book when the id table cannot be allocated. The existing `bad_alloc` and `length_error` path covers that allocation failure.
- A minimum equal to the maximum stays valid. This create result does not consume a command sequence number.

### Tests
- AC36: `create(4, 5, 0, 110, Direct)` and `create(0, 5, 90, 110, Direct)` return no book. `create(4, 5, 90, 110, Direct)` returns a book.
- The earlier AC26 create cases stay and still return no book or a book as already approved.

### Verification
- `./build/e2_st9_table`
- `./build/e2_st6_create`

## R28 - One open-addressing table replaces the accepted-id slab (Sub-Task: ST9)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st9_table.cpp`
- `CMakeLists.txt`

### Changes
- Replace `accepted_records_` with one private table keyed by `OrderId`. Do not keep the accepted-id slab.
- Each table slot stores an occupied flag, the accepted id, a resting flag, and the resting slot index when that id is resting.
- The table slot count equals `max_accepted`. The table is full when that many ids are accepted.
- Do not use `std::unordered_map` for id lookup.
- The table stays private. The public methods stay `create`, `add`, `cancel`, `modify`, `find_order`, `total_resting_orders`, and the R17 queries.
- `CMakeLists.txt` adds executable `e2_st9_table` from `tests/e2_st9_table.cpp`, linked to `lob` and `GTest::gtest_main`, with the existing warning flags, and ctest name `e2_st9`. Patch each `CMakeLists.txt` in place. The open-folder target also calls `lob_apply_sanitizers`.

### Tests
- AC36 creates a book whose accepted-id maximum is `5`.
- AC43 keeps the earlier suites passing after the slab is replaced.

### Verification
- `./build/e2_st9_table`
- `ctest --test-dir build -R e2_st9`

## R29 - The table is allocated at create and does not grow (Sub-Task: ST9)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st9_table.cpp`

### Changes
- A successful create allocates the table with one slot for each accepted id allowed by the accepted-id maximum. Every slot starts empty.
- The table does not grow. A later command still uses the slot count fixed at create.
- Creation does not consume a command sequence number.
- Lookup, insert, and the resting-flag update do not allocate.

### Tests
- AC36: the first command on the created book returns sequence `1`.
- AC37 then accepts ids on that same book. The accepted-id maximum stays `5`.

### Verification
- `./build/e2_st9_table`

## R30 - Lookup hashes the id and probes the table (Sub-Task: ST9)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st9_table.cpp`

### Changes
- Lookup starts at the id modulo the table slot count and probes linearly, wrapping from the last slot to slot `0`, until the id is found or an empty slot is reached.
- An empty slot is a slot whose occupied flag is clear. Order id `0` may be stored when that flag is set.
- Insert uses the same hash and probe, and writes the first empty slot on that probe.
- Provide backward-shift deletion as the table removal method. It leaves no tombstone. S4 commands do not call it to remove an accepted id.
- On `create(4, 5, 90, 110, Direct)`, id `1` and id `6` both hash to slot `1`. After `#1` and `#2` are accepted, id `6` probes past those occupied slots.

### Tests
- AC37 accepts `#1` and `#2`, cancels `#1`, rejects a re-add of `#1`, then rests `#6` and finds `#6`.
- AC38 accepts, finds, cancels, and rejects a re-add of order id `0`.

### Verification
- `./build/e2_st9_table`

## R31 - Cancel, modify, duplicate detection, and find_order use the table (Sub-Task: ST9)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `tests/e2_st9_table.cpp`

### Changes
- `id_accepted` looks up the table. `find_resting_slot` looks up the table and returns the stored resting slot only when the entry is resting. Neither function scans `resting_slots_`.
- `cancel`, `modify`, and `find_order` use that resting lookup.
- When an order rests, set the table entry resting and store the resting slot index.
- When a cancel, a full fill, or a modify that leaves no remainder frees the resting slot, clear the resting flag and keep the accepted entry.
- `find_order` returns empty when the id is absent or not resting.
- A query does not insert, update, or delete a table entry.
- Matching, ladders, occupancy bits, FIFO links, and `PriceOutsideWindow` stay as they are.

### Tests
- Add `tests/e2_st9_table.cpp`.
- AC36: valid create and sequence `1`, plus the two invalid creates named in that criterion.
- AC37: the colliding-id commands, `find_order` results, sequences `1` through `5`, and the same results on `OrderBook`.
- AC38: order id `0` on both books.
- AC43: re-run AC1 through AC35, and run the AC36 through AC38 commands on `Ring` and compare them with `Direct`.
- The AC39 through AC42 commands stay for ST10.

### Verification
- `./build/e2_st9_table`
- `./build/e2_st1_create`
- `./build/e2_st2_slots`
- `./build/e2_st3_fifo`
- `./build/e2_st4_modify`
- `./build/e2_st5_queries`
- `./build/e2_st6_create`
- `./build/e2_st7_ladder`
- `./build/e2_st8_window`


## R5 - Capacity reject on add (Sub-Task: ST10)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st10_capacity.cpp`
- `CMakeLists.txt`

### Changes
- Keep the current add checks and their order: quantity `0`, a non-positive price, a duplicate accepted id, an invalid time in force, insufficient `FOK` liquidity, a crossing `PostOnly`, then `PriceOutsideWindow`, then `CapacityExhausted`.
- After those earlier checks pass, reject with exactly one `Rejected` event and reason `CapacityExhausted` when the add would accept a new id and the id table is full, or when the add would rest a remainder and no resting slot is free.
- The table is full when the accepted-id count equals the table slot count. That count is the accepted-id maximum fixed at create.
- Decide whether a remainder would rest before changing the book. `GTC` and a non-crossing `PostOnly` rest a positive remainder. `IOC` and `FOK` do not rest. A complete fill does not rest.
- A `CapacityExhausted` reject leaves the book unchanged. No table entry is inserted. No resting slot is taken. The rejected id is not accepted. Resting orders and their `find_order` results stay as they were.
- A later valid add may use that rejected id.
- Do not change `OrderBook`.

### Tests
- Add `tests/e2_st10_capacity.cpp`.
- AC39: on `create(4, 5, 90, 110, Direct)`, rest `#1` at `100` for `10`, rest `#2` at `99` for `10`, cancel `#1`, rest `#6` at `100` for `10`, rest `#3` at `98` for `10`, and rest `#4` at `97` for `10`. Five ids are then accepted. Cancel `#2`. A `GTC` buy `#7` at `96` for `10` returns exactly one `Rejected` event with reason `CapacityExhausted`. The sequence is `8`. `find_order` for `#6` is unchanged. `find_order` for `#7` is empty. A later add of `#2` returns `DuplicateOrderId`.
- AC42: on `create(1, 2, 1, 1000, Direct)`, a resting `GTC` sell `#1` at `100` for `10`, then an `IOC` buy `#2` at `100` for `10`, fills `#1` and does not rest. `total_resting_orders()` is `0`. `find_order` for `#1` and `#2` is empty. A later `GTC` buy `#3` at `99` for `10` returns exactly one `Rejected` event with reason `CapacityExhausted`. The resting slot is free. The reject is because `#1` and `#2` already occupy both table entries.
- `CMakeLists.txt` adds executable `e2_st10_capacity` from `tests/e2_st10_capacity.cpp`, linked to `lob` and `GTest::gtest_main`, with the existing warning flags, and ctest name `e2_st10`. Patch each `CMakeLists.txt` in place. On the open-folder file, the new target also calls `lob_apply_sanitizers`. Existing targets stay.

### Verification
- `./build/e2_st10_capacity`
- Read `src/pooled_order_book.cpp` and confirm add still returns `CapacityExhausted` after `PriceOutsideWindow` when the table is full or a remainder would rest with no free resting slot.

## R7 - Cancel and modify do not take a new table entry (Sub-Task: ST10)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st10_capacity.cpp`

### Changes
- Keep the current cancel and modify reject order and reasons. Cancel of a non-resting id stays `UnknownOrderId`. Modify checks quantity `0`, then a non-positive price, then a non-resting id, then `PriceOutsideWindow`.
- Neither command accepts a new id, so neither inserts a table entry. A full table does not reject cancel or modify.
- A successful cancel frees that order's resting slot and keeps the accepted table entry.
- A modify that leaves a resting remainder keeps that order's resting slot. A modify that removes the order from the book frees its resting slot and keeps the accepted entry.
- Modify results otherwise stay the current place rules: a same-price quantity that does not increase keeps place, a larger quantity or a price change loses place, and a crossing modify matches and rests a positive remainder.

### Tests
- AC39 cancels `#2` after five ids are accepted. That cancel succeeds while the table is full, frees a resting slot, and leaves `#2` accepted.
- AC41: after the AC37 commands, modify `#6` to price `100` and quantity `4`. `find_order` for `#6` shows remaining `4`. Cancel `#6` returns `Cancelled` for `4`. `find_order` for `#6` is then empty. Modify `#1` to price `100` and quantity `10` returns `UnknownOrderId`. These commands return the same events and the same sequence as `OrderBook`.
- One further check, on the AC39 book after the cancel of `#2` and before the `#7` add, modifies `#6` to price `100` and quantity `4`. That modify succeeds while the table is full, and `#6` stays resting. This check is for R7 and R32. It is not a new acceptance criterion.

### Verification
- `./build/e2_st10_capacity`
- Read `src/pooled_order_book.cpp` and confirm cancel and modify do not insert a table entry and do not return `CapacityExhausted`.

## R32 - A full table is CapacityExhausted after the existing add checks and PriceOutsideWindow (Sub-Task: ST10)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st10_capacity.cpp`

### Changes
- On `add`, keep the existing checks first. If one of those checks fails, keep that existing reject reason.
- If those checks pass and the price is outside the window, return `PriceOutsideWindow`.
- If those checks pass, the price is inside the window, and the table is full, return exactly one `Rejected` event with reason `CapacityExhausted`.
- The book is unchanged. The rejected id is not inserted. The reject consumes a sequence number. The first command on a created book returns sequence `1`.
- A duplicate accepted id stays `DuplicateOrderId`, including when the table is full.
- Cancel and modify do not accept a new id, so a full table does not reject them.
- Follow AC39 sequence `8` for the full-table reject on that book. Do not use the prototype v5 sequence `9`.

### Tests
- AC39 asserts the `#7` reject is sequence `8`, and the later add of `#2` returns `DuplicateOrderId`.
- AC40: on a book prepared as AC39 through the cancel of `#2`, and before a new id is added, an add of `#6` as a `GTC` buy at `100` for `10` returns `DuplicateOrderId`, not `CapacityExhausted`. An add of new id `#7` as a `GTC` buy at `96` with quantity `0` returns `InvalidQuantity`, not `CapacityExhausted`. A `GTC` buy `#7` at `89` for `10` returns `PriceOutsideWindow`, not `CapacityExhausted`. `find_order` for `#7` is empty. Run those three checks on separate books prepared the same way, so each check starts from the AC39 book through the cancel of `#2`.
- AC42 asserts the later `#3` add returns `CapacityExhausted` after the never-resting `IOC` accept filled both table entries.
- The first command on a created AC39 book stays sequence `1`.

### Verification
- `./build/e2_st10_capacity`
- Read `src/pooled_order_book.cpp` and confirm the add order is the existing checks, then `PriceOutsideWindow`, then `CapacityExhausted`.

## R33 - Commands inside capacity and the window keep the oracle result (Sub-Task: ST10)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st10_capacity.cpp`
- `tests/e2_st9_table.cpp`

### Changes
- If an `add`, `cancel`, or `modify` stays inside capacity and inside the window, `PooledOrderBook` returns the same events, the same sequence, and the same query results as `OrderBook`.
- The queries keep the same shapes. A query does not reject, does not consume a sequence, and does not change the book.
- `Direct` and `Ring` return those same results for the same window and the same commands.
- Lookup on the command path does not allocate. This story does not add the S5 allocation harness.
- `check_invariants` stays off `PooledOrderBook`.
- Do not change `OrderBook`.

### Tests
- AC41 compares the modify and cancel commands with `OrderBook`, including events and sequences.
- AC44: the same AC37 commands on `OrderBook` rest `#2` and `#6`, and `find_order` for `#1` is empty.
- AC43: re-run AC1 through AC35 by keeping the earlier suites, keep the ST9 Ring comparison for AC36 through AC38, and run the AC39 through AC42 commands on `Ring` and compare them with `Direct`, including events, sequences, and query results.
- One further check runs `find_order` and `best_bid` on the AC41 book after the AC37 commands. Those queries leave the next command sequence unchanged. This check is for R33. It is not a new acceptance criterion.
- `OrderBook` sources stay unchanged.

### Verification
- `./build/e2_st10_capacity`
- `./build/e2_st9_table`
- `./build/e2_st1_create`
- `./build/st2_rest`
- Confirm `include/lob/order_book.hpp` and `src/order_book.cpp` are unchanged.

## R34 - The public methods and CommandResult stay the same (Sub-Task: ST11)

### Files
- `include/lob/pooled_order_book.hpp`
- `include/lob/event.hpp`
- `tests/e2_st11_alloc.cpp`
- `CMakeLists.txt`

### Changes
- Keep `PooledOrderBook::create`, `add`, `cancel`, `modify`, `find_order`, `total_resting_orders`, and the R17 queries unchanged.
- Keep `CommandResult` as a sequence and a `std::vector` of events.
- Do not add a custom allocator parameter to `create`.
- Do not add `check_invariants` to `PooledOrderBook`.
- Do not change `OrderBook`.

### Tests
- AC45 confirms `create(4, 5, 90, 110, Direct)` returns a book, `create` takes no allocator, and `check_invariants` is not a method on that book.
- The first command on that book returns sequence `1`.

### Verification
- Read `include/lob/pooled_order_book.hpp` and confirm the public methods and the five-argument `create` are unchanged, and `check_invariants` is absent.
- Read `include/lob/event.hpp` and confirm `CommandResult` still holds a sequence and a vector of events.
- `./build/e2_st11_alloc`

## R35 - Create may allocate, and the allocation count starts after create (Sub-Task: ST11)

### Files
- `tests/e2_st11_alloc.cpp`
- `src/pooled_order_book.cpp`

### Changes
- Keep `create` able to allocate the resting slab, the id table, both ladders, and both occupancy bitsets.
- Start the ST11 allocation count only after `create` returns. Do not require the create allocation count to be `0`.
- `create` still does not consume a command sequence number.

### Tests
- AC45: `create(4, 5, 90, 110, Direct)` returns a book. The count starts after that return. The first command returns sequence `1`.

### Verification
- `./build/e2_st11_alloc`
- Confirm the test does not start the allocation count before `create` returns.

## R36 - After create, add, cancel, and modify do not allocate the book's own storage (Sub-Task: ST11)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st11_alloc.cpp`

### Changes
- Keep the command path on the storage allocated at create. Do not grow the resting slab, the id table, the ladders, or the occupancy bitsets during `add`, `cancel`, or `modify`.
- Leave the engine unchanged if the measured commands allocate no book storage. If a measured command does allocate book storage, remove that allocation without changing the public methods and without growing storage after create.
- Apply the same no-book-storage rule to a successful command and to a rejected command, on both `Direct` and `Ring`.
- Exclude the returned `CommandResult` event list from the book-storage count. That list may allocate.
- Fail the test when a book-storage allocation occurs, even if the events match `OrderBook`.

### Tests
- AC46: on the AC45 book, buy `#1` at `100` for `10` rests at sequence `1`. Buy `#2` at `99` for `10` rests at sequence `2`. Sell `#3` at `100` for `4` returns sequence `3`, `Accepted`, and one `Trade` of `4` at `100` against `#1`. `find_order` for `#1` then shows remaining `6`. Modify `#2` to price `99` and quantity `6` returns sequence `4` and keeps place. Cancel `#1` returns sequence `5` and `Cancelled` for `6`. After the cancel, `find_order` for `#1` is empty, and `best_bid` is price `99`, total `6`, count `1`. Each of those commands has a book-storage allocation count of `0`. The returned event list may allocate and is not counted. Each command returns the same events, the same sequence, and the same query results as `OrderBook`.
- AC48: after AC47, a `GTC` buy `#4` with quantity `0` returns `InvalidQuantity` at sequence `6`. The book is unchanged. `find_order` for `#2` still shows remaining `6`. The book-storage allocation count is `0`. The reject matches `OrderBook`.
- AC49: buy `#4` at `89` for `10` returns `PriceOutsideWindow` at sequence `7`. `find_order` for `#4` is empty. `best_bid` stays price `99`, total `6`, count `1`. The book-storage allocation count is `0`. This reject is not compared with `OrderBook`. Modify `#2` to price `89` and quantity `6` returns `PriceOutsideWindow` at sequence `8`. `find_order` for `#2` still shows price `99` and remaining `6`. That modify also has a book-storage allocation count of `0`, and it is not compared with `OrderBook`.
- AC50: on `create(1, 2, 90, 110, Direct)`, buy `#1` at `100` for `10` rests at sequence `1`. Buy `#2` at `99` for `10` returns `CapacityExhausted` at sequence `2`. `find_order` for `#1` still shows remaining `10`. `find_order` for `#2` is empty. The book-storage allocation count is `0`. This reject is not compared with `OrderBook`.
- AC51: the AC45 through AC50 commands on `Ring` return the same events, sequences, query results, and book-storage allocation counts as `Direct`.

### Verification
- `./build/e2_st11_alloc`
- Read `src/pooled_order_book.cpp` and confirm command-path `push_back` is only for the returned event list, and `depth` and `level_at` allocate only for their returned copies.

## R37 - The test observes allocation after create (Sub-Task: ST11)

### Files
- `tests/e2_st11_alloc.cpp`
- `CMakeLists.txt`

### Changes
- Add `tests/e2_st11_alloc.cpp`. That test binary replaces global `operator new` and `operator delete`, including the array and sized deallocation forms the binary uses, and counts allocations while one `PooledOrderBook` command runs.
- Start the count after `create` returns. Leave the count off during `create`, during the matching `OrderBook` command, and during assertions.
- Do not add the counter as a method on the book.
- Record allocations made while the count is on. After the command returns, exclude the returned event-list buffer, and exclude an earlier buffer of that same event list that was allocated and freed while the list grew. Any other allocation during that command fails the book-storage check, including an allocation that was later freed.
- An allocation made by `OrderBook` is not a `PooledOrderBook` book-storage allocation. Measure one `PooledOrderBook` command at a time.
- `CMakeLists.txt` adds executable `e2_st11_alloc` from `tests/e2_st11_alloc.cpp`, linked to `lob` and `GTest::gtest_main`, with the existing warning flags, and ctest name `e2_st11`. Patch each `CMakeLists.txt` in place. On the open-folder file, the new target also calls `lob_apply_sanitizers`. Existing targets stay. Do not copy the session `CMakeLists.txt` over the open-folder file.

### Tests
- AC46 measures each named command on its own and requires a book-storage allocation count of `0`.
- The same measurement covers the AC48, AC49, and AC50 rejects, and the AC51 `Ring` commands.

### Verification
- `./build/e2_st11_alloc`
- `ctest --test-dir build -R e2_st11`
- Confirm the counter is not declared on `PooledOrderBook`.

## R38 - A query keeps its allocation rule and does not change the book (Sub-Task: ST11)

### Files
- `src/pooled_order_book.cpp`
- `tests/e2_st11_alloc.cpp`

### Changes
- Keep each query a read. A query does not change the book and does not consume a sequence number.
- `depth` and `level_at` may allocate for the returned copy. Those copies are not book storage.
- `best_bid`, `best_ask`, `spread`, `bid_level_count`, `ask_level_count`, `find_order`, and `total_resting_orders` stay value results.
- Do not fail AC47 because `depth` or `level_at` allocated for the returned copy.

### Tests
- AC47: after AC46, `depth(Buy, 2)` and `level_at(Buy, 99)` may allocate for the returned copy. Those copies are not book storage. The sequence stays `5`. The book is unchanged. `level_at(Buy, 99)` lists `#2` with remaining `6`. The next command returns sequence `6`. These query results are the same as `OrderBook`.

### Verification
- `./build/e2_st11_alloc`
- Confirm the AC47 queries leave the next command at sequence `6`.

## R39 - A command inside capacity and the window matches OrderBook (Sub-Task: ST12)

### Files
- `tests/e2_st12_oracle.cpp`
- `CMakeLists.txt`
- `src/pooled_order_book.cpp`

### Changes
- Keep `OrderBook` unchanged. It stays the oracle.
- Keep `PooledOrderBook` public methods, `CommandResult`, and the R17 query shapes unchanged.
- Leave the engine unchanged if the re-run commands already match `OrderBook`. If a measured in-window command does not match, correct that command path without changing the public methods.
- Add the S5 re-run. After each `add`, `cancel`, or `modify` that stays inside capacity and inside the price window, compare events, sequence, and the R17 query results with `OrderBook`.
- Compare a shared reject the same way. Shared rejects are `InvalidQuantity`, `InvalidPrice`, `DuplicateOrderId`, `InvalidTimeInForce`, `FokInsufficientLiquidity`, `PostOnlyWouldCross`, and `UnknownOrderId`.
- Execute AC1 through AC25 with the covering window in AC35: minimum price `1`, maximum price `1000`, and `Direct`. Those criteria keep their previously approved events, sequences, and query results.
- Execute AC26 through AC44 on the book, window, and ladder kind that criterion already names.
- Do not compare a `CapacityExhausted` reject or a `PriceOutsideWindow` reject with `OrderBook`.
- Do not use Epic 1 story cases as the S5 oracle set.

### Tests
- AC52 re-runs AC1 through AC44 against `PooledOrderBook` and `OrderBook`. Each re-run keeps that criterion's approved events, sequences, and query results on `PooledOrderBook`.
- A command that stays inside capacity and the price window returns the same events, the same sequence, and the same query results as `OrderBook`.
- AC54 runs the same AC46 commands on `OrderBook`. `#2` remains with remaining `6`, and `find_order` for `#1` is empty after the cancel.
- AC9, AC17, AC25, AC34, and AC44 stay `OrderBook` observations. This story does not change `OrderBook` results.
- The existing `e2_st1` through `e2_st11` tests stay.

### Verification
- `./build/e2_st12_oracle`
- Confirm `include/lob/order_book.hpp` and `src/order_book.cpp` are unchanged.
- Confirm an in-window in-capacity command in the re-run is compared with `OrderBook`.

## R40 - A capacity or price-window reject is checked on PooledOrderBook only (Sub-Task: ST12)

### Files
- `tests/e2_st12_oracle.cpp`
- `src/pooled_order_book.cpp`

### Changes
- Keep the current `CapacityExhausted` and `PriceOutsideWindow` reject order.
- On each re-run of a `CapacityExhausted` or `PriceOutsideWindow` reject, check `PooledOrderBook` only.
- The rejected id is not accepted. The reject consumes a sequence number. The book is unchanged. The book-storage allocation count for that reject is `0`.
- Do not send that reject to `OrderBook` for comparison. `OrderBook` does not have those rejects.
- A shared reject that wins over `CapacityExhausted` or `PriceOutsideWindow` stays compared with `OrderBook`.
- The approved AC39 full-table reject stays sequence `8`.

### Tests
- AC52 covers the `CapacityExhausted` and `PriceOutsideWindow` rejects already named in AC4, AC6, AC8, AC28, AC29, AC30, AC33, AC39, AC40, AC42, and AC43.
- Each of those rejects leaves `PooledOrderBook` unchanged and is not compared with `OrderBook`.
- AC49 and AC50 stay the ST11 cases. ST12 does not weaken them. AC53 re-runs those checks on the sanitizer build.

### Verification
- `./build/e2_st12_oracle`
- Confirm the re-run does not compare `CapacityExhausted` or `PriceOutsideWindow` with `OrderBook`.
- Confirm each such reject has a book-storage allocation count of `0` and leaves the rejected id unaccepted.

## R41 - The suite re-runs the Epic 2 cases, and both builds run the tests (Sub-Task: ST12)

### Files
- `tests/e2_st12_oracle.cpp`
- `tests/e2_st11_alloc.cpp`
- `CMakeLists.txt`

### Changes
- Add `tests/e2_st12_oracle.cpp`. That test binary replaces global `operator new` and `operator delete`, including the array, sized, and nothrow forms, and uses the same book-storage rule as ST11.
- Start the allocation count after `create` returns. Measure one `PooledOrderBook` command at a time. Leave the count off during `create`, during the matching `OrderBook` command, and during assertions.
- Exclude the returned event-list buffer, and exclude an earlier buffer of that same event list that was allocated and freed while the list grew. Any other allocation during that command fails the book-storage check, including an allocation that was later freed.
- Do not count an `OrderBook` allocation as a `PooledOrderBook` book-storage allocation. Do not count a `depth` or `level_at` copy as book storage.
- Each measured `add`, `cancel`, and `modify` in the AC1 through AC44 re-run has a book-storage allocation count of `0`.
- Re-run AC33 on `Ring` for the AC27, AC28, AC31, and AC32 commands, and the later buy at `89`. Re-run AC43 on `Ring` for the AC36 through AC42 commands. `Ring` returns the same events, sequences, query results, and book-storage allocation counts as `Direct`.
- Keep the ST11 tests for AC45 through AC51. Do not weaken those checks.
- `CMakeLists.txt` adds executable `e2_st12_oracle` from `tests/e2_st12_oracle.cpp`, linked to `lob` and `GTest::gtest_main`, with the existing warning flags, and ctest name `e2_st12`. Patch each `CMakeLists.txt` in place. On the open-folder file, the new target also calls `lob_apply_sanitizers`. Existing targets stay. Do not copy the session `CMakeLists.txt` over the open-folder file.
- Run the AC45 through AC52 checks on the existing Debug build in `build/` and on the existing sanitizer build in `build-san/`. Configure `build-san/` with `LOB_SANITIZE=ON`. A sanitizer report fails the sanitizer run.
- Do not add a benchmark.
- Do not weaken a check to obtain a pass.
- Do not add `check_invariants` to `PooledOrderBook`.
- Leave `include/lob/pooled_order_book.hpp` and `src/pooled_order_book.cpp` unchanged unless a measured command allocates book storage or an in-window command does not match `OrderBook`.

### Tests
- AC52: the S5 suite re-runs AC1 through AC44. AC1 through AC25 use the covering window in AC35. Each measured `add`, `cancel`, and `modify` has a book-storage allocation count of `0`.
- AC53: the AC45 through AC52 checks run on the Debug build and on the sanitizer build in `build-san/`. A sanitizer report fails the sanitizer run. No benchmark is added.
- AC54: the same AC46 commands on `OrderBook` rest `#2` with remaining `6`, and `find_order` for `#1` is empty after the cancel.
- AC51 stays the ST11 Ring comparison for the S5 trace. AC33 and AC43 are the Ring comparisons inside the AC1 through AC44 re-run.

### Verification
- `./build/e2_st12_oracle`
- `./build/e2_st11_alloc`
- `ctest --test-dir build -R e2_st12`
- `./build-san/e2_st11_alloc`
- `./build-san/e2_st12_oracle`
- Confirm the ST12 binary replaces global `operator new` and `operator delete`, and starts the count after `create` returns.
- Confirm no benchmark target is added.

## Final Verification
- Configure and build in the open project folder `build/` with `LOB_SANITIZE=OFF`. Do not create a `build/` directory in the session worktree.
- `./build/e2_st1_create`
- `./build/e2_st2_slots`
- `./build/e2_st3_fifo`
- `./build/e2_st4_modify`
- `./build/e2_st5_queries`
- `./build/e2_st6_create`
- `./build/e2_st7_ladder`
- `./build/e2_st8_window`
- `./build/e2_st9_table`
- `./build/e2_st10_capacity`
- `./build/e2_st11_alloc`
- `./build/e2_st12_oracle`
- `ctest --test-dir build -R 'e2_st1|e2_st2|e2_st3|e2_st4|e2_st5|e2_st6|e2_st7|e2_st8|e2_st9|e2_st10|e2_st11|e2_st12'`
- `./build/st2_rest`
- Configure and build in the open project folder `build-san/` with `LOB_SANITIZE=ON`. Do not create `build-san/` in the session worktree.
- `./build-san/e2_st11_alloc`
- `./build-san/e2_st12_oracle`
- `ctest --test-dir build-san -R 'e2_st11|e2_st12'`
- A sanitizer report fails the sanitizer run.
- Confirm `include/lob/order_book.hpp` and `src/order_book.cpp` are unchanged.
- Confirm `include/lob/pooled_order_book.hpp` and `src/pooled_order_book.cpp` are unchanged unless a measured command allocated book storage or an in-window command did not match `OrderBook`.
- Confirm `RejectReason` ends with `PriceOutsideWindow` after `CapacityExhausted`.
- Confirm `create` still takes the two maxima, the window, and the ladder kind, and takes no allocator.
- Confirm `check_invariants` is not declared on `PooledOrderBook`.
- Confirm the ST12 test replaces global `operator new` and `operator delete`, and starts the count after `create` returns.
- Confirm a measured `add`, `cancel`, or `modify` fails when a book-storage allocation occurs, and does not fail only because the returned event list allocated.
- Confirm a `CapacityExhausted` or `PriceOutsideWindow` reject is not compared with `OrderBook`.
- Confirm AC1 through AC25 are re-run with window `1` through `1000` and `Direct`.
- Confirm AC33 and AC43 are re-run on `Ring`, and the Ring allocation counts match `Direct`.
- Confirm no benchmark is added.
- Do not run this step as a `/verify` record. `/verify` comes after `/implement`.

