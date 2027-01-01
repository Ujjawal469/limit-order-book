# Verification: E2-S1, E2-S2, E2-S3, E2-S4, and E2-S5 pools, intrusive FIFO, queries, ladder, id table, and oracle checks, ST12

This run is `/verify` ST12 on 26 Dec 2026. ST1 through ST12 are implemented. The commands below ran in the open project folder after the ST12 sources there matched the session sources. The specification stayed `APPROVED` and was not edited.

Commands on 26 Dec 2026, in the open project folder:

- `cmake -S` the open folder `-B` its `build` with `LOB_SANITIZE=OFF`, then a clean `cmake --build` of `e2_st1_create`, `e2_st2_slots`, `e2_st3_fifo`, `e2_st4_modify`, `e2_st5_queries`, `e2_st6_create`, `e2_st7_ladder`, `e2_st8_window`, `e2_st9_table`, `e2_st10_capacity`, `e2_st11_alloc`, `e2_st12_oracle`, `st2_rest`, and `lob`. `lob` and `e2_st12_oracle` compiled with `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror` and no `-fsanitize`.
- `./build/e2_st1_create` passed 3 tests: `Ac1ZeroMaximumReturnsNoBook`, `Ac2PositiveMaximaReturnABookAndSequenceStartsAtOne`, and `Ac9OrderBookStillRestsTheTwoBuys`.
- `./build/e2_st2_slots` passed 7 tests: `Ac3TwoRestingOrdersFillTheRestingCapacity`, `Ac4ThirdRestingAddIsCapacityExhausted`, `Ac5CancelFreesARestingSlotAndKeepsTheIdAccepted`, `Ac6FullAcceptedIdCapacityRejectsANewId`, `Ac7ExistingRejectWinsOverCapacityExhausted`, `Ac8NeverRestingAcceptUsesOnlyAnAcceptedIdRecord`, and `ModifyKeepsThenFreesTheRestingSlot`.
- `./build/e2_st3_fifo` passed 4 tests: `Ac10RestingMaximumAboveSlotRangeReturnsNoBook`, `Ac11ThreeOrdersAtOnePriceMatchInArrivalOrder`, `Ac15CancelRemovesOneOrderAndKeepsTheOthersInOrder`, and `Ac16RejectedAddLeavesTheHeadInPlace`.
- `./build/e2_st4_modify` passed 6 tests: `Ac12SamePriceDecreaseKeepsTheOrderInPlace`, `Ac13QuantityIncreaseMovesTheOrderToTheTail`, `Ac14PriceChangeMovesTheOrderToTheTailOfTheNewPrice`, `Ac17OrderBookStillMatchesTheEarliestOrderFirst`, `Ac18SamePriceSameQuantityKeepsPlace`, and `Ac19CrossingPriceChangeMatchesAtTheMakerPrice`.
- `./build/e2_st5_queries` passed 6 tests: `Ac20EmptyBookReturnsEmptyQueryResults`, `Ac21BestBidAndLevelAtFollowArrivalOrder`, `Ac22LevelAtFollowsAKeptPlaceAndALostPlace`, `Ac23BestAskSpreadDepthAndAMissingPrice`, `Ac24RejectedCommandLeavesTheQueryResultsUnchanged`, and `Ac25OrderBookQueryResultsAreUnchanged`.
- `./build/e2_st6_create` passed 2 tests: `Ac26InvalidWindowOrZeroMaximumReturnsNoBook` and `Ac26ValidDirectAndEqualBoundRingReturnABook`.
- `./build/e2_st7_ladder` passed 5 tests: `Ac27InclusiveWindowBoundsCanRest`, `Ac31ClearingTheBestLevelMovesTheBestPrice`, `Ac32QueriesInsideTheWindowMatchOrderBook`, `Ac33RingMatchesDirectForAc27Ac31AndAc32`, and `Ac34OrderBookStillRestsTheWindowBounds`.
- `./build/e2_st8_window` passed 5 tests: `Ac28OutsideWindowAddIsPriceOutsideWindowAndExistingRejectWins`, `Ac29OutsideWindowPriceWinsOverCapacityExhausted`, `Ac30OutsideWindowModifyIsPriceOutsideWindowAndExistingModifyRejectWins`, `ExistingAddRejectsWinAndFirstOutsideCommandUsesSequenceOne`, and `Ac33RingMatchesDirectIncludingPriceOutsideWindow`.
- `./build/e2_st9_table` passed 4 tests: `Ac36ValidCreateReturnsABookAndSequenceStartsAtOne`, `Ac37CollidingIdIsFoundAndCancelledIdStaysAccepted`, `Ac38OrderIdZeroCanBeAcceptedFoundAndCancelled`, and `Ac43RingMatchesDirectForAc36Ac37AndAc38`.
- `./build/e2_st10_capacity` passed 8 tests: `Ac39FullTableRejectsANewIdWithCapacityExhausted`, `Ac40ExistingRejectAndPriceOutsideWindowWinOverAFullTable`, `Ac41CancelAndModifyOfACollidingIdKeepTheOracleResult`, `Ac42NeverRestingAcceptOccupiesATableEntry`, `Ac44OrderBookIsUnchangedByTheIdTableStory`, `Ac43RingMatchesDirectForAc39ThroughAc42`, `ModifySucceedsWhileTheTableIsFull`, and `QueriesLeaveTheNextCommandSequenceUnchanged`.
- `./build/e2_st11_alloc` passed 7 tests: `Ac45CreateMayAllocateAndFirstCommandIsSequenceOne`, `Ac46RestMatchModifyAndCancelAllocateNoBookStorage`, `Ac47QueriesMayAllocateAndLeaveTheSequence`, `Ac48SharedRejectMatchesOrderBook`, `Ac49PriceOutsideWindowIsNotCompared`, `Ac50CapacityExhaustedIsNotCompared`, and `Ac51RingMatchesDirect`.
- `./build/e2_st12_oracle` passed 45 tests: `Ac1` through `Ac44`, `Ac33RingMatchesDirectIncludingPriceOutsideWindow`, `Ac43RingMatchesDirectForAc36ThroughAc42`, and `Ac54OrderBookIsUnchangedByTheOracleStory`.
- `ctest --test-dir build -R 'e2_st1|e2_st2|e2_st3|e2_st4|e2_st5|e2_st6|e2_st7|e2_st8|e2_st9|e2_st10|e2_st11|e2_st12' --output-on-failure` passed 12 of 12.
- `./build/st2_rest` passed 5 tests.
- `cmake -S` the open folder `-B` its `build-san` with `LOB_SANITIZE=ON`, then a clean `cmake --build` of `lob`, `e2_st11_alloc`, and `e2_st12_oracle`. Those targets compiled with `-fsanitize=address,undefined -fno-sanitize-recover=undefined`.
- `./build-san/e2_st11_alloc` passed 7 tests. `./build-san/e2_st12_oracle` passed 45 tests. `ctest --test-dir build-san -R 'e2_st11|e2_st12' --output-on-failure` passed 2 of 2. No sanitizer report was printed.
- An independent probe compiled against `build/liblob.a` with `-std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror` printed `CREATE_ALLOCS 8`, `HARNESS_EXTRA 1`, and `PROBE_OK seq8 cap2 create 8 buy1_raw 1 ac39 8 ac28 3`.
- `gdb` inspected a storage probe after `create(4, 5, 90, 110, Direct)`, after the AC46 commands, after the covering-window AC4 reject, and after the AC39 reject.
- `nm -C build/e2_st12_oracle` and `nm -C build/e2_st11_alloc` showed `operator new`, `operator new[]`, `operator delete`, and `operator delete[]`, including the sized and nothrow forms.
- `include/lob/order_book.hpp` and `src/order_book.cpp` match between the session worktree and the open folder. `git diff` showed no change to those files. The open-folder `OrderBook` still has `check_invariants()`.
- The session worktree has no `build/` or `build-san/` directory.
- `include/lob/pooled_order_book.hpp` does not declare `bids_`, `asks_`, `std::map`, `std::list`, `accepted_records_`, `std::unordered_map`, or `check_invariants`. The only `create` declaration takes five arguments and takes no allocator.
- `include/lob/event.hpp` keeps `CommandResult` as a sequence and a `std::vector` of events.
- `include/lob/types.hpp` appends `PriceOutsideWindow` after `CapacityExhausted`.
- On `add`, the checks run as quantity `0`, a non-positive price, a duplicate id, an invalid time in force, insufficient `FOK` liquidity, a crossing `PostOnly`, then `PriceOutsideWindow`, then `CapacityExhausted`.
- Command-path `push_back` is only for the returned event list. `depth` and `level_at` `push_back` only into their returned copies.
- `CMakeLists.txt` has no benchmark target. The ST11 test still has 7 tests. The ST12 test has 45 tests.
- `tests/e2_st12_oracle.cpp` starts the allocation count after `create` returns, measures one `PooledOrderBook` command at a time, compares an in-window in-capacity command with `OrderBook`, and does not compare a `CapacityExhausted` or `PriceOutsideWindow` reject with `OrderBook`. AC1 through AC25 use `MakeCovering`, window `1` through `1000` and `Direct`.

## R1 - Factory creation (Sub-Task: ST6)
Status: PASS

### Implementation
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `PooledOrderBook::create` takes `max_resting`, `max_accepted`, `min_price`, `max_price`, and `LadderKind`.

### Evidence
- `./build/e2_st1_create` passed `Ac1ZeroMaximumReturnsNoBook` and `Ac2PositiveMaximaReturnABookAndSequenceStartsAtOne`.
- `./build/e2_st6_create` passed both AC26 tests.
- `./build/e2_st9_table` passed AC36.
- `./build/e2_st12_oracle` passed `Ac1ZeroMaximumReturnsNoBook`, `Ac2PositiveMaximaReturnABook`, `Ac26InvalidAndValidS3Create`, and `Ac36ValidS4CreateReturnsABook`.
- The probe observed `create(0, 3, 1, 1000, Direct)` and `create(2, 0, 1, 1000, Direct)` return no book.

### Acceptance Criteria
- AC1: PASS
- AC2: PASS
- AC26: PASS
- AC35: PASS
- AC36: PASS

## R2 - Two capacities (Sub-Task: ST9)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- A created book stores both maxima. The resting slab stays. The accepted-id bound is the id table.

### Evidence
- `./build/e2_st2_slots` passed AC3, AC4, AC5, AC6, and AC8.
- `./build/e2_st1_create` passed `Ac9OrderBookStillRestsTheTwoBuys`.
- `gdb` on `create(4, 5, 90, 110, Direct)` observed resting-slot count `4` and table size `5`.
- `./build/e2_st10_capacity` passed AC39 and AC42.
- `./build/e2_st12_oracle` passed the same AC3, AC4, AC5, AC6, AC8, AC9, AC39, and AC42 cases.

### Acceptance Criteria
- AC2: PASS
- AC3: PASS
- AC9: PASS
- AC36: PASS
- AC39: PASS
- AC42: PASS

## R3 - Resting slot lifetime (Sub-Task: ST2)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- A resting order takes one resting slot. Cancel, fill, and a modify that leaves no remainder free that slot.

### Evidence
- `./build/e2_st2_slots` passed AC3, AC4, AC5, and AC8.
- `./build/e2_st12_oracle` passed the same AC3, AC4, AC5, and AC8 cases.
- `gdb` after the covering-window AC4 reject observed resting-slot count `2` and `total_resting_orders()` `2`.

### Acceptance Criteria
- AC3: PASS
- AC4: PASS
- AC5: PASS
- AC8: PASS

## R4 - Accepted-id slot lifetime (Sub-Task: ST9)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- An accepted id occupies one table entry and stays after fill or cancel.

### Evidence
- `./build/e2_st2_slots` passed AC5, AC6, and AC8.
- `./build/e2_st9_table` passed AC37 and AC38.
- `./build/e2_st10_capacity` passed AC39 and AC42.
- `./build/e2_st12_oracle` passed those same cases. After AC39, `find_order` for `#7` was empty and a later add of `#2` returned `DuplicateOrderId` at sequence `9`.

### Acceptance Criteria
- AC3: PASS
- AC5: PASS
- AC6: PASS
- AC8: PASS
- AC37: PASS
- AC38: PASS
- AC39: PASS
- AC42: PASS

## R5 - Capacity reject on add (Sub-Task: ST10)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Existing add checks and `PriceOutsideWindow` run before `CapacityExhausted`.

### Evidence
- `./build/e2_st2_slots` passed AC4, AC6, and AC7.
- `./build/e2_st10_capacity` passed AC39.
- `./build/e2_st12_oracle` passed `Ac4ThirdRestingAddIsCapacityExhausted`, `Ac6FullAcceptedIdCapacityRejectsANewId`, `Ac7ExistingRejectWinsOverCapacityExhausted`, and `Ac39FullTableRejectsANewIdWithCapacityExhausted`.
- The probe observed AC4 `CapacityExhausted` at sequence `3` and AC39 `CapacityExhausted` at sequence `8`.

### Acceptance Criteria
- AC4: PASS
- AC6: PASS
- AC7: PASS
- AC39: PASS

## R6 - Sequence on a capacity reject (Sub-Task: ST2)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- A capacity reject consumes the next sequence.

### Evidence
- `./build/e2_st1_create` observed sequence `1`.
- `./build/e2_st2_slots` passed AC4 and AC6.
- `./build/e2_st10_capacity` passed AC39.
- `./build/e2_st12_oracle` observed AC4 sequence `3`, AC6 sequence `6`, and AC39 sequence `8`.
- The probe observed the same AC4 sequence `3` and AC39 sequence `8`.

### Acceptance Criteria
- AC4: PASS
- AC6: PASS
- AC39: PASS

## R7 - Cancel and modify do not take a new table entry (Sub-Task: ST10)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Cancel and modify do not insert a table entry.

### Evidence
- `./build/e2_st2_slots` passed AC5.
- `./build/e2_st10_capacity` passed AC41 and `ModifySucceedsWhileTheTableIsFull`.
- `./build/e2_st12_oracle` passed `Ac5CancelFreesARestingSlotAndKeepsTheIdAccepted` and `Ac41CancelAndModifyOfACollidingIdKeepTheOracleResult`.

### Acceptance Criteria
- AC5: PASS
- AC41: PASS

## R8 - Commands inside capacity keep the oracle result (Sub-Task: ST2)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- In-capacity commands keep the `OrderBook` events, sequences, and query results.

### Evidence
- Earlier pool suites compared in-capacity commands with `OrderBook`.
- `./build/e2_st5_queries` passed AC20 through AC25.
- `./build/e2_st12_oracle` re-ran AC3 and AC8 with the covering window and compared the in-capacity commands with `OrderBook`.

### Acceptance Criteria
- AC3: PASS
- AC8: PASS

## R9 - Resting maximum fits a 32-bit slot index (Sub-Task: ST6)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Create returns no book when the resting maximum is greater than `4294967295`.

### Evidence
- `./build/e2_st3_fifo` passed AC10.
- `./build/e2_st6_create` passed AC26.
- `./build/e2_st12_oracle` passed `Ac10RestingMaximumAboveSlotRangeReturnsNoBook`.

### Acceptance Criteria
- AC10: PASS
- AC26: PASS

## R10 - Each price level keeps time order with 32-bit links (Sub-Task: ST7)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Price levels live in the ladder and keep 32-bit FIFO links.

### Evidence
- `./build/e2_st3_fifo` passed AC11.
- `./build/e2_st5_queries` passed AC21.
- `./build/e2_st7_ladder` passed AC32.
- `./build/e2_st12_oracle` passed `Ac11ThreeOrdersAtOnePriceMatchInArrivalOrder`, `Ac21BestBidAndLevelAtFollowArrivalOrder`, and `Ac32QueriesInsideTheWindowMatchOrderBook`.
- The probe observed `level_at(Buy, 100)` list `#1`, then `#2`, then `#3`, each with original `10`, remaining `10`, filled `0`, and cancelled `0`.

### Acceptance Criteria
- AC11: PASS
- AC21: PASS
- AC32: PASS

## R11 - Matching stays price-time at the maker price (Sub-Task: ST3)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Matching starts at the best price and the level head, at the maker price.

### Evidence
- `./build/e2_st3_fifo` passed AC11 and AC15.
- `./build/e2_st4_modify` passed AC19.
- `./build/e2_st12_oracle` passed those same cases.

### Acceptance Criteria
- AC11: PASS
- AC15: PASS
- AC19: PASS

## R12 - A same-price modify that does not increase quantity keeps place (Sub-Task: ST4)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- A same-price modify that does not increase quantity keeps FIFO place.

### Evidence
- `./build/e2_st4_modify` passed AC12 and AC18.
- `./build/e2_st5_queries` passed AC22.
- `./build/e2_st12_oracle` passed those same cases.

### Acceptance Criteria
- AC12: PASS
- AC18: PASS
- AC22: PASS

## R13 - A larger quantity or a price change moves the order to the tail (Sub-Task: ST4)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- A larger quantity or a price change moves the order to the destination tail.

### Evidence
- `./build/e2_st4_modify` passed AC13, AC14, and AC19.
- `./build/e2_st5_queries` passed AC22.
- `./build/e2_st12_oracle` passed those same cases.

### Acceptance Criteria
- AC13: PASS
- AC14: PASS
- AC19: PASS
- AC22: PASS

## R14 - Cancel removes one order and keeps the remaining order (Sub-Task: ST3)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Cancel removes one resting order and keeps the others in order.

### Evidence
- `./build/e2_st3_fifo` passed AC15.
- `./build/e2_st7_ladder` passed AC31.
- `./build/e2_st12_oracle` passed `Ac15CancelRemovesOneOrderAndKeepsTheOthersInOrder` and `Ac31ClearingTheBestLevelMovesTheBestPrice`.

### Acceptance Criteria
- AC15: PASS
- AC31: PASS

## R15 - A rejected command leaves FIFO order unchanged (Sub-Task: ST3)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- A rejected command leaves resting order unchanged.

### Evidence
- `./build/e2_st3_fifo` passed AC16.
- `./build/e2_st5_queries` passed AC24.
- `./build/e2_st8_window` passed AC28 and AC30.
- `./build/e2_st10_capacity` passed AC39.
- `./build/e2_st12_oracle` passed those same cases.

### Acceptance Criteria
- AC16: PASS
- AC24: PASS
- AC28: PASS
- AC30: PASS

## R16 - Commands inside capacity keep the oracle result (Sub-Task: ST4)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- In-capacity commands keep `OrderBook` events, sequences, `find_order`, and `total_resting_orders`.

### Evidence
- `./build/e2_st3_fifo` and `./build/e2_st4_modify` compared those results with `OrderBook`.
- `./build/st2_rest` passed 5 tests.
- `./build/e2_st12_oracle` re-ran AC11 through AC19 with the covering window and compared those commands with `OrderBook`.

### Acceptance Criteria
- AC11: PASS
- AC12: PASS
- AC13: PASS
- AC14: PASS
- AC15: PASS
- AC16: PASS
- AC17: PASS
- AC18: PASS
- AC19: PASS

## R17 - The other OrderBook queries return the same results (Sub-Task: ST5)
Status: PASS

### Implementation
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `PooledOrderBook` declares the seven queries and its own `Quote`, `OrderView`, and `LevelView`.

### Evidence
- `./build/e2_st5_queries` passed AC20 through AC25.
- `./build/e2_st7_ladder` passed AC32.
- `./build/e2_st12_oracle` re-ran AC20 through AC25 and AC32 and compared those query results with `OrderBook`.

### Acceptance Criteria
- AC20: PASS
- AC21: PASS
- AC22: PASS
- AC23: PASS
- AC24: PASS
- AC25: PASS
- AC32: PASS

## R18 - A query does not change the book or the sequence (Sub-Task: ST5)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Queries are const reads and do not increment the sequence.

### Evidence
- `./build/e2_st5_queries` passed AC20, AC21, AC23, and AC24.
- `./build/e2_st10_capacity` passed `QueriesLeaveTheNextCommandSequenceUnchanged`.
- `./build/e2_st11_alloc` passed AC47. After `depth` and `level_at`, the next command returned sequence `6`.
- `./build/e2_st12_oracle` passed `Ac21BestBidAndLevelAtFollowArrivalOrder`, `Ac23BestAskSpreadDepthAndAMissingPrice`, `Ac24RejectedCommandLeavesTheQueryResultsUnchanged`, and `Ac32QueriesInsideTheWindowMatchOrderBook`. Those tests observed the next command at sequences `4`, `7`, `8`, and `4`.

### Acceptance Criteria
- AC20: PASS
- AC21: PASS
- AC23: PASS
- AC24: PASS
- AC32: PASS
- AC47: PASS

## R19 - Create takes the price window and the ladder kind (Sub-Task: ST6)
Status: PASS

### Implementation
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- Create takes the window and `Direct` or `Ring`.

### Evidence
- `./build/e2_st6_create` passed AC26.
- `./build/e2_st7_ladder` passed AC27.
- `./build/e2_st12_oracle` passed `Ac26InvalidAndValidS3Create` and `Ac27InclusiveWindowBoundsCanRest`.

### Acceptance Criteria
- AC26: PASS
- AC27: PASS
- AC35: PASS

## R20 - An invalid window or an earlier create failure returns no book (Sub-Task: ST9)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Invalid maxima, an invalid window, or an allocation failure returns no book.

### Evidence
- `./build/e2_st6_create` passed AC26.
- `./build/e2_st3_fifo` passed AC10.
- `./build/e2_st9_table` passed AC36.
- `./build/e2_st12_oracle` passed those same create cases.

### Acceptance Criteria
- AC10: PASS
- AC26: PASS
- AC36: PASS

## R21 - Price levels live in the chosen ladder (Sub-Task: ST7)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Bid and ask ladders store the price levels. The price-level maps are gone.

### Evidence
- Header inspection found no `bids_` or `asks_`.
- `./build/e2_st7_ladder` passed AC27 and AC33.
- `./build/e2_st12_oracle` passed `Ac27InclusiveWindowBoundsCanRest` and `Ac33RingMatchesDirectIncludingPriceOutsideWindow`.
- `gdb` observed bid and ask ladder size `21` on window `90` through `110`, and ladder size `1000` on the covering window `1` through `1000`.

### Acceptance Criteria
- AC27: PASS
- AC33: PASS

## R22 - The occupancy bitset finds the best prices, and an empty level is cleared (Sub-Task: ST7)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Best prices come from the occupancy bitset. An empty level clears its bit.

### Evidence
- `./build/e2_st7_ladder` passed AC31 and AC32.
- `./build/e2_st12_oracle` passed `Ac31ClearingTheBestLevelMovesTheBestPrice` and `Ac32QueriesInsideTheWindowMatchOrderBook`.
- `gdb` observed occupancy level-0 size `1` after create and after the AC46 cancel.

### Acceptance Criteria
- AC31: PASS
- AC32: PASS

## R23 - Both ladder kinds use the same window, and the ladder does not move (Sub-Task: ST7)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Direct and Ring use the constructed window. The ladder does not grow.

### Evidence
- `./build/e2_st7_ladder` passed AC33.
- `./build/e2_st8_window` passed AC33 including `PriceOutsideWindow`.
- `./build/e2_st12_oracle` passed `Ac33RingMatchesDirectIncludingPriceOutsideWindow`. After the AC27 commands, a later buy at `89` returned `PriceOutsideWindow`, and `best_bid` stayed `90` with `best_ask` `110`.
- The probe observed the same Ring match, including sequence `3` and `PriceOutsideWindow` for the later buy at `89`.
- `gdb` observed ladder size `21` after create, after the AC46 commands, and after the AC39 reject.

### Acceptance Criteria
- AC27: PASS
- AC33: PASS

## R24 - An add price outside the window is PriceOutsideWindow (Sub-Task: ST8)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- An outside-window add returns `PriceOutsideWindow` after the existing checks and before `CapacityExhausted`.

### Evidence
- `./build/e2_st8_window` passed AC28 and AC29.
- `./build/e2_st11_alloc` passed AC49. Buy `#4` at `89` returned `PriceOutsideWindow` at sequence `7`.
- `./build/e2_st12_oracle` passed `Ac28OutsideWindowAddIsPriceOutsideWindow` and `Ac29OutsideWindowPriceWinsOverCapacityExhausted`.
- The probe observed AC28 `PriceOutsideWindow` at sequence `3`.

### Acceptance Criteria
- AC28: PASS
- AC29: PASS
- AC49: PASS

## R25 - A modify price outside the window is PriceOutsideWindow (Sub-Task: ST8)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- An outside-window modify returns `PriceOutsideWindow` after the existing modify checks.

### Evidence
- `./build/e2_st8_window` passed AC30.
- `./build/e2_st11_alloc` passed AC49. Modify `#2` to `89` returned `PriceOutsideWindow` at sequence `8`, and `#2` stayed at price `99` with remaining `6`.
- `./build/e2_st12_oracle` passed `Ac30OutsideWindowModifyIsPriceOutsideWindow`.
- The probe observed the same AC49 modify reject at sequence `8`.

### Acceptance Criteria
- AC30: PASS
- AC49: PASS

## R26 - A price-window reject consumes a sequence and leaves the book unchanged (Sub-Task: ST8)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- A `PriceOutsideWindow` reject consumes a sequence and leaves the book unchanged.

### Evidence
- `./build/e2_st8_window` passed AC28, AC29, and AC30.
- `./build/e2_st10_capacity` passed AC40.
- `./build/e2_st12_oracle` passed those same cases.
- The probe observed AC28 sequences `3` and `4`, AC49 sequences `7` and `8`, empty `find_order` for `#4`, and `best_bid` still price `99`, total `6`, count `1`.

### Acceptance Criteria
- AC28: PASS
- AC29: PASS
- AC30: PASS
- AC49: PASS

## R27 - Commands inside the window keep the oracle result, and queries keep their shapes (Sub-Task: ST8)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- In-window commands match `OrderBook`. Direct and Ring return the same results.

### Evidence
- `./build/e2_st7_ladder` passed AC27, AC32, AC33, and AC34.
- `./build/e2_st8_window` passed AC33.
- `./build/e2_st12_oracle` passed those same cases, including the later buy at `89`.

### Acceptance Criteria
- AC27: PASS
- AC32: PASS
- AC33: PASS
- AC34: PASS
- AC35: PASS

## R28 - One open-addressing table replaces the accepted-id slab (Sub-Task: ST9)
Status: PASS

### Implementation
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- The accepted-id slab is gone. The id table slot count equals the accepted-id maximum.

### Evidence
- Header inspection found `id_table_` and no `accepted_records_`.
- `gdb` observed table size `5` after `create(4, 5, 90, 110, Direct)`.
- `./build/e2_st9_table` passed AC36 and AC43.
- `./build/e2_st10_capacity` passed AC39.
- `./build/e2_st12_oracle` passed those same cases.

### Acceptance Criteria
- AC36: PASS
- AC39: PASS
- AC43: PASS

## R29 - The table is allocated at create and does not grow (Sub-Task: ST9)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Create allocates the table. Later commands do not grow it.

### Evidence
- `gdb` observed table size `5` after create, after the AC46 commands, and after the AC39 reject.
- `./build/e2_st9_table` passed AC36 and AC37.
- `./build/e2_st12_oracle` passed those same cases.

### Acceptance Criteria
- AC36: PASS
- AC37: PASS

## R30 - Lookup hashes the id and probes the table (Sub-Task: ST9)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Lookup hashes the id modulo the table slot count and probes linearly. Order id `0` is valid.

### Evidence
- `./build/e2_st9_table` passed AC37 and AC38.
- `./build/e2_st12_oracle` passed `Ac37CollidingIdIsFoundAndCancelledIdStaysAccepted` and `Ac38OrderIdZeroCanBeAcceptedFoundAndCancelled`.

### Acceptance Criteria
- AC37: PASS
- AC38: PASS

## R31 - Cancel, modify, duplicate detection, and find_order use the table (Sub-Task: ST9)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- Cancel, modify, duplicate detection, and `find_order` look up the id table.

### Evidence
- `./build/e2_st9_table` passed AC37 and AC38.
- `./build/e2_st10_capacity` passed AC41 and AC42.
- `./build/e2_st12_oracle` passed those same cases.

### Acceptance Criteria
- AC37: PASS
- AC38: PASS
- AC41: PASS
- AC42: PASS

## R32 - A full table is CapacityExhausted after the existing add checks and PriceOutsideWindow (Sub-Task: ST10)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- A full table returns `CapacityExhausted` after the existing checks and `PriceOutsideWindow`.

### Evidence
- `./build/e2_st10_capacity` passed AC39, AC40, and AC42.
- `./build/e2_st11_alloc` passed AC50. Buy `#2` returned `CapacityExhausted` at sequence `2`.
- `./build/e2_st12_oracle` passed `Ac39FullTableRejectsANewIdWithCapacityExhausted`, `Ac40ExistingRejectAndPriceOutsideWindowWinOverAFullTable`, and `Ac42NeverRestingAcceptOccupiesATableEntry`.
- The probe observed AC39 sequence `8`. `gdb` after that reject observed accepted count `5`, table size `5`, `find_order` for `#6` remaining `10`, and empty `find_order` for `#7`.

### Acceptance Criteria
- AC39: PASS
- AC40: PASS
- AC42: PASS
- AC50: PASS

## R33 - Commands inside capacity and the window keep the oracle result (Sub-Task: ST10)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- In-capacity in-window commands match `OrderBook`. Lookup on the command path does not allocate.

### Evidence
- `./build/e2_st9_table` passed AC37, AC38, and AC43.
- `./build/e2_st10_capacity` passed AC41, AC43, and AC44.
- `./build/e2_st12_oracle` re-ran AC37, AC38, AC41, AC43, and AC44 and compared the in-window commands with `OrderBook`.
- The probe observed the AC46 buy allocate one raw buffer, the returned event list, and a book-storage count of `0`.

### Acceptance Criteria
- AC37: PASS
- AC38: PASS
- AC41: PASS
- AC43: PASS
- AC44: PASS

## R34 - The public methods and CommandResult stay the same (Sub-Task: ST11)
Status: PASS

### Implementation
- `include/lob/pooled_order_book.hpp`
- `include/lob/event.hpp`
- S5 did not change the public methods. `create` takes the five existing arguments and no allocator. `check_invariants` is not declared. `CommandResult` stays a sequence and a vector of events. `OrderBook` was not changed.

### Evidence
- Header inspection found `create`, `add`, `cancel`, `modify`, `find_order`, `total_resting_orders`, and the R17 queries, and found no `check_invariants`.
- `tests/e2_st11_alloc.cpp` and `tests/e2_st12_oracle.cpp` static-assert that `create` takes five arguments and that `PooledOrderBook` has no `check_invariants`.
- `./build/e2_st11_alloc` passed AC45. `create(4, 5, 90, 110, Direct)` returned a book whose first command returned sequence `1`.
- `include/lob/order_book.hpp` and `src/order_book.cpp` match the open folder. `OrderBook` still declares `check_invariants()`.
- `./build/e2_st12_oracle` passed `Ac54OrderBookIsUnchangedByTheOracleStory`.

### Acceptance Criteria
- AC45: PASS
- AC54: PASS

## R35 - Create may allocate, and the allocation count starts after create (Sub-Task: ST11)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- `tests/e2_st11_alloc.cpp`
- `tests/e2_st12_oracle.cpp`
- Create allocates the resting slab, the id table, both ladders, and both occupancy bitsets. The S5 count starts after `create` returns.

### Evidence
- The allocation probe measured `create(4, 5, 90, 110, Direct)` and printed `CREATE_ALLOCS 8`.
- `gdb` after that create observed resting-slot count `4`, table size `5`, ladder size `21`, and occupancy level-0 size `1`. `next_sequence_` was still `1`.
- `./build/e2_st11_alloc` passed AC45. The test left the count off during `create`. The first command returned sequence `1`.
- `./build/e2_st12_oracle` left the count off during `create`. `Ac2PositiveMaximaReturnABook` observed the first command at sequence `1`.

### Acceptance Criteria
- AC45: PASS

## R36 - After create, add, cancel, and modify do not allocate the book's own storage (Sub-Task: ST11)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- `tests/e2_st11_alloc.cpp`
- `tests/e2_st12_oracle.cpp`
- After create, the command path writes into the storage allocated at create. The returned event list may allocate and is not counted as book storage.

### Evidence
- `./build/e2_st11_alloc` passed AC46, AC48, AC49, AC50, and AC51. Each named `add`, `cancel`, and `modify`, including `InvalidQuantity`, `PriceOutsideWindow`, and `CapacityExhausted`, had a book-storage allocation count of `0` on `Direct` and on `Ring`.
- `./build/e2_st12_oracle` required a book-storage allocation count of `0` on each measured `add`, `cancel`, and `modify` in the AC1 through AC44 re-run.
- The probe observed the same sequences and the same book-storage count of `0`. The AC46 buy allocated one raw buffer, and that buffer was the returned event list.
- `gdb` observed resting-slot count `4`, table size `5`, ladder size `21`, and occupancy size `1` after create and after the AC46 commands.
- Command-path `push_back` is only for the returned event list.
- `./build-san/e2_st11_alloc` and `./build-san/e2_st12_oracle` passed the same checks with no sanitizer report.

### Acceptance Criteria
- AC46: PASS
- AC48: PASS
- AC49: PASS
- AC50: PASS
- AC51: PASS
- AC52: PASS

## R37 - The test observes allocation after create (Sub-Task: ST11)
Status: PASS

### Implementation
- `tests/e2_st11_alloc.cpp`
- `tests/e2_st12_oracle.cpp`
- `CMakeLists.txt`
- The S5 binaries replace global `operator new` and `operator delete` and count allocations while one `PooledOrderBook` command runs. The counter is not a method on the book.

### Evidence
- Source inspection found the replacements for scalar, array, sized, and nothrow `new` and `delete` in both S5 tests. The count starts only inside the measure helpers, after `create` returns.
- `nm -C build/e2_st11_alloc` and `nm -C build/e2_st12_oracle` showed those replacement symbols.
- `./build/e2_st11_alloc` passed AC46. Each named command was measured on its own.
- `./build/e2_st12_oracle` measured each re-run command on its own.
- `ctest --test-dir build -R e2_st11` passed 1 of 1. `ctest --test-dir build -R e2_st12` passed 1 of 1.
- The probe counted a deliberate 64-byte allocation during a measured command and printed `HARNESS_EXTRA 1`.
- `PooledOrderBook` does not declare an allocation counter.

### Acceptance Criteria
- AC46: PASS
- AC48: PASS
- AC49: PASS
- AC50: PASS
- AC51: PASS
- AC52: PASS

## R38 - A query keeps its allocation rule and does not change the book (Sub-Task: ST11)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- `tests/e2_st11_alloc.cpp`
- Queries stay reads. `depth` and `level_at` may allocate for the returned copy. Those copies are not book storage.

### Evidence
- `./build/e2_st11_alloc` passed AC47. After AC46, `depth(Buy, 2)` and `level_at(Buy, 99)` matched `OrderBook`. `level_at(Buy, 99)` listed `#2` with remaining `6`. The next command returned sequence `6`.
- The probe observed the same AC47 results.
- `depth` and `level_at` allocate only for their returned copies.
- `./build-san/e2_st11_alloc` passed AC47.

### Acceptance Criteria
- AC47: PASS

## R39 - A command inside capacity and the window matches OrderBook (Sub-Task: ST12)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- `tests/e2_st12_oracle.cpp`
- In-window in-capacity commands keep the `OrderBook` events, sequences, and query results. Shared rejects are compared the same way.

### Evidence
- `./build/e2_st11_alloc` passed AC46 and AC48. Those commands and the shared `InvalidQuantity` reject matched `OrderBook` events, sequences, and query results.
- `./build/e2_st12_oracle` re-ran AC1 through AC44. While the books stayed aligned, `ComparedAdd`, `ComparedCancel`, and `ComparedModify` compared events, sequences, and the R17 query results with `OrderBook`.
- The probe observed the AC46 commands, the AC48 `InvalidQuantity` reject, and the covering-window AC3 adds match `OrderBook`. It also observed shared `InvalidTimeInForce`, `PostOnlyWouldCross`, and `InvalidPrice` rejects match `OrderBook`, each with a book-storage allocation count of `0`.
- `./build/e2_st12_oracle` passed `Ac54OrderBookIsUnchangedByTheOracleStory`.
- `include/lob/order_book.hpp` and `src/order_book.cpp` were unchanged.

### Acceptance Criteria
- AC46: PASS
- AC48: PASS
- AC52: PASS
- AC54: PASS

## R40 - A capacity or price-window reject is checked on PooledOrderBook only (Sub-Task: ST12)
Status: PASS

### Implementation
- `src/pooled_order_book.cpp`
- `tests/e2_st12_oracle.cpp`
- `CapacityExhausted` and `PriceOutsideWindow` leave `PooledOrderBook` unchanged and are not compared with `OrderBook`.

### Evidence
- `./build/e2_st11_alloc` passed AC49 and AC50. The outside-window add returned sequence `7`. The outside-window modify returned sequence `8`. The full-book add returned `CapacityExhausted` at sequence `2`. Each of those rejects had a book-storage allocation count of `0`. The AC49 and AC50 tests do not compare those rejects with `OrderBook`.
- `./build/e2_st12_oracle` checked AC4, AC6, AC8, AC28, AC29, AC30, AC33, AC39, AC40, AC42, and AC43 on `PooledOrderBook`. `IsPooledOnlyReject` skips the `OrderBook` comparison for `CapacityExhausted` and `PriceOutsideWindow`.
- The probe observed AC4 sequence `3`, AC28 sequence `3`, AC39 sequence `8`, and AC49 sequences `7` and `8`. Each rejected id stayed unaccepted. `OrderBook` accepted the covering-window third buy and the outside-window buy at `89`, so those pooled-only rejects were not compared with `OrderBook`.
- Shared rejects that win over those pooled-only reasons stayed compared with `OrderBook` while the books were still aligned. AC7 and AC40 observed `DuplicateOrderId`, `InvalidQuantity`, and `PriceOutsideWindow` ahead of a full table.

### Acceptance Criteria
- AC48: PASS
- AC49: PASS
- AC50: PASS
- AC52: PASS

## R41 - The suite re-runs the Epic 2 cases, and both builds run the tests (Sub-Task: ST12)
Status: PASS

### Implementation
- `tests/e2_st12_oracle.cpp`
- `tests/e2_st11_alloc.cpp`
- `CMakeLists.txt`
- The S5 suite re-runs AC1 through AC44. AC1 through AC25 use the covering window. Direct and Ring return the same S5 results. Both builds run the S5 tests. No benchmark is added.

### Evidence
- `./build/e2_st12_oracle` passed 45 tests covering AC1 through AC44, AC33, AC43, and AC54.
- `./build/e2_st11_alloc` passed AC51. `Ring` returned the same events, sequences, query results, and book-storage allocation counts as `Direct` for the AC45 through AC50 commands.
- `./build/e2_st12_oracle` passed `Ac33RingMatchesDirectIncludingPriceOutsideWindow` and `Ac43RingMatchesDirectForAc36ThroughAc42`. The Ring helpers compared events, allocation counts, and query results with `Direct`.
- The probe observed the AC33 Ring match, including the later buy at `89`.
- `./build/e2_st11_alloc` passed 7 tests. `./build/e2_st12_oracle` passed 45 tests. `./build-san/e2_st11_alloc` passed 7 tests. `./build-san/e2_st12_oracle` passed 45 tests. `ctest --test-dir build-san -R 'e2_st11|e2_st12'` passed 2 of 2. No sanitizer report was printed.
- `CMakeLists.txt` has no benchmark target. The ST11 checks were not weakened.

### Acceptance Criteria
- AC51: PASS
- AC52: PASS
- AC53: PASS
- AC54: PASS

## AC1 - Zero maximum returns no book
Status: PASS

### Evidence
- `./build/e2_st1_create` passed `Ac1ZeroMaximumReturnsNoBook`.
- `./build/e2_st12_oracle` passed `Ac1ZeroMaximumReturnsNoBook` with the covering window `1` through `1000` and `Direct`.
- The probe observed `create(0, 3, 1, 1000, Direct)` and `create(2, 0, 1, 1000, Direct)` return no book.

## AC2 - Positive maxima return a book
Status: PASS

### Evidence
- `./build/e2_st1_create` passed `Ac2PositiveMaximaReturnABookAndSequenceStartsAtOne`.
- `./build/e2_st12_oracle` passed `Ac2PositiveMaximaReturnABook`. The covering-window book returned sequence `1` on the first command.

## AC3 - Two resting orders fill the resting capacity
Status: PASS

### Evidence
- `./build/e2_st2_slots` passed `Ac3TwoRestingOrdersFillTheRestingCapacity`.
- `./build/e2_st12_oracle` passed `Ac3TwoRestingOrdersFillTheRestingCapacity` on the covering window. Both adds returned `Accepted` and matched `OrderBook`. `find_order` found both ids.
- The probe observed the same covering-window rests at sequences `1` and `2`, each with a book-storage allocation count of `0`.

## AC4 - A third resting add is CapacityExhausted
Status: PASS

### Evidence
- `./build/e2_st2_slots` passed `Ac4ThirdRestingAddIsCapacityExhausted`.
- `./build/e2_st12_oracle` passed `Ac4ThirdRestingAddIsCapacityExhausted`. Buy `#3` returned `CapacityExhausted` at sequence `3`. `find_order` for `#1` and `#2` stayed remaining `10`. `find_order` for `#3` was empty. That reject was not compared with `OrderBook`.
- The probe observed the same reject. `OrderBook` accepted that third buy.
- `gdb` after that reject observed accepted count `2`, empty `find_order` for `#3`, and window `1` through `1000`.

## AC5 - Cancel frees a resting slot and keeps the id accepted
Status: PASS

### Evidence
- `./build/e2_st2_slots` passed `Ac5CancelFreesARestingSlotAndKeepsTheIdAccepted`.
- `./build/e2_st12_oracle` passed `Ac5CancelFreesARestingSlotAndKeepsTheIdAccepted`. Cancel `#1` returned `Cancelled` for `10` at sequence `4`. Buy `#3` rested at sequence `5`. A later add of `#1` returned `DuplicateOrderId` at sequence `6`.

## AC6 - A full accepted-id capacity rejects a new id
Status: PASS

### Evidence
- `./build/e2_st2_slots` passed `Ac6FullAcceptedIdCapacityRejectsANewId`.
- `./build/e2_st12_oracle` passed `Ac6FullAcceptedIdCapacityRejectsANewId`. Buy `#4` returned `CapacityExhausted` at sequence `6`. `find_order` for `#3` stayed unchanged. `find_order` for `#4` was empty. `total_resting_orders()` was `1`.

## AC7 - An existing reject wins over CapacityExhausted
Status: PASS

### Evidence
- `./build/e2_st2_slots` passed `Ac7ExistingRejectWinsOverCapacityExhausted`.
- `./build/e2_st12_oracle` passed `Ac7ExistingRejectWinsOverCapacityExhausted`. Add of `#3` returned `DuplicateOrderId` at sequence `6`. A quantity-`0` add returned `InvalidQuantity` at sequence `7`. Those shared rejects matched `OrderBook`.

## AC8 - A never-resting accept uses only a table entry
Status: PASS

### Evidence
- `./build/e2_st2_slots` passed `Ac8NeverRestingAcceptUsesOnlyAnAcceptedIdRecord`.
- `./build/e2_st12_oracle` passed `Ac8NeverRestingAcceptUsesOnlyATableEntry`. After the IOC fill, `total_resting_orders()` was `0`. Buy `#3` returned `CapacityExhausted` at sequence `3`.

## AC9 - OrderBook is unchanged
Status: PASS

### Evidence
- `./build/e2_st1_create` passed `Ac9OrderBookStillRestsTheTwoBuys`.
- `./build/e2_st12_oracle` passed `Ac9OrderBookStillRestsTheTwoBuys`.
- `./build/st2_rest` passed 5 tests.

## AC10 - A resting maximum above the 32-bit slot range returns no book
Status: PASS

### Evidence
- `./build/e2_st3_fifo` passed `Ac10RestingMaximumAboveSlotRangeReturnsNoBook`.
- `./build/e2_st12_oracle` passed `Ac10RestingMaximumAboveSlotRangeReturnsNoBook` with the covering window. `create(4, 5, 1, 1000, Direct)` returned a book whose first command returned sequence `1`.

## AC11 - Three orders at one price match in arrival order
Status: PASS

### Evidence
- `./build/e2_st3_fifo` passed `Ac11ThreeOrdersAtOnePriceMatchInArrivalOrder`.
- `./build/e2_st12_oracle` passed `Ac11ThreeOrdersAtOnePriceMatchInArrivalOrder`. The sell traded with `#1` for `10` at price `100`. `find_order` for `#1` was empty. `#2` and `#3` still showed remaining `10`. Those commands matched `OrderBook`.

## AC12 - A same-price decrease keeps the order in place
Status: PASS

### Evidence
- `./build/e2_st4_modify` passed `Ac12SamePriceDecreaseKeepsTheOrderInPlace`.
- `./build/e2_st12_oracle` passed `Ac12SamePriceDecreaseKeepsTheOrderInPlace`. The modify kept place. The later sell traded with `#1`.

## AC13 - A quantity increase moves the order to the tail
Status: PASS

### Evidence
- `./build/e2_st4_modify` passed `Ac13QuantityIncreaseMovesTheOrderToTheTail`.
- `./build/e2_st12_oracle` passed `Ac13QuantityIncreaseMovesTheOrderToTheTail`. The later sell traded with `#2`. `#1` still showed remaining `12`.

## AC14 - A price change moves the order to the tail of the new price
Status: PASS

### Evidence
- `./build/e2_st4_modify` passed `Ac14PriceChangeMovesTheOrderToTheTailOfTheNewPrice`.
- `./build/e2_st12_oracle` passed `Ac14PriceChangeMovesTheOrderToTheTailOfTheNewPrice`. The later sell traded with `#2` at price `99`. `#1` stayed at price `99` with remaining `10`.

## AC15 - Cancel removes one order and keeps the others in order
Status: PASS

### Evidence
- `./build/e2_st3_fifo` passed `Ac15CancelRemovesOneOrderAndKeepsTheOthersInOrder`.
- `./build/e2_st12_oracle` passed `Ac15CancelRemovesOneOrderAndKeepsTheOthersInOrder`. After cancel `#2`, the sells traded with `#1` and then `#3`.

## AC16 - A rejected add leaves the head in place
Status: PASS

### Evidence
- `./build/e2_st3_fifo` passed `Ac16RejectedAddLeavesTheHeadInPlace`.
- `./build/e2_st12_oracle` passed `Ac16RejectedAddLeavesTheHeadInPlace`. The quantity-`0` reject returned sequence `4`. The later sell still traded with `#1`.

## AC17 - OrderBook still matches the earliest order first
Status: PASS

### Evidence
- `./build/e2_st4_modify` passed `Ac17OrderBookStillMatchesTheEarliestOrderFirst`.
- `./build/e2_st12_oracle` passed `Ac17OrderBookStillMatchesTheEarliestOrderFirst`.

## AC18 - A same-price modify that keeps the quantity keeps place
Status: PASS

### Evidence
- `./build/e2_st4_modify` passed `Ac18SamePriceSameQuantityKeepsPlace`.
- `./build/e2_st12_oracle` passed `Ac18SamePriceSameQuantityKeepsPlace`. The later sell traded with `#1`.

## AC19 - A crossing price change matches at the maker price
Status: PASS

### Evidence
- `./build/e2_st4_modify` passed `Ac19CrossingPriceChangeMatchesAtTheMakerPrice`.
- `./build/e2_st12_oracle` passed `Ac19CrossingPriceChangeMatchesAtTheMakerPrice`. The modify traded with `#2` at price `101`. Both ids were then empty.

## AC20 - An empty book returns empty query results
Status: PASS

### Evidence
- `./build/e2_st5_queries` passed `Ac20EmptyBookReturnsEmptyQueryResults`.
- `./build/e2_st12_oracle` passed `Ac20EmptyBookReturnsEmptyQueryResults`. The empty-book queries matched `OrderBook`. The next command returned sequence `1`.

## AC21 - Best bid and level_at follow arrival order
Status: PASS

### Evidence
- `./build/e2_st5_queries` passed `Ac21BestBidAndLevelAtFollowArrivalOrder`.
- `./build/e2_st12_oracle` passed `Ac21BestBidAndLevelAtFollowArrivalOrder`. `best_bid` was price `100`, total `30`, count `3`. `level_at(Buy, 100)` listed `#1`, then `#2`, then `#3`. The queries left the next command at sequence `4`.
- The probe observed each listed order with original `10`, remaining `10`, filled `0`, and cancelled `0`.

## AC22 - level_at follows a kept place and a lost place
Status: PASS

### Evidence
- `./build/e2_st5_queries` passed `Ac22LevelAtFollowsAKeptPlaceAndALostPlace`.
- `./build/e2_st12_oracle` passed `Ac22LevelAtFollowsAKeptPlaceAndALostPlace`. After the decrease, `level_at` still listed `#1`, `#2`, `#3`, and `#2` had remaining `4` and cancelled `6`. After the increase, `level_at` listed `#2`, `#3`, then `#1`.

## AC23 - Best ask, spread, depth, and a missing price
Status: PASS

### Evidence
- `./build/e2_st5_queries` passed `Ac23BestAskSpreadDepthAndAMissingPrice`.
- `./build/e2_st12_oracle` passed `Ac23BestAskSpreadDepthAndAMissingPrice`. The sell returned sequence `6`. `best_ask` was price `101`, total `5`, count `1`. `spread` was `1`. `depth(Buy, 5)` returned price `100`, total `26`. The second book returned depth prices `100` then `99`. The queries left the next command at sequence `7`.

## AC24 - A rejected command leaves the query results unchanged
Status: PASS

### Evidence
- `./build/e2_st5_queries` passed `Ac24RejectedCommandLeavesTheQueryResultsUnchanged`.
- `./build/e2_st12_oracle` passed `Ac24RejectedCommandLeavesTheQueryResultsUnchanged`. The quantity-`0` reject returned sequence `7`. The next command returned sequence `8`.

## AC25 - OrderBook query results are unchanged
Status: PASS

### Evidence
- `./build/e2_st5_queries` passed `Ac25OrderBookQueryResultsAreUnchanged`.
- `./build/e2_st12_oracle` passed `Ac25OrderBookQueryResultsAreUnchanged`.

## AC26 - An invalid S3 create returns no book
Status: PASS

### Evidence
- `./build/e2_st6_create` passed both AC26 tests.
- `./build/e2_st12_oracle` passed `Ac26InvalidAndValidS3Create`. The invalid creates returned no book. The Direct book and the equal-bound Ring book each returned sequence `1` on the first command.

## AC27 - The inclusive window bounds can rest
Status: PASS

### Evidence
- `./build/e2_st7_ladder` passed `Ac27InclusiveWindowBoundsCanRest`.
- `./build/e2_st12_oracle` passed `Ac27InclusiveWindowBoundsCanRest`. Buy `#1` at `90` and sell `#2` at `110` rested. `spread` was `20`. Those results matched `OrderBook`.

## AC28 - An outside-window add is PriceOutsideWindow, and an existing reject still wins
Status: PASS

### Evidence
- `./build/e2_st8_window` passed `Ac28OutsideWindowAddIsPriceOutsideWindowAndExistingRejectWins`.
- `./build/e2_st12_oracle` passed `Ac28OutsideWindowAddIsPriceOutsideWindow`. Buy `#3` at `89` returned `PriceOutsideWindow` at sequence `3`. Buy `#3` at `111` returned `PriceOutsideWindow` at sequence `4`. Quantity `0` at `89` returned `InvalidQuantity`. Add of `#1` at `89` returned `DuplicateOrderId`. A FOK buy at `89` returned `FokInsufficientLiquidity`.
- The probe observed the sequence-`3` reject, `best_bid` still `100`, and `bid_level_count` still `2`.

## AC29 - An outside-window price wins over CapacityExhausted
Status: PASS

### Evidence
- `./build/e2_st8_window` passed `Ac29OutsideWindowPriceWinsOverCapacityExhausted`.
- `./build/e2_st12_oracle` passed `Ac29OutsideWindowPriceWinsOverCapacityExhausted`. Buy `#2` at `89` returned `PriceOutsideWindow` at sequence `2`. A later buy `#2` at `99` returned `CapacityExhausted` at sequence `3`.

## AC30 - An outside-window modify is PriceOutsideWindow, and an existing modify reject still wins
Status: PASS

### Evidence
- `./build/e2_st8_window` passed `Ac30OutsideWindowModifyIsPriceOutsideWindowAndExistingModifyRejectWins`.
- `./build/e2_st12_oracle` passed `Ac30OutsideWindowModifyIsPriceOutsideWindow`. Modify `#1` to `89` returned `PriceOutsideWindow` at sequence `2`. Quantity `0` returned `InvalidQuantity`. Price `0` returned `InvalidPrice`. Modify `#2` returned `UnknownOrderId`. `#1` still rested at `100` for `10`.

## AC31 - Clearing the best level moves the best price
Status: PASS

### Evidence
- `./build/e2_st7_ladder` passed `Ac31ClearingTheBestLevelMovesTheBestPrice`.
- `./build/e2_st12_oracle` passed `Ac31ClearingTheBestLevelMovesTheBestPrice`. After cancel `#1`, `best_bid` was price `99`, total `10`, count `1`. `level_at(Buy, 100)` was empty. `bid_level_count()` was `1`.

## AC32 - Queries inside the window match OrderBook, and an outside price is an empty view
Status: PASS

### Evidence
- `./build/e2_st7_ladder` passed `Ac32QueriesInsideTheWindowMatchOrderBook`.
- `./build/e2_st12_oracle` passed `Ac32QueriesInsideTheWindowMatchOrderBook`. The three adds returned sequences `1`, `2`, and `3`. `depth(Buy, 2)` returned prices `100` then `99`. `level_at(Buy, 89)` was empty. The queries left the next command at sequence `4`.

## AC33 - The ring ladder uses the same window and the same results
Status: PASS

### Evidence
- `./build/e2_st8_window` passed `Ac33RingMatchesDirectIncludingPriceOutsideWindow`.
- `./build/e2_st12_oracle` passed `Ac33RingMatchesDirectIncludingPriceOutsideWindow`. Ring matched Direct for the AC27, AC28, AC31, and AC32 commands. After those commands, a buy at `89` still returned `PriceOutsideWindow`. The window stayed `90` through `110`. Ring allocation counts matched Direct.
- The probe observed the same AC27 Ring match and the later buy at `89` at sequence `3`.

## AC34 - OrderBook is unchanged by the ladder story
Status: PASS

### Evidence
- `./build/e2_st7_ladder` passed `Ac34OrderBookStillRestsTheWindowBounds`.
- `./build/e2_st12_oracle` passed `Ac34OrderBookStillRestsTheWindowBounds`.

## AC35 - Earlier create cases use the S3 create and a covering window
Status: PASS

### Evidence
- `./build/e2_st12_oracle` created AC1 through AC25 books with `MakeCovering`, window `1` through `1000` and `Direct`.
- `./build/e2_st12_oracle` passed `Ac35CoveringWindowKeepsEarlierSequences`. The first covering-window command returned sequence `1`.
- `gdb` on the covering-window AC4 book observed minimum price `1`, maximum price `1000`, and ladder size `1000`.

## AC36 - A valid S4 create returns a book and the first command is sequence 1
Status: PASS

### Evidence
- `./build/e2_st9_table` passed `Ac36ValidCreateReturnsABookAndSequenceStartsAtOne`.
- `./build/e2_st12_oracle` passed `Ac36ValidS4CreateReturnsABook`. `create(4, 5, 90, 110, Direct)` returned a book whose first command returned sequence `1`. The invalid creates returned no book.

## AC37 - A colliding id is found, and a cancelled id stays accepted
Status: PASS

### Evidence
- `./build/e2_st9_table` passed `Ac37CollidingIdIsFoundAndCancelledIdStaysAccepted`.
- `./build/e2_st12_oracle` passed `Ac37CollidingIdIsFoundAndCancelledIdStaysAccepted`. Cancel `#1` left `find_order` for `#1` empty. A later add of `#1` returned `DuplicateOrderId` at sequence `4`. Buy `#6` rested at sequence `5`. Those commands matched `OrderBook`.

## AC38 - Order id 0 can be accepted, found, and cancelled
Status: PASS

### Evidence
- `./build/e2_st9_table` passed `Ac38OrderIdZeroCanBeAcceptedFoundAndCancelled`.
- `./build/e2_st12_oracle` passed `Ac38OrderIdZeroCanBeAcceptedFoundAndCancelled`. Buy `#0` rested at sequence `1`. Cancel `#0` returned sequence `2`. A later add of `#0` returned `DuplicateOrderId` at sequence `3`.

## AC39 - A full table rejects a new id with CapacityExhausted
Status: PASS

### Evidence
- `./build/e2_st10_capacity` passed `Ac39FullTableRejectsANewIdWithCapacityExhausted`.
- `./build/e2_st12_oracle` passed `Ac39FullTableRejectsANewIdWithCapacityExhausted`. Buy `#7` returned `CapacityExhausted` at sequence `8`. `find_order` for `#6` stayed unchanged. `find_order` for `#7` was empty. A later add of `#2` returned `DuplicateOrderId` at sequence `9`.
- The probe observed the same sequence `8` reject and the later sequence `9` duplicate.
- `gdb` after the sequence-`8` reject observed accepted count `5`, table size `5`, and empty `find_order` for `#7`.

## AC40 - An existing reject and PriceOutsideWindow win over a full table
Status: PASS

### Evidence
- `./build/e2_st10_capacity` passed `Ac40ExistingRejectAndPriceOutsideWindowWinOverAFullTable`.
- `./build/e2_st12_oracle` passed `Ac40ExistingRejectAndPriceOutsideWindowWinOverAFullTable`. On books prepared as AC39, add of `#6` returned `DuplicateOrderId` at sequence `8`, a quantity-`0` add returned `InvalidQuantity` at sequence `8`, and buy `#7` at `89` returned `PriceOutsideWindow` at sequence `8`. `find_order` for `#7` was empty.

## AC41 - Cancel and modify of a colliding id keep the oracle result
Status: PASS

### Evidence
- `./build/e2_st10_capacity` passed `Ac41CancelAndModifyOfACollidingIdKeepTheOracleResult`.
- `./build/e2_st12_oracle` passed `Ac41CancelAndModifyOfACollidingIdKeepTheOracleResult`. Modify `#6` returned sequence `6` and remaining `4`. Cancel `#6` returned sequence `7`. Modify `#1` returned `UnknownOrderId` at sequence `8`. Those commands matched `OrderBook`.

## AC42 - A never-resting accept occupies a table entry
Status: PASS

### Evidence
- `./build/e2_st10_capacity` passed `Ac42NeverRestingAcceptOccupiesATableEntry`.
- `./build/e2_st12_oracle` passed `Ac42NeverRestingAcceptOccupiesATableEntry` on `create(1, 2, 1, 1000, Direct)`. After the IOC fill, buy `#3` returned `CapacityExhausted` at sequence `3`.

## AC43 - Earlier criteria keep their results, and Ring matches Direct
Status: PASS

### Evidence
- `./build/e2_st12_oracle` re-ran AC1 through AC35 and kept their approved events, sequences, and query results.
- `./build/e2_st9_table` passed `Ac43RingMatchesDirectForAc36Ac37AndAc38`.
- `./build/e2_st10_capacity` passed `Ac43RingMatchesDirectForAc39ThroughAc42`.
- `./build/e2_st12_oracle` passed `Ac43RingMatchesDirectForAc36ThroughAc42`. Ring matched Direct events, sequences, query results, and book-storage allocation counts, including the AC39 sequence-`8` reject and the AC42 sequence-`3` reject.

## AC44 - OrderBook is unchanged by the id-table story
Status: PASS

### Evidence
- `./build/e2_st10_capacity` passed `Ac44OrderBookIsUnchangedByTheIdTableStory`.
- `./build/e2_st12_oracle` passed `Ac44OrderBookIsUnchangedByTheIdTableStory`. `OrderBook` rested `#2` and `#6`, and `find_order` for `#1` was empty.

## AC45 - Create may allocate, and the first command is sequence 1
Status: PASS

### Evidence
- `./build/e2_st11_alloc` passed `Ac45CreateMayAllocateAndFirstCommandIsSequenceOne`.
- `./build-san/e2_st11_alloc` passed the same test.
- The probe observed `create(4, 5, 90, 110, Direct)` return a book, create allocate `8` times, and the first command return sequence `1`.
- The test and the header show that `create` takes no allocator and that `check_invariants` is not a method on that book.
- The count started after `create` returned.

## AC46 - Rest, match, modify, and cancel allocate no book storage and match OrderBook
Status: PASS

### Evidence
- `./build/e2_st11_alloc` passed `Ac46RestMatchModifyAndCancelAllocateNoBookStorage`.
- `./build-san/e2_st11_alloc` passed the same test.
- The probe observed buy `#1` at sequence `1`, buy `#2` at sequence `2`, sell `#3` at sequence `3` with one `Trade` of `4` at `100` against `#1`, `#1` remaining `6`, modify `#2` at sequence `4` keeping place at price `99`, and cancel `#1` at sequence `5` with `Cancelled` for `6`. After the cancel, `find_order` for `#1` was empty and `best_bid` was price `99`, total `6`, count `1`.
- Each of those commands had a book-storage allocation count of `0`. The returned event list allocated and was not counted.
- Each command matched `OrderBook` events, sequences, and query results.
- `gdb` after those commands observed `#2` remaining `6` at price `99`, empty `find_order` for `#1`, and unchanged storage sizes.

## AC47 - Queries may allocate for the returned copy and leave the sequence
Status: PASS

### Evidence
- `./build/e2_st11_alloc` passed `Ac47QueriesMayAllocateAndLeaveTheSequence`.
- `./build-san/e2_st11_alloc` passed the same test.
- After AC46, `depth(Buy, 2)` and `level_at(Buy, 99)` matched `OrderBook`. `level_at(Buy, 99)` listed `#2` with remaining `6`. The book stayed unchanged. The next command returned sequence `6`.
- The probe observed the same query results.

## AC48 - A shared reject matches OrderBook and allocates no book storage
Status: PASS

### Evidence
- `./build/e2_st11_alloc` passed `Ac48SharedRejectMatchesOrderBook`.
- `./build-san/e2_st11_alloc` passed the same test.
- After AC47, buy `#4` with quantity `0` returned one `Rejected` event with `InvalidQuantity` at sequence `6`. `find_order` for `#2` still showed remaining `6`. The book-storage allocation count was `0`. The reject matched `OrderBook`.
- The probe observed the same reject.

## AC49 - PriceOutsideWindow leaves the book unchanged and is not compared with OrderBook
Status: PASS

### Evidence
- `./build/e2_st11_alloc` passed `Ac49PriceOutsideWindowIsNotCompared`.
- `./build-san/e2_st11_alloc` passed the same test.
- Buy `#4` at `89` returned `PriceOutsideWindow` at sequence `7`. `find_order` for `#4` was empty. `best_bid` stayed price `99`, total `6`, count `1`. The book-storage allocation count was `0`.
- Modify `#2` to `89` returned `PriceOutsideWindow` at sequence `8`. `#2` stayed at price `99` with remaining `6`. That modify also had a book-storage allocation count of `0`.
- The test does not compare those rejects with `OrderBook`. The probe observed the same rejects. `OrderBook` accepted the outside-window buy at `89`.

## AC50 - CapacityExhausted leaves the book unchanged and is not compared with OrderBook
Status: PASS

### Evidence
- `./build/e2_st11_alloc` passed `Ac50CapacityExhaustedIsNotCompared`.
- `./build-san/e2_st11_alloc` passed the same test.
- On `create(1, 2, 90, 110, Direct)`, buy `#1` rested at sequence `1`. Buy `#2` returned `CapacityExhausted` at sequence `2`. `find_order` for `#1` still showed remaining `10`. `find_order` for `#2` was empty. The book-storage allocation count was `0`.
- The test does not compare that reject with `OrderBook`. The probe observed the same reject.

## AC51 - Ring matches Direct for the S5 trace
Status: PASS

### Evidence
- `./build/e2_st11_alloc` passed `Ac51RingMatchesDirect`.
- `./build-san/e2_st11_alloc` passed the same test.
- The AC45 through AC50 commands on `Ring` returned the same events, sequences, query results, and book-storage allocation counts as `Direct`.

## AC52 - AC1 through AC44 are re-run against both books
Status: PASS

### Evidence
- `./build/e2_st12_oracle` passed 45 tests. Those tests re-ran AC1 through AC44. AC1 through AC25 used the covering window `1` through `1000` and `Direct`.
- Each re-run kept that criterion's approved events, sequences, and query results on `PooledOrderBook`.
- A command that stayed inside capacity and the price window returned the same events, the same sequence, and the same query results as `OrderBook` while the books stayed aligned.
- A `CapacityExhausted` or `PriceOutsideWindow` reject left `PooledOrderBook` unchanged and was not compared with `OrderBook`.
- Each measured `add`, `cancel`, and `modify` had a book-storage allocation count of `0`.
- `./build-san/e2_st12_oracle` passed the same 45 tests.
- The probe independently observed the covering-window AC3 and AC4 commands, AC28 sequence `3`, AC39 sequence `8`, and the AC33 Ring match.

## AC53 - The Debug build and the sanitizer build both run the S5 tests
Status: PASS

### Evidence
- The Debug build ran `./build/e2_st11_alloc` and `./build/e2_st12_oracle`. Those binaries cover AC45 through AC52.
- The sanitizer build in `build-san/` ran `./build-san/e2_st11_alloc` and `./build-san/e2_st12_oracle`. `ctest --test-dir build-san -R 'e2_st11|e2_st12'` passed 2 of 2.
- No sanitizer report was printed.
- No benchmark was added.
- The ST11 checks were not weakened. `tests/e2_st11_alloc.cpp` still has 7 tests.

## AC54 - OrderBook is unchanged by the oracle story
Status: PASS

### Evidence
- `./build/e2_st12_oracle` passed `Ac54OrderBookIsUnchangedByTheOracleStory`. The AC46 commands on `OrderBook` left `#2` remaining `6`, and `find_order` for `#1` was empty after the cancel.
- `./build-san/e2_st12_oracle` passed the same test.
- The probe observed the same `OrderBook` result.
- `include/lob/order_book.hpp` and `src/order_book.cpp` match between the session worktree and the open folder. `./build/st2_rest` passed 5 tests.

# Final Status
PASS

## Issues
- None.
- Epic 1 verification is now `PASS`. That later result is recorded in `verify/limit_order_book_verification.md`.

## Traceability
- R1 -> ST6 -> plan -> five-argument `create` -> `./build/e2_st1_create`, `./build/e2_st6_create`, `./build/e2_st9_table`, and `./build/e2_st12_oracle` -> AC1 PASS, AC2 PASS, AC26 PASS, AC35 PASS, AC36 PASS -> PASS
- R2 -> ST9 -> plan -> resting slab and id table -> `./build/e2_st2_slots`, `gdb`, `./build/e2_st10_capacity`, and `./build/e2_st12_oracle` -> AC2 PASS, AC3 PASS, AC9 PASS, AC36 PASS, AC39 PASS, AC42 PASS -> PASS
- R3 -> ST2 -> plan -> resting slot lifetime -> `./build/e2_st2_slots`, `./build/e2_st12_oracle`, and `gdb` -> AC3 PASS, AC4 PASS, AC5 PASS, AC8 PASS -> PASS
- R4 -> ST9 -> plan -> accepted-id table lifetime -> `./build/e2_st2_slots`, `./build/e2_st9_table`, `./build/e2_st10_capacity`, and `./build/e2_st12_oracle` -> AC3 PASS, AC5 PASS, AC6 PASS, AC8 PASS, AC37 PASS, AC38 PASS, AC39 PASS, AC42 PASS -> PASS
- R5 -> ST10 -> plan -> `CapacityExhausted` after existing rejects and `PriceOutsideWindow` -> `./build/e2_st2_slots`, `./build/e2_st10_capacity`, `./build/e2_st12_oracle`, and the probe -> AC4 PASS, AC6 PASS, AC7 PASS, AC39 PASS -> PASS
- R6 -> ST2 -> plan -> sequence on capacity reject -> `./build/e2_st1_create`, `./build/e2_st2_slots`, `./build/e2_st10_capacity`, `./build/e2_st12_oracle`, and the probe -> AC4 PASS, AC6 PASS, AC39 PASS -> PASS
- R7 -> ST10 -> plan -> cancel and modify take no new table entry -> `./build/e2_st2_slots`, `./build/e2_st10_capacity`, and `./build/e2_st12_oracle` -> AC5 PASS, AC41 PASS -> PASS
- R8 -> ST2 -> plan -> oracle results inside capacity -> earlier pool suites, `./build/e2_st5_queries`, and `./build/e2_st12_oracle` -> AC3 PASS, AC8 PASS -> PASS
- R9 -> ST6 -> plan -> 32-bit create limit -> `./build/e2_st3_fifo`, `./build/e2_st6_create`, and `./build/e2_st12_oracle` -> AC10 PASS, AC26 PASS -> PASS
- R10 -> ST7 -> plan -> 32-bit FIFO stored in the ladder -> `./build/e2_st3_fifo`, `./build/e2_st5_queries`, `./build/e2_st7_ladder`, `./build/e2_st12_oracle`, and the probe -> AC11 PASS, AC21 PASS, AC32 PASS -> PASS
- R11 -> ST3 -> plan -> price-time match -> `./build/e2_st3_fifo`, `./build/e2_st4_modify`, and `./build/e2_st12_oracle` -> AC11 PASS, AC15 PASS, AC19 PASS -> PASS
- R12 -> ST4 -> plan -> in-place modify -> `./build/e2_st4_modify`, `./build/e2_st5_queries`, and `./build/e2_st12_oracle` -> AC12 PASS, AC18 PASS, AC22 PASS -> PASS
- R13 -> ST4 -> plan -> tail move -> `./build/e2_st4_modify`, `./build/e2_st5_queries`, and `./build/e2_st12_oracle` -> AC13 PASS, AC14 PASS, AC19 PASS, AC22 PASS -> PASS
- R14 -> ST3 -> plan -> cancel keeps the remaining order -> `./build/e2_st3_fifo`, `./build/e2_st7_ladder`, and `./build/e2_st12_oracle` -> AC15 PASS, AC31 PASS -> PASS
- R15 -> ST3 -> plan -> rejected command leaves the head -> `./build/e2_st3_fifo`, `./build/e2_st5_queries`, `./build/e2_st8_window`, `./build/e2_st10_capacity`, and `./build/e2_st12_oracle` -> AC16 PASS, AC24 PASS, AC28 PASS, AC30 PASS -> PASS
- R16 -> ST4 -> plan -> oracle events and sequences -> `./build/e2_st3_fifo`, `./build/e2_st4_modify`, `./build/st2_rest`, and `./build/e2_st12_oracle` -> AC11 through AC19 PASS -> PASS
- R17 -> ST5 -> plan -> seven queries from the ladder -> `./build/e2_st5_queries`, `./build/e2_st7_ladder`, and `./build/e2_st12_oracle` -> AC20 through AC25 PASS, AC32 PASS -> PASS
- R18 -> ST5 -> plan -> queries do not consume a sequence -> `./build/e2_st5_queries`, `./build/e2_st10_capacity`, `./build/e2_st11_alloc`, and `./build/e2_st12_oracle` -> AC20 PASS, AC21 PASS, AC23 PASS, AC24 PASS, AC32 PASS, AC47 PASS -> PASS
- R19 -> ST6 -> plan -> window and ladder kind -> `./build/e2_st6_create`, `./build/e2_st7_ladder`, and `./build/e2_st12_oracle` -> AC26 PASS, AC27 PASS, AC35 PASS -> PASS
- R20 -> ST9 -> plan -> invalid create returns no book -> `./build/e2_st6_create`, `./build/e2_st3_fifo`, `./build/e2_st9_table`, and `./build/e2_st12_oracle` -> AC10 PASS, AC26 PASS, AC36 PASS -> PASS
- R21 -> ST7 -> plan -> levels live in the ladder -> source inspection, `gdb`, `./build/e2_st7_ladder`, and `./build/e2_st12_oracle` -> AC27 PASS, AC33 PASS -> PASS
- R22 -> ST7 -> plan -> bitset best prices and cleared empty levels -> `./build/e2_st7_ladder`, `./build/e2_st12_oracle`, and `gdb` -> AC31 PASS, AC32 PASS -> PASS
- R23 -> ST7 -> plan -> same window for both kinds, no grow -> `./build/e2_st7_ladder`, `./build/e2_st8_window`, `./build/e2_st12_oracle`, the probe, and `gdb` -> AC27 PASS, AC33 PASS -> PASS
- R24 -> ST8 -> plan -> add `PriceOutsideWindow` -> `./build/e2_st8_window`, `./build/e2_st11_alloc`, `./build/e2_st12_oracle`, and the probe -> AC28 PASS, AC29 PASS, AC49 PASS -> PASS
- R25 -> ST8 -> plan -> modify `PriceOutsideWindow` -> `./build/e2_st8_window`, `./build/e2_st11_alloc`, `./build/e2_st12_oracle`, and the probe -> AC30 PASS, AC49 PASS -> PASS
- R26 -> ST8 -> plan -> price-window reject sequence and unchanged book -> `./build/e2_st8_window`, `./build/e2_st10_capacity`, `./build/e2_st12_oracle`, and the probe -> AC28 PASS, AC29 PASS, AC30 PASS, AC49 PASS -> PASS
- R27 -> ST8 -> plan -> in-window oracle results and both ladder kinds -> `./build/e2_st7_ladder`, `./build/e2_st8_window`, and `./build/e2_st12_oracle` -> AC27 PASS, AC32 PASS, AC33 PASS, AC34 PASS, AC35 PASS -> PASS
- R28 -> ST9 -> plan -> open-addressing table replaces the accepted-id slab -> source inspection, `gdb`, `./build/e2_st9_table`, `./build/e2_st10_capacity`, and `./build/e2_st12_oracle` -> AC36 PASS, AC39 PASS, AC43 PASS -> PASS
- R29 -> ST9 -> plan -> table allocated at create and does not grow -> `gdb`, `./build/e2_st9_table`, and `./build/e2_st12_oracle` -> AC36 PASS, AC37 PASS -> PASS
- R30 -> ST9 -> plan -> hash, linear probe, occupied flag, and backward shift -> `./build/e2_st9_table` and `./build/e2_st12_oracle` -> AC37 PASS, AC38 PASS -> PASS
- R31 -> ST9 -> plan -> cancel, modify, duplicate detection, and `find_order` use the table -> `./build/e2_st9_table`, `./build/e2_st10_capacity`, and `./build/e2_st12_oracle` -> AC37 PASS, AC38 PASS, AC41 PASS, AC42 PASS -> PASS
- R32 -> ST10 -> plan -> full table `CapacityExhausted` -> `./build/e2_st10_capacity`, `./build/e2_st11_alloc`, `./build/e2_st12_oracle`, the probe, and `gdb` -> AC39 PASS, AC40 PASS, AC42 PASS, AC50 PASS -> PASS
- R33 -> ST10 -> plan -> oracle results inside capacity and the window -> `./build/e2_st9_table`, `./build/e2_st10_capacity`, `./build/e2_st12_oracle`, and the probe -> AC37 PASS, AC38 PASS, AC41 PASS, AC43 PASS, AC44 PASS -> PASS
- R34 -> ST11 -> plan -> public methods and `CommandResult` stay the same -> header inspection, `./build/e2_st11_alloc`, and `./build/e2_st12_oracle` -> AC45 PASS, AC54 PASS -> PASS
- R35 -> ST11 -> plan -> create may allocate and the count starts after create -> the probe, `gdb`, `./build/e2_st11_alloc`, and `./build/e2_st12_oracle` -> AC45 PASS -> PASS
- R36 -> ST11 -> plan -> no book-storage allocation after create -> `./build/e2_st11_alloc`, `./build/e2_st12_oracle`, the sanitizer builds, the probe, and `gdb` -> AC46 PASS, AC48 PASS, AC49 PASS, AC50 PASS, AC51 PASS, AC52 PASS -> PASS
- R37 -> ST11 -> plan -> the test observes allocation after create -> source inspection, `nm`, `./build/e2_st11_alloc`, `./build/e2_st12_oracle`, and the probe -> AC46 PASS, AC48 PASS, AC49 PASS, AC50 PASS, AC51 PASS, AC52 PASS -> PASS
- R38 -> ST11 -> plan -> queries keep their allocation rule -> `./build/e2_st11_alloc`, `./build-san/e2_st11_alloc`, and the probe -> AC47 PASS -> PASS
- R39 -> ST12 -> plan -> in-window commands match `OrderBook` -> `./build/e2_st11_alloc`, `./build/e2_st12_oracle`, and the probe -> AC46 PASS, AC48 PASS, AC52 PASS, AC54 PASS -> PASS
- R40 -> ST12 -> plan -> capacity and price-window rejects checked on `PooledOrderBook` only -> `./build/e2_st11_alloc`, `./build/e2_st12_oracle`, and the probe -> AC48 PASS, AC49 PASS, AC50 PASS, AC52 PASS -> PASS
- R41 -> ST12 -> plan -> Epic 2 re-run and both builds -> `./build/e2_st12_oracle`, `./build/e2_st11_alloc`, `./build-san/e2_st11_alloc`, `./build-san/e2_st12_oracle`, and the probe -> AC51 PASS, AC52 PASS, AC53 PASS, AC54 PASS -> PASS
