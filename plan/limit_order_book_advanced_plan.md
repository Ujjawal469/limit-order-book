# Implementation Plan: E4-S1 Iceberg and Reserve

## Scope
- Specification: `specify/limit_order_book_advanced_spec.md`
- Sub-Tasks: `specify/limit_order_book_advanced_subtasks.md`
- Approved text: R1–R16 and AC1–AC16
- Story: S1 only

## R1 - Iceberg entry (Sub-Task: ST1)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`

### Changes
- Add `add_iceberg` with the approved arguments and the existing `CommandResult`.
- Keep the call synchronous. Do not change the Epic 3 pipeline.

### Tests
- `tests/e4_st1_iceberg.cpp` calls `add_iceberg` and checks the returned sequence and `Accepted` event.

### Verification
- Build and run `e4_st1_iceberg`.

## R2 - Iceberg quantity rejects (Sub-Task: ST1)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Reject display `0`, total `0`, or display greater than total with `InvalidQuantity` before the existing add rejects.
- Leave the book unchanged.

### Tests
- AC6, AC7, and AC8.

### Verification
- `e4_st1_iceberg`.

## R3 - Existing add rejects (Sub-Task: ST1)

### Files
- `src/pooled_order_book.cpp`

### Changes
- After the iceberg quantity checks, apply `InvalidPrice`, `DuplicateOrderId`, and `InvalidTimeInForce`.
- Do not store a rejected id.

### Tests
- AC13.

### Verification
- `e4_st1_iceberg`.

## R4 - Full quantity can match (Sub-Task: ST2)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Match an accepted iceberg against its full total quantity.
- After a maker iceberg replenishes, continue matching while the taker still crosses.

### Tests
- AC12, and the AC2 fill.

### Verification
- `e4_st1_iceberg`.

## R5 - GTC remainder rests the display (Sub-Task: ST1)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`

### Changes
- Store the peak display, the visible remaining display, and the hidden reserve on the resting order.
- A `GTC` remainder rests `min(display, unmatched)` and keeps the rest hidden.
- Level totals use the visible display only.

### Tests
- AC1.

### Verification
- `e4_st1_iceberg`.

## R6 - Display replenishment (Sub-Task: ST2)

### Files
- `src/pooled_order_book.cpp`

### Changes
- When a maker display reaches zero and hidden reserve remains, replenish `min(peak display, hidden reserve)`, reduce the reserve, and move the order to the tail.
- Emit no extra event.

### Tests
- AC2, AC4, and AC16.

### Verification
- `e4_st1_iceberg`.

## R7 - Partial display fill (Sub-Task: ST2)

### Files
- `src/pooled_order_book.cpp`

### Changes
- A partial display fill reduces visible remaining quantity and leaves the queue place and the hidden reserve unchanged.

### Tests
- AC3.

### Verification
- `e4_st1_iceberg`.

## R8 - Display-only queries (Sub-Task: ST2)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Keep `remaining` as the visible display so `depth`, `best_bid`, `best_ask`, `find_order`, and `level_at` show the display quantity only.

### Tests
- AC1 through AC4 check depth and `find_order`.

### Verification
- `e4_st1_iceberg`.

## R9 - Cancel the full remainder (Sub-Task: ST3)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Cancel reports visible display plus hidden reserve and removes the order.

### Tests
- AC5.

### Verification
- `e4_st1_iceberg`.

## R10 - Time in force (Sub-Task: ST3)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Apply the existing `IOC`, `FOK`, and `PostOnly` rules to the iceberg total quantity.
- Rest a reserve only for a `GTC` remainder.

### Tests
- AC9, AC10, and AC11.

### Verification
- `e4_st1_iceberg`.

## R11 - Price window and capacity (Sub-Task: ST1)

### Files
- `src/pooled_order_book.cpp`

### Changes
- After the existing iceberg rejects, apply `PriceOutsideWindow` and `CapacityExhausted` with the existing pooled-book checks, using the total quantity to decide whether a remainder would rest.

### Tests
- AC14. Capacity uses the existing free-slot checks.

### Verification
- `e4_st1_iceberg`.

## R12 - Sequence (Sub-Task: ST1)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Increment the sequence on every `add_iceberg` call, including a reject.
- Do not increment the sequence for replenishment.

### Tests
- AC1 and AC6.

### Verification
- `e4_st1_iceberg`.

## R13 - Modify stays out of S1 (Sub-Task: ST3)

### Files
- None

### Changes
- Do not change `modify`.

### Tests
- AC15 checks that a normal add still rests its full quantity. `modify` source stays the existing function.

### Verification
- Inspect `modify` and run an existing pooled modify test.

## R14 - OrderBook unchanged (Sub-Task: ST3)

### Files
- None

### Changes
- Do not edit `include/lob/order_book.hpp` or `src/order_book.cpp`.

### Tests
- AC15.

### Verification
- Compare those two files with the pre-S1 copies and run `st2_rest`.

## R15 - Existing commands unchanged (Sub-Task: ST3)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Leave `add`, `cancel`, and `modify` behavior for non-iceberg orders unchanged.
- Do not add `add_iceberg` to the Epic 3 pipeline.

### Tests
- AC15 and `st2_rest`.

### Verification
- `st2_rest` and inspection of the pipeline sources.

## R16 - Worked trace (Sub-Task: ST2)

### Files
- `tests/e4_st1_iceberg.cpp`

### Changes
- Encode the accepted trace: display `4`, total `10`, price `100`, replenishment, partial fill, and cancel of remainder `2`.

### Tests
- AC1 through AC5.

### Verification
- `e4_st1_iceberg`.

## Build
- Add `tests/e4_st1_iceberg.cpp` as executable `e4_st1_iceberg` and ctest `e4_st1`.
- Patch `CMakeLists.txt` in place in the worktree and in the open folder.

## Final Verification
- Rebuild the open-folder Debug build with `LOB_SANITIZE=OFF`.
- Run `./build/e4_st1_iceberg`.
- Run `ctest --test-dir build -R e4_st1`.
- Run `./build/st2_rest`.
- Confirm `OrderBook` sources are unchanged.

# Implementation Plan: E4-S2 Stop and Stop-Limit

## Scope
- Specification: `specify/limit_order_book_advanced_spec.md`
- Sub-Tasks: `specify/limit_order_book_advanced_subtasks.md`
- Approved text: R1–R28 and AC1–AC28
- This plan covers S2 ST4 and ST5. S1 stays implemented.

## R17 - Stop entry (Sub-Task: ST4)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`

### Changes
- Add `add_stop` and `add_stop_limit`.
- Store an armed stop off the visible book and accept its id.

### Tests
- `tests/e4_st2_stop.cpp`

### Verification
- Build and run `e4_st2_stop`.

## R18 - Armed stop stays hidden (Sub-Task: ST4)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Do not rest an armed stop.
- `find_order` stays empty for an armed stop.
- Depth stays the visible resting quantity.

### Tests
- AC17.

### Verification
- `e4_st2_stop`.

## R19 - Trigger direction (Sub-Task: ST5)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Trigger a buy stop when a trade price is at or above the stop price.
- Trigger a sell stop when a trade price is at or below the stop price.

### Tests
- AC18, AC19, and AC25.

### Verification
- `e4_st2_stop`.

## R20 - Trigger order (Sub-Task: ST5)

### Files
- `src/pooled_order_book.cpp`

### Changes
- After a command produces trades, release qualifying armed stops in arrival order.
- Remove a stop from the armed set before it enters.
- A trade from a triggered stop can trigger a later armed stop.

### Tests
- AC19.

### Verification
- `e4_st2_stop`.

## R21 - Triggered stop (Sub-Task: ST5)

### Files
- `src/pooled_order_book.cpp`

### Changes
- A triggered stop matches any opposite price, best first, and does not rest.
- Cancel any unfilled quantity.

### Tests
- AC19 and AC20.

### Verification
- `e4_st2_stop`.

## R22 - Triggered stop-limit (Sub-Task: ST5)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Enter a triggered stop-limit at its limit price with the supplied time in force.
- A `GTC` remainder rests as a normal limit order.

### Tests
- AC21.

### Verification
- `e4_st2_stop`.

## R23 - Empty opposite side (Sub-Task: ST5)

### Files
- `src/pooled_order_book.cpp`

### Changes
- If a triggered stop finds no opposite quantity, cancel the unfilled quantity and do not rest.

### Tests
- AC20.

### Verification
- `e4_st2_stop`.

## R24 - Cancel an armed stop (Sub-Task: ST5)

### Files
- `src/pooled_order_book.cpp`

### Changes
- `cancel` removes an armed stop and emits `Cancelled` for its full quantity.

### Tests
- AC22.

### Verification
- `e4_st2_stop`.

## R25 - Stop rejects (Sub-Task: ST4)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Reject quantity `0` with `InvalidQuantity`.
- Reject a non-positive stop price or limit price with `InvalidPrice`.
- Reject a duplicate id with `DuplicateOrderId`.
- Reject a full accepted-id table with `CapacityExhausted`.
- Reject a stop-limit price outside the window with `PriceOutsideWindow`.

### Tests
- AC23 and AC24.

### Verification
- `e4_st2_stop`.

## R26 - Stop sequence (Sub-Task: ST4)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Consume one sequence on each stop entry call.
- Give each triggered entry the next book sequence.
- Keep the caller result sequence as the caller command sequence.

### Tests
- AC28.

### Verification
- `e4_st2_stop`.

## R27 - S2 boundary (Sub-Task: ST5)

### Files
- None for `OrderBook`.

### Changes
- Do not edit `OrderBook`.
- Keep S1 iceberg behavior.

### Tests
- AC26 and AC27.
- Re-run `e4_st1_iceberg`.

### Verification
- `e4_st1_iceberg` and an empty `OrderBook` diff.

## R28 - S2 worked trace (Sub-Task: ST5)

### Files
- `tests/e4_st2_stop.cpp`

### Changes
- Encode the accepted trace through the trigger of buy stop `#2`.

### Tests
- AC17, AC18, and AC19.

### Verification
- `e4_st2_stop`.

## Build
- Add `tests/e4_st2_stop.cpp` as `e4_st2_stop` and ctest `e4_st2`.
- Patch both `CMakeLists.txt` files in place.

## Final Verification
- Rebuild the open-folder Debug build.
- Run `./build/e4_st2_stop`, `./build/e4_st1_iceberg`, and `./build/st2_rest`.

# Implementation Plan: E4-S3 Self-Trade Prevention

## Scope
- Specification: `specify/limit_order_book_advanced_spec.md`
- Sub-Tasks: `specify/limit_order_book_advanced_subtasks.md`
- Approved text: R1–R41 and AC1–AC40
- This plan covers S3 ST6 and ST7. S1 and S2 stay implemented.

## R29 - Participant overloads (Sub-Task: ST6)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`

### Changes
- Keep the current `add`, `add_iceberg`, `add_stop`, and `add_stop_limit` signatures.
- Add overloads that also take `participant_id`.
- Existing signatures enter with no participant id.

### Tests
- `tests/e4_st3_stp.cpp`

### Verification
- Build and run `e4_st3_stp`.

## R30 - Participant id type (Sub-Task: ST6)

### Files
- `include/lob/pooled_order_book.hpp`

### Changes
- Use `uint64_t` for the participant id.

### Tests
- AC29.

### Verification
- `e4_st3_stp`.

## R31 - Missing participant id (Sub-Task: ST6)

### Files
- `src/pooled_order_book.cpp`

### Changes
- An order with no participant id matches without a self-trade cancel.

### Tests
- AC31.

### Verification
- `e4_st3_stp`.

## R32 - Same participant cancels the resting order (Sub-Task: ST6)

### Files
- `src/pooled_order_book.cpp`

### Changes
- In `match`, if both orders have the same participant id, cancel the resting order in full and continue.
- Do not reject the incoming order for that self-trade.

### Tests
- AC30.

### Verification
- `e4_st3_stp`.

## R33 - Different participants still match (Sub-Task: ST6)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Different participant ids match as before.

### Tests
- AC30 and AC32.

### Verification
- `e4_st3_stp`.

## R34 - Iceberg self-trade cancel (Sub-Task: ST7)

### Files
- `src/pooled_order_book.cpp`

### Changes
- A self-trade cancel of a resting iceberg reports display plus hidden reserve and removes the order.

### Tests
- AC33.

### Verification
- `e4_st3_stp`.

## R35 - Triggered stop uses the same rule (Sub-Task: ST7)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Store the participant id on an armed stop.
- Copy it onto the triggered order before matching.

### Tests
- AC34.

### Verification
- `e4_st3_stp`.

## R36 - FOK excludes same-participant quantity (Sub-Task: ST7)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Count FOK liquidity without same-participant resting quantity.
- A FOK reject leaves the book unchanged.

### Tests
- AC35.

### Verification
- `e4_st3_stp`.

## R37 - PostOnly rejects a same-participant cross (Sub-Task: ST7)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Keep the existing PostOnly cross reject, including a same-participant cross.

### Tests
- AC36.

### Verification
- `e4_st3_stp`.

## R38 - Self-trade sequence (Sub-Task: ST6)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Emit the self-trade cancel on the incoming command.
- Do not consume an extra sequence.

### Tests
- AC37.

### Verification
- `e4_st3_stp`.

## R39 - Modify uses the same rule (Sub-Task: ST7)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Keep the participant id on a resting order so `modify` matching uses the same self-trade rule.

### Tests
- AC38.

### Verification
- `e4_st3_stp`.

## R40 - S3 boundary (Sub-Task: ST7)

### Files
- None for `OrderBook`.

### Changes
- Do not edit `OrderBook`.
- Keep S1 and S2 behavior except for the self-trade rule.

### Tests
- AC39 and AC40.
- Re-run `e4_st1_iceberg` and `e4_st2_stop`.

### Verification
- Those suites and an empty `OrderBook` diff.

## R41 - S3 worked trace (Sub-Task: ST6)

### Files
- `tests/e4_st3_stp.cpp`

### Changes
- Encode the accepted trace: cancel participant `7` sell `#1`, trade with participant `8` sell `#2`, rest buy remainder `1`.

### Tests
- AC29, AC30, and AC37.

### Verification
- `e4_st3_stp`.

## Build
- Add `tests/e4_st3_stp.cpp` as `e4_st3_stp` and ctest `e4_st3`.
- Patch both `CMakeLists.txt` files in place.

## Final Verification
- Rebuild the open-folder Debug build.
- Run `./build/e4_st3_stp`, `./build/e4_st2_stop`, `./build/e4_st1_iceberg`, and `./build/st2_rest`.

# Implementation Plan: E4-S4 Auction Uncrossing

## Scope
- Specification: `specify/limit_order_book_advanced_spec.md`
- Sub-Tasks: `specify/limit_order_book_advanced_subtasks.md`
- Approved text: R1–R56 and AC1–AC54
- This plan covers S4 ST8 and ST9. S1, S2, and S3 stay implemented.

## R42 - Auction entry (Sub-Task: ST8)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `include/lob/types.hpp`

### Changes
- Add nested `AuctionKind` with `Opening` and `Closing`.
- Add `start_auction(kind, reference_price)` and `uncross()`, each returning the existing `CommandResult`.
- Keep both calls synchronous. Do not change the Epic 3 pipeline.
- Store whether an auction is open, the auction kind, and the caller reference price on the book.
- A successful `start_auction` returns the sequence and no `Rejected` event. The `Rejected` event for a start or uncross call uses order id `0`, because those calls have no order id.
- Append `AuctionAlreadyOpen` and `NoAuctionOpen` to `RejectReason`.

### Tests
- `tests/e4_st4_auction.cpp` calls `start_auction(Opening, 100)` and checks sequence `1` and that the result is not rejected.

### Verification
- Build and run `e4_st4_auction`.

## R43 - Auction rest (Sub-Task: ST8)

### Files
- `src/pooled_order_book.cpp`

### Changes
- While an auction is open, an accepted `GTC` add or `GTC` iceberg rests its full accepted quantity and does not match.
- A resting iceberg during the auction keeps display `min(peak display, total)` and hidden reserve for the rest.
- Existing quantity, price, duplicate-id, window, and capacity rejects still apply. A `GTC` auction entry always needs a resting slot.
- `add_stop` and `add_stop_limit` may still arm during an auction. They do not rest on the visible book.
- Modify during an open auction does not match. The amended order rests at the new price even if that price would cross, because the auction book may stay crossed until uncross. This is an implementation detail; S4 acceptance criteria do not name modify.

### Tests
- AC42.

### Verification
- `e4_st4_auction`.

## R44 - Uncross price (Sub-Task: ST9)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Candidate prices are the prices in the constructed window.
- At a candidate price, buy quantity is the display plus hidden reserve of resting buys whose limit is at or above that price. Sell quantity is the display plus hidden reserve of resting sells whose limit is at or below that price. Executable quantity is the smaller of those two totals.
- Choose the price with the maximum executable quantity. A tie uses the price closest to the stored reference price, then the higher price.
- Opening and closing auctions use this same rule.

### Tests
- AC43 and AC52.

### Verification
- `e4_st4_auction`.

## R45 - Uncross trades (Sub-Task: ST9)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Allocate at the chosen uncross price. Eligible buys are taken best price first, then queue order. Eligible sells are taken best price first, then queue order.
- Print each trade at the uncross price. The sell is the maker and the buy is the taker.
- If the current buy and sell share a participant id, skip that pair and continue with the next eligible opposite order. Do not cancel either order for self-trade prevention during the uncross.
- An order with no participant id can trade with an order that has one.

### Tests
- AC43.

### Verification
- `e4_st4_auction`.

## R46 - Unmatched remainder (Sub-Task: ST9)

### Files
- `src/pooled_order_book.cpp`

### Changes
- After allocation, unmatched quantity stays resting. An iceberg remainder is rewritten as display `min(peak display, leftover)` and hidden reserve for the rest.
- Close the auction and resume continuous trading.

### Tests
- AC44.

### Verification
- `e4_st4_auction`.

## R47 - Empty uncross (Sub-Task: ST9)

### Files
- `src/pooled_order_book.cpp`

### Changes
- If no candidate price has executable quantity, print no trade, leave orders resting, close the auction, and resume continuous trading.

### Tests
- AC45.

### Verification
- `e4_st4_auction`.

## R48 - Auction rejects (Sub-Task: ST8)

### Files
- `src/pooled_order_book.cpp`

### Changes
- `start_auction` with a non-positive reference price returns `InvalidPrice` and does not open an auction.
- `start_auction` while an auction is open returns `AuctionAlreadyOpen` and leaves the book in the open auction.
- `uncross` when no auction is open returns `NoAuctionOpen` and leaves the book unchanged.
- Each of those rejects consumes a sequence number.

### Tests
- AC46, AC47, and AC48.

### Verification
- `e4_st4_auction`.

## R49 - Auction time in force (Sub-Task: ST8)

### Files
- `src/pooled_order_book.cpp`

### Changes
- While an auction is open, `add` and `add_iceberg` accept only `GTC`. `IOC`, `FOK`, and `PostOnly` return `InvalidTimeInForce` and leave the book unchanged.
- Apply that check after the existing quantity, price, duplicate-id, and invalid time-in-force checks, and before the continuous `FOK` and `PostOnly` checks.

### Tests
- AC49.

### Verification
- `e4_st4_auction`.

## R50 - Iceberg uncross quantity (Sub-Task: ST9)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Uncross quantity for an iceberg is display plus hidden reserve.

### Tests
- AC50.

### Verification
- `e4_st4_auction`.

## R51 - Stops during auction (Sub-Task: ST9)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Do not call `release_armed_stops` for uncross trades.
- After continuous trading resumes, a later continuous trade can trigger an armed stop under the existing S2 rule.

### Tests
- AC51. After the uncross, cancel of the armed stop emits `Cancelled`.

### Verification
- `e4_st4_auction`.

## R52 - Auction sequence (Sub-Task: ST8)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Each `start_auction` or `uncross` call consumes one sequence number, including a reject.

### Tests
- AC41, AC46, AC47, and AC48.

### Verification
- `e4_st4_auction`.

## R53 - Closing auction (Sub-Task: ST9)

### Files
- `src/pooled_order_book.cpp`

### Changes
- `start_auction(Closing, reference_price)` uses the same rest and uncross rules as an opening auction.

### Tests
- AC52.

### Verification
- `e4_st4_auction`.

## R54 - S4 boundary (Sub-Task: ST9)

### Files
- None for `OrderBook`.

### Changes
- Do not edit `OrderBook`.
- Keep S1, S2, and S3 behavior while no auction is open.
- Routing and risk limits stay out of S4.

### Tests
- AC54.
- Re-run `e4_st1_iceberg`, `e4_st2_stop`, and `e4_st3_stp`.

### Verification
- Those suites and an empty `OrderBook` diff.

## R55 - Cancel during auction (Sub-Task: ST8)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Keep the existing cancel path while an auction is open. Cancel of a resting order removes it and reports display plus hidden reserve.

### Tests
- AC53.

### Verification
- `e4_st4_auction`.

## R56 - S4 worked trace (Sub-Task: ST9)

### Files
- `tests/e4_st4_auction.cpp`

### Changes
- Encode the accepted trace on `create(8, 8, 90, 110, Direct)`: opening auction at reference `100`, buy `#1` at `102` for `10`, sell `#2` at `99` for `6`, sell `#3` at `101` for `6`, then uncross quantity `10` at price `101`.
- Expected allocation: sell `#2` fills `6`, sell `#3` fills `4`, buy `#1` fills `10`, sell `#3` remainder `2`.

### Tests
- AC41, AC42, AC43, and AC44.

### Verification
- `e4_st4_auction`.

## Build
- Add `tests/e4_st4_auction.cpp` as `e4_st4_auction` and ctest `e4_st4`.
- Patch both `CMakeLists.txt` files in place.

## Final Verification
- Rebuild the open-folder Debug build.
- Run `./build/e4_st4_auction`, `./build/e4_st3_stp`, `./build/e4_st2_stop`, `./build/e4_st1_iceberg`, and `./build/st2_rest`.

# Implementation Plan: E4-S5 Multi-Instrument Routing

## Scope
- Specification: `specify/limit_order_book_advanced_spec.md`
- Sub-Tasks: `specify/limit_order_book_advanced_subtasks.md`
- Approved text: R1–R68 and AC1–AC66
- This plan covers S5 ST10 and ST11. S1 through S4 stay implemented.

## R57 - Router create (Sub-Task: ST10)

### Files
- `include/lob/instrument_router.hpp`
- `src/instrument_router.cpp`

### Changes
- Add `InstrumentRouter::create` taking instrument ids and the shared `PooledOrderBook` create parameters.
- A successful create returns a router with one book per instrument id.
- Keep the router synchronous. Do not change the Epic 3 pipeline.

### Tests
- `tests/e4_st5_router.cpp` creates a router with instruments `1` and `2`.

### Verification
- Build and run `e4_st5_router`.

## R58 - Instrument id (Sub-Task: ST10)

### Files
- `include/lob/instrument_router.hpp`

### Changes
- Use `uint64_t` for the instrument id on create, commands, and queries.

### Tests
- AC55.

### Verification
- `e4_st5_router`.

## R59 - Known instrument (Sub-Task: ST11)

### Files
- `src/instrument_router.cpp`

### Changes
- Forward a known-instrument command to that book and return that book's `CommandResult`.

### Tests
- AC56 and AC58.

### Verification
- `e4_st5_router`.

## R60 - No cross-instrument match (Sub-Task: ST11)

### Files
- `src/instrument_router.cpp`

### Changes
- Keep each book independent. Do not match an order on one instrument against another instrument.

### Tests
- AC57.

### Verification
- `e4_st5_router`.

## R61 - Unknown instrument (Sub-Task: ST10)

### Files
- `include/lob/types.hpp`
- `src/instrument_router.cpp`

### Changes
- Append `UnknownInstrument` to `RejectReason`.
- A command for an unknown instrument returns sequence `0` and `Rejected` with `UnknownInstrument`.
- Leave every book unchanged. Do not advance any book sequence.

### Tests
- AC59.

### Verification
- `e4_st5_router`.

## R62 - Routed commands (Sub-Task: ST11)

### Files
- `include/lob/instrument_router.hpp`
- `src/instrument_router.cpp`

### Changes
- Route `add`, `add_iceberg`, `add_stop`, `add_stop_limit`, `cancel`, `modify`, `start_auction`, and `uncross`, each with a leading instrument id.
- Route the participant overloads of the entry commands.

### Tests
- AC63 and AC64.

### Verification
- `e4_st5_router`.

## R63 - Routed queries (Sub-Task: ST10)

### Files
- `include/lob/instrument_router.hpp`
- `src/instrument_router.cpp`

### Changes
- Each existing book query takes a leading instrument id and reads only that book.
- An unknown instrument returns the empty query result: no quote, empty depth, empty `find_order`, zero counts, and an empty `level_at`.

### Tests
- AC61.

### Verification
- `e4_st5_router`.

## R64 - Order ids stay per book (Sub-Task: ST11)

### Files
- `src/instrument_router.cpp`

### Changes
- Do not share order-id tables across books.

### Tests
- AC60.

### Verification
- `e4_st5_router`.

## R65 - Create rejects (Sub-Task: ST10)

### Files
- `src/instrument_router.cpp`

### Changes
- Return no router when the instrument list is empty or contains a duplicate id.
- Return no router when `PooledOrderBook::create` fails for the shared parameters.

### Tests
- AC62.

### Verification
- `e4_st5_router`.

## R66 - Shared book parameters (Sub-Task: ST10)

### Files
- `src/instrument_router.cpp`

### Changes
- Create every book with the same resting maximum, accepted-id maximum, price window, and ladder kind.

### Tests
- AC55.

### Verification
- `e4_st5_router`.

## R67 - S5 boundary (Sub-Task: ST11)

### Files
- None for `OrderBook`.

### Changes
- Do not edit `OrderBook`.
- Keep S1 through S4 behavior on each instrument book.
- Risk limits stay out of S5.

### Tests
- AC65 and AC66.
- Re-run `e4_st1_iceberg`, `e4_st2_stop`, `e4_st3_stp`, and `e4_st4_auction`.

### Verification
- Those suites and an empty `OrderBook` diff.

## R68 - S5 worked trace (Sub-Task: ST11)

### Files
- `tests/e4_st5_router.cpp`

### Changes
- Encode the accepted trace: instruments `1` and `2`, sell `#1` on instrument `1`, buy `#2` on instrument `2` does not trade, buy `#3` on instrument `1` trades, instrument `9` is `UnknownInstrument`.

### Tests
- AC55, AC56, AC57, AC58, and AC59.

### Verification
- `e4_st5_router`.

## Build
- Add `src/instrument_router.cpp` to `lob`.
- Add `tests/e4_st5_router.cpp` as `e4_st5_router` and ctest `e4_st5`.
- Patch both `CMakeLists.txt` files in place.

## Final Verification
- Rebuild the open-folder Debug build.
- Run `./build/e4_st5_router`, `./build/e4_st4_auction`, `./build/e4_st3_stp`, `./build/e4_st2_stop`, `./build/e4_st1_iceberg`, and `./build/st2_rest`.

# Implementation Plan: E4-S6 Pre-Trade Risk Limits

## Scope
- Specification: `specify/limit_order_book_advanced_spec.md`
- Sub-Tasks: `specify/limit_order_book_advanced_subtasks.md`
- Approved text: R1–R84 and AC1–AC81
- This plan covers S6 ST12 and ST13. S1 through S5 stay implemented.

## R69 - Risk setter (Sub-Task: ST12)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`

### Changes
- Add `set_risk_limits(max_quantity, max_notional, price_collar)` returning `CommandResult`.
- Keep the current create signatures.
- Store the three limits on the book. A successful setter consumes one sequence and does not reject.

### Tests
- AC67.

### Verification
- `e4_st6_risk`.

## R70 - Limit types (Sub-Task: ST12)

### Files
- `include/lob/pooled_order_book.hpp`

### Changes
- Store maximum quantity, maximum notional, and the collar as unsigned integers.
- Treat the collar as an absolute tick distance from the last trade price.

### Tests
- AC67 and AC71.

### Verification
- `e4_st6_risk`.

## R71 - Zero disables a check (Sub-Task: ST12)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Skip a check whose limit is `0`.
- A new book starts with all three limits at `0`.

### Tests
- AC68.

### Verification
- `e4_st6_risk`.

## R72 - Checked commands (Sub-Task: ST13)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Risk-check `add`, `add_iceberg` using total quantity, `add_stop`, `add_stop_limit`, and `modify`, including participant overloads.
- Do not risk-check cancel, `start_auction`, or `uncross`.

### Tests
- AC74, AC75, and AC77.

### Verification
- `e4_st6_risk`.

## R73 - Quantity check (Sub-Task: ST12)

### Files
- `include/lob/types.hpp`
- `src/pooled_order_book.cpp`

### Changes
- Append `MaxQuantityExceeded`.
- Reject when the limit is not `0` and the checked quantity is greater than the maximum.

### Tests
- AC69.

### Verification
- `e4_st6_risk`.

## R74 - Notional check (Sub-Task: ST12)

### Files
- `include/lob/types.hpp`
- `src/pooled_order_book.cpp`

### Changes
- Append `MaxNotionalExceeded`.
- Notional is the checked price times the checked quantity.
- A stop uses the stop price. A stop-limit uses the limit price. Modify uses the new price and new quantity.
- Reject on overflow or when the product exceeds the maximum notional.

### Tests
- AC70.

### Verification
- `e4_st6_risk`.

## R75 - Collar check (Sub-Task: ST12)

### Files
- `include/lob/types.hpp`
- `src/pooled_order_book.cpp`

### Changes
- Append `PriceOutsideCollar`.
- Record the last trade price whenever a trade prints, including an uncross trade.
- Skip the collar when the limit is `0` or no trade has printed.
- Reject a checked price outside last trade plus or minus the collar.

### Tests
- AC71 and AC72.

### Verification
- `e4_st6_risk`.

## R76 - Check order (Sub-Task: ST12)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Run risk checks after `InvalidQuantity`, `InvalidPrice`, `DuplicateOrderId`, and `InvalidTimeInForce`.
- Keep the existing FOK and PostOnly checks where they are, then run quantity, notional, and collar, then window and capacity.
- On modify, run risk checks after `UnknownOrderId` and before `PriceOutsideWindow`.

### Tests
- AC73.

### Verification
- `e4_st6_risk`.

## R77 - Reject leaves the book unchanged (Sub-Task: ST12)

### Files
- `src/pooled_order_book.cpp`

### Changes
- A risk reject does not change resting orders, armed stops, auction state, or the last trade price.

### Tests
- AC69, AC70, and AC71.

### Verification
- `e4_st6_risk`.

## R78 - Sequence (Sub-Task: ST12)

### Files
- `src/pooled_order_book.cpp`

### Changes
- `set_risk_limits` consumes one sequence.
- A risk reject consumes one sequence.

### Tests
- AC67.

### Verification
- `e4_st6_risk`.

## R79 - Modify reject (Sub-Task: ST13)

### Files
- `src/pooled_order_book.cpp`

### Changes
- A modify risk reject leaves the resting order at its previous price and quantity.

### Tests
- AC74.

### Verification
- `e4_st6_risk`.

## R80 - Triggered stop recheck (Sub-Task: ST13)

### Files
- `src/pooled_order_book.cpp`

### Changes
- After a stop or stop-limit triggers, risk-check the triggered entry again.
- A failed recheck emits `Rejected` and does not rest or match the triggered order.
- The trigger trade itself still prints.

### Tests
- AC76.

### Verification
- `e4_st6_risk`.

## R81 - Auction (Sub-Task: ST13)

### Files
- `src/pooled_order_book.cpp`

### Changes
- Allow `set_risk_limits` while an auction is open.
- Risk-check a GTC order entered during an auction.

### Tests
- AC77.

### Verification
- `e4_st6_risk`.

## R82 - Router setter (Sub-Task: ST13)

### Files
- `include/lob/instrument_router.hpp`
- `src/instrument_router.cpp`

### Changes
- Add `set_risk_limits` with a leading instrument id and forward it to that book.
- An unknown instrument returns sequence `0` and `UnknownInstrument`.

### Tests
- AC78.

### Verification
- `e4_st6_risk`.

## R83 - S6 boundary (Sub-Task: ST13)

### Files
- None for `OrderBook`.

### Changes
- Do not edit `OrderBook`.
- Keep S1 through S5 behavior when every limit is `0`.

### Tests
- AC79 and AC80.
- Re-run `e4_st1_iceberg`, `e4_st2_stop`, `e4_st3_stp`, `e4_st4_auction`, and `e4_st5_router`.

### Verification
- Those suites and an empty `OrderBook` diff.

## R84 - S6 worked trace (Sub-Task: ST13)

### Files
- `tests/e4_st6_risk.cpp`

### Changes
- Encode the accepted trace: `set_risk_limits(5, 1000, 2)`, sell `#1` rests, buy `#2` trades at `100`, buy `#3` is `MaxQuantityExceeded`, buy `#4` at `103` is `PriceOutsideCollar`, buy `#5` at `101` for `4` rests.

### Tests
- AC69, AC71, AC72, and AC81.

### Verification
- `e4_st6_risk`.

## Build
- Add `tests/e4_st6_risk.cpp` as `e4_st6_risk` and ctest `e4_st6`.
- Patch both `CMakeLists.txt` files in place.

## Final Verification
- Rebuild the open-folder Debug build.
- Run `./build/e4_st6_risk`, `./build/e4_st5_router`, `./build/e4_st4_auction`, `./build/e4_st3_stp`, `./build/e4_st2_stop`, `./build/e4_st1_iceberg`, and `./build/st2_rest`.

## Scope
- Specification: `specify/limit_order_book_advanced_spec.md`
- Sub-Tasks: `specify/limit_order_book_advanced_subtasks.md`
- Approved text: R1–R99 and AC1–AC95
- Story: S7. R1–R84 stay the previously planned paths. S7 adds tests only.

## R85 - Kept suites and combined suite (Sub-Task: ST14)

### Files
- `tests/e4_st7_suite.cpp`
- `CMakeLists.txt`

### Changes
- Keep `e4_st1_iceberg` through `e4_st6_risk`.
- Add `tests/e4_st7_suite.cpp` as executable `e4_st7_suite` and ctest `e4_st7`.
- The combined suite contains one crafted case for each of the six capabilities.

### Tests
- AC82.

### Verification
- Confirm the six earlier executables still build, and `ctest -R e4_st7` runs `e4_st7_suite`.

## R86 - Iceberg case (Sub-Task: ST14)

### Files
- `tests/e4_st7_suite.cpp`

### Changes
- Repeat the S1 worked trace on `create(4, 5, 90, 110, Direct)`: display `4` and total `10` at `100`, replenish after each full display fill, leave a partial fill at display `2`, and cancel remainder `2`.

### Tests
- AC83.

### Verification
- `e4_st7_suite`.

## R87 - Stop case (Sub-Task: ST14)

### Files
- `tests/e4_st7_suite.cpp`

### Changes
- Repeat the S2 worked trace on `create(4, 6, 90, 110, Direct)`: sell `#1` at `101` for `5`, arm buy stop `#2` at `101` for `2`, buy `#3` at `100` leaves the stop armed, and buy `#4` at `101` for `1` trades at `101` and triggers the stop. The stop matches `2` and does not rest. Sell `#1` remains `2`.

### Tests
- AC84.

### Verification
- `e4_st7_suite`.

## R88 - Self-trade case (Sub-Task: ST14)

### Files
- `tests/e4_st7_suite.cpp`

### Changes
- Repeat the S3 worked trace on `create(4, 8, 90, 110, Direct)`: participant `7` cancels resting `#1` for `5`, trades `3` with `#2`, and rests remainder `1` at `100`.

### Tests
- AC85.

### Verification
- `e4_st7_suite`.

## R89 - Auction case (Sub-Task: ST14)

### Files
- `tests/e4_st7_suite.cpp`

### Changes
- Repeat the S4 worked trace on `create(8, 8, 90, 110, Direct)`: opening auction at reference `100`, the three orders rest on entry, and `uncross` trades quantity `10` at price `101`.

### Tests
- AC86.

### Verification
- `e4_st7_suite`.

## R90 - Routing case (Sub-Task: ST14)

### Files
- `tests/e4_st7_suite.cpp`

### Changes
- Repeat the S5 worked trace on instruments `1` and `2` with shared `create(8, 8, 90, 110, Direct)`. The buy on instrument `2` does not trade. The buy on instrument `1` trades. Instrument `9` returns `UnknownInstrument` with sequence `0`.

### Tests
- AC87.

### Verification
- `e4_st7_suite`.

## R91 - Risk case (Sub-Task: ST14)

### Files
- `tests/e4_st7_suite.cpp`

### Changes
- Repeat the S6 worked trace: `set_risk_limits(5, 1000, 2)`, sell `#1` rests, buy `#2` trades at `100`, buy `#3` is `MaxQuantityExceeded`, buy `#4` at `103` is `PriceOutsideCollar`, and buy `#5` at `101` for `4` rests.

### Tests
- AC88.

### Verification
- `e4_st7_suite`.

## R92 - Debug build (Sub-Task: ST15)

### Files
- `CMakeLists.txt`

### Changes
- No product change. The open-folder Debug build uses `LOB_SANITIZE=OFF`.

### Tests
- AC89.

### Verification
- Rebuild the open-folder Debug tree and run `e4_st1` through `e4_st7`.

## R93 - Sanitizer build (Sub-Task: ST15)

### Files
- `CMakeLists.txt`

### Changes
- No product change. The open-folder sanitizer build uses `LOB_SANITIZE=ON` and the existing AddressSanitizer and UndefinedBehaviorSanitizer flags.

### Tests
- AC90.

### Verification
- Rebuild the open-folder `build-san/` tree and run `e4_st1` through `e4_st7`. A sanitizer report fails the run.

## R94 - Earlier Epic 4 tests stay (Sub-Task: ST14)

### Files
- `tests/e4_st1_iceberg.cpp`
- `tests/e4_st2_stop.cpp`
- `tests/e4_st3_stp.cpp`
- `tests/e4_st4_auction.cpp`
- `tests/e4_st5_router.cpp`
- `tests/e4_st6_risk.cpp`

### Changes
- Do not weaken those suites. Re-run them after S7.

### Tests
- AC91.

### Verification
- The six earlier Epic 4 binaries pass on both builds.

## R95 - No new product behavior (Sub-Task: ST14)

### Files
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `include/lob/instrument_router.hpp`
- `src/instrument_router.cpp`

### Changes
- Do not change product sources for S7.

### Tests
- AC91.

### Verification
- Product sources are unchanged by S7. Earlier suites still pass.

## R96 - OrderBook stays unchanged (Sub-Task: ST15)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`

### Changes
- Do not edit `OrderBook`.

### Tests
- AC92.

### Verification
- `git diff -- include/lob/order_book.hpp src/order_book.cpp` is empty.

## R97 - No benchmark (Sub-Task: ST15)

### Files
- `CMakeLists.txt`

### Changes
- Add no benchmark target.

### Tests
- AC93.

### Verification
- `CMakeLists.txt` has no benchmark target.

## R98 - Earlier unverified records stay (Sub-Task: ST15)

### Files
- `verify/limit_order_book_advanced_verification.md`
- `verify/limit_order_book_itch_verification.md`
- `verify/limit_order_book_verification.md`

### Changes
- Do not mark E3-S1 R9 and AC7, or Epic 1 S5, as `PASS`.

### Tests
- AC94.

### Verification
- Those records stay `UNVERIFIED` after the S7 verify.

## R99 - S7 worked trace (Sub-Task: ST15)

### Files
- `tests/e4_st7_suite.cpp`

### Changes
- The Debug build runs the six combined-suite cases and the earlier Epic 4 suites. The sanitizer build runs the same tests.

### Tests
- AC95.

### Verification
- Debug and sanitizer runs of `e4_st1` through `e4_st7`.

## Build
- Patch both `CMakeLists.txt` files in place. Add `e4_st7_suite` and ctest `e4_st7`.
- Configure and compile only in the open project folder. Do not create `build/` in the session worktree.

## Final Verification
- Debug: `LOB_SANITIZE=OFF`, rebuild, run `./build/e4_st7_suite` and `e4_st1` through `e4_st6`.
- Sanitizer: `LOB_SANITIZE=ON`, rebuild `build-san/`, run the same Epic 4 tests, and confirm no sanitizer report.
- Confirm `OrderBook` sources are unchanged.
