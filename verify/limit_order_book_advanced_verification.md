# Verification: E4-S1 Iceberg and Reserve, E4-S2 Stop and Stop-Limit, E4-S3 Self-Trade Prevention, E4-S4 Auction Uncrossing, E4-S5 Multi-Instrument Routing, E4-S6 Pre-Trade Risk Limits, and E4-S7 Tests

## Date
27 Dec 2026 for E4-S1. 28 Dec 2026 for E4-S2 and E4-S3. 29 Dec 2026 for E4-S4 and E4-S5. 31 Dec 2026 for E4-S6 and E4-S7.

## Build
Open-folder Debug rebuild used `LOB_SANITIZE=OFF`, C++20, and `-Wall -Wextra -Wpedantic -Wshadow -Werror`, with no `-fsanitize`.

## Commands
- E4-S1 on 27 Dec 2026: `./build/e4_st1_iceberg` passed 12 tests. `ctest --test-dir build -R e4_st1` passed 1 of 1. `./build/st2_rest` passed 5 tests. `./build/e2_st4_modify` passed 6 tests. Capacity probe printed `CAPACITY_OK seq 2`.
- E4-S2 on 28 Dec 2026: open-folder Debug rebuild used `LOB_SANITIZE=OFF`, `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, and no `-fsanitize`. `./build/e4_st2_stop` passed 8 tests. `ctest --test-dir build -R e4_st2` passed 1 of 1. `./build/e4_st1_iceberg` passed 12 tests. `ctest --test-dir build -R e4_st1` passed 1 of 1. `./build/st2_rest` passed 5 tests. The S2 probe printed `PROBE_OK`.
- E4-S3 on 28 Dec 2026: open-folder Debug rebuild used `LOB_SANITIZE=OFF`, `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, and no `-fsanitize`. `./build/e4_st3_stp` passed 8 tests. `ctest --test-dir build -R e4_st3` passed 1 of 1. `./build/e4_st2_stop` passed 8 tests. `./build/e4_st1_iceberg` passed 12 tests. `./build/st2_rest` passed 5 tests. The S3 probe printed `PROBE_OK`.
- E4-S4 on 29 Dec 2026: open-folder Debug rebuild used `LOB_SANITIZE=OFF`, `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, and no `-fsanitize`. `./build/e4_st4_auction` passed 11 tests. `ctest --test-dir build -R e4_st4` passed 1 of 1. `./build/e4_st3_stp` passed 8 tests. `./build/e4_st2_stop` passed 8 tests. `./build/e4_st1_iceberg` passed 12 tests. `./build/st2_rest` passed 5 tests.
- E4-S5 on 29 Dec 2026: open-folder Debug rebuild used `LOB_SANITIZE=OFF`, `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, and no `-fsanitize`. `./build/e4_st5_router` passed 6 tests. `ctest --test-dir build -R e4_st5` passed 1 of 1. `./build/e4_st4_auction` passed 11 tests. `./build/e4_st3_stp` passed 8 tests. `./build/e4_st2_stop` passed 8 tests. `./build/e4_st1_iceberg` passed 12 tests. `./build/st2_rest` passed 5 tests. The S5 probe printed `PROBE_OK`. `git diff -- include/lob/order_book.hpp src/order_book.cpp` was empty.
- E4-S6 on 31 Dec 2026: open-folder Debug rebuild used `LOB_SANITIZE=OFF`, `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, and no `-fsanitize`. `./build/e4_st6_risk` passed 10 tests. `ctest --test-dir build -R e4_st6` passed 1 of 1. `./build/e4_st5_router` passed 6 tests. `./build/e4_st4_auction` passed 11 tests. `./build/e4_st3_stp` passed 8 tests. `./build/e4_st2_stop` passed 8 tests. `./build/e4_st1_iceberg` passed 12 tests. `./build/st2_rest` passed 5 tests. The first S6 probe failed one overflow check because quantity ran before notional. The corrected probe printed `PROBE_OK`. `git diff -- include/lob/order_book.hpp src/order_book.cpp` was empty.
- E4-S7 on 31 Dec 2026: open-folder Debug rebuild used `LOB_SANITIZE=OFF`, `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, and no `-fsanitize`. `./build/e4_st7_suite` passed 6 tests. `./build/e4_st6_risk` passed 10 tests. `./build/e4_st5_router` passed 6 tests. `./build/e4_st4_auction` passed 11 tests. `./build/e4_st3_stp` passed 8 tests. `./build/e4_st2_stop` passed 8 tests. `./build/e4_st1_iceberg` passed 12 tests. `ctest --test-dir build -R 'e4_st[1-7]'` passed 7 of 7. The open-folder sanitizer rebuild used `LOB_SANITIZE=ON` and `-fsanitize=address,undefined -fno-sanitize-recover=undefined`. `./build-san/e4_st7_suite` passed 6 tests. The sanitizer binaries for `e4_st1` through `e4_st6` passed with the same counts. `ctest --test-dir build-san -R 'e4_st[1-7]'` passed 7 of 7. No sanitizer report was printed. `git diff -- include/lob/order_book.hpp src/order_book.cpp` was empty.

## R1 - Iceberg entry (Sub-Task: ST1)
Status: PASS

### Implementation
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `add_iceberg` returns `CommandResult`.

### Evidence
- `E4St1Iceberg.Ac1RestingIcebergShowsDisplayOnly` passed. Sequence `1` and `Accepted`.

### Acceptance Criteria
- AC1: PASS

## R2 - Iceberg quantity rejects (Sub-Task: ST1)
Status: PASS

### Evidence
- AC6, AC7, and AC8 each returned `InvalidQuantity` and left the book empty.

### Acceptance Criteria
- AC6: PASS
- AC7: PASS
- AC8: PASS

## R3 - Existing add rejects (Sub-Task: ST1)
Status: PASS

### Evidence
- AC13 returned `InvalidPrice`, `DuplicateOrderId`, and `InvalidTimeInForce`.

### Acceptance Criteria
- AC13: PASS

## R4 - Full quantity can match (Sub-Task: ST2)
Status: PASS

### Evidence
- AC12 filled a buy iceberg of total `6` against a resting sell of `6`.
- AC2 filled the display quantity `4`.

### Acceptance Criteria
- AC2: PASS
- AC12: PASS

## R5 - GTC remainder rests the display (Sub-Task: ST1)
Status: PASS

### Evidence
- AC1 ask depth and `find_order` remaining were `4` after total `10`.

### Acceptance Criteria
- AC1: PASS

## R6 - Display replenishment (Sub-Task: ST2)
Status: PASS

### Evidence
- AC2 and AC4 restored the display after a full display fill.
- AC16 observed no `Modified` event on the AC2 command.

### Acceptance Criteria
- AC2: PASS
- AC4: PASS
- AC16: PASS

## R7 - Partial display fill (Sub-Task: ST2)
Status: PASS

### Evidence
- AC3 left display `2` and depth `2`.

### Acceptance Criteria
- AC3: PASS

## R8 - Display-only queries (Sub-Task: ST2)
Status: PASS

### Evidence
- AC1 through AC4 checked depth and `find_order` against the display quantity.

### Acceptance Criteria
- AC1: PASS
- AC2: PASS
- AC3: PASS
- AC4: PASS

## R9 - Cancel the full remainder (Sub-Task: ST3)
Status: PASS

### Evidence
- AC5 cancel reported quantity `2` and left no resting order.

### Acceptance Criteria
- AC5: PASS

## R10 - Time in force (Sub-Task: ST3)
Status: PASS

### Evidence
- AC9 `PostOnlyWouldCross`.
- AC10 `FokInsufficientLiquidity`, then a total-`3` FOK fill.
- AC11 IOC iceberg did not rest and ended with `Cancelled`.

### Acceptance Criteria
- AC9: PASS
- AC10: PASS
- AC11: PASS

## R11 - Price window and capacity (Sub-Task: ST1)
Status: PASS

### Evidence
- AC14 returned `PriceOutsideWindow` for price `89`.
- Capacity probe: `create(1, 2, 90, 110, Direct)`, resting iceberg `#1`, then buy iceberg at `99` returned `CapacityExhausted` at sequence `2` and left one resting order.

### Acceptance Criteria
- AC14: PASS

## R12 - Sequence (Sub-Task: ST1)
Status: PASS

### Evidence
- AC1 sequence `1`.
- AC6 reject sequence `1`.
- AC5 cancel sequence `5` after four adds, so replenishment consumed no sequence.

### Acceptance Criteria
- AC1: PASS
- AC6: PASS

## R13 - Modify stays out of S1 (Sub-Task: ST3)
Status: PASS

### Evidence
- `modify` in `src/pooled_order_book.cpp` does not mention `hidden` or `iceberg`.
- `./build/e2_st4_modify` passed 6 tests.

### Acceptance Criteria
- AC15: PASS

## R14 - OrderBook unchanged (Sub-Task: ST3)
Status: PASS

### Evidence
- `git diff` of `include/lob/order_book.hpp` and `src/order_book.cpp` was empty.
- AC15 normal add rested quantity `7` on both books.
- `./build/st2_rest` passed 5 tests.

### Acceptance Criteria
- AC15: PASS

## R15 - Existing commands unchanged (Sub-Task: ST3)
Status: PASS

### Evidence
- `./build/st2_rest` passed 5 tests.
- `git diff` of the Epic 3 pipeline sources was empty.
- AC15 normal add rested the full quantity.

### Acceptance Criteria
- AC15: PASS

## R16 - Worked trace (Sub-Task: ST2)
Status: PASS

### Evidence
- `E4St1Iceberg.Ac2ThroughAc5AndAc16WorkedTrace` passed the display-`4` total-`10` trace.

### Acceptance Criteria
- AC1: PASS
- AC2: PASS
- AC3: PASS
- AC4: PASS
- AC5: PASS


## R17 - Stop entry (Sub-Task: ST4)
Status: PASS

### Implementation
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `add_stop` and `add_stop_limit` return `CommandResult`.

### Evidence
- `E4St2Stop.Ac17ThroughAc19AndAc28WorkedTrace` accepted buy stop `#2`.
- `E4St2Stop.Ac21StopLimitRestsGtcRemainder` accepted sell stop-limit `#2`.

### Acceptance Criteria
- AC17: PASS

## R18 - Armed stop stays hidden (Sub-Task: ST4)
Status: PASS

### Evidence
- AC17 ask depth stayed `5` and `find_order(2)` was empty after the stop was accepted.

### Acceptance Criteria
- AC17: PASS

## R19 - Trigger direction (Sub-Task: ST5)
Status: PASS

### Evidence
- AC18 buy at `100` left sell `#1` at quantity `5`.
- AC19 buy at `101` triggered the buy stop and left sell `#1` at quantity `2`.
- AC25 trade at `105` left buy `#1` at quantity `2`. A later trade at `100` triggered the sell stop and left no resting order.

### Acceptance Criteria
- AC18: PASS
- AC19: PASS
- AC25: PASS

## R20 - Trigger order (Sub-Task: ST5)
Status: PASS

### Evidence
- AC19 triggered stop `#2` after the trade at `101`.
- Probe armed buy stops `#2` then `#3`. The trigger command traded taker `#2` before taker `#3`. Cancel of `#2` then returned `UnknownOrderId`.

### Acceptance Criteria
- AC19: PASS

## R21 - Triggered stop (Sub-Task: ST5)
Status: PASS

### Evidence
- AC19 stop `#2` matched `2` and did not rest.
- AC20 cancelled unfilled quantity `2` and left no resting order.
- Probe buy stop matched an ask at `105` after a trigger trade at `101`.
- Probe sell stop matched a bid at `95` after a trigger trade at `100`.

### Acceptance Criteria
- AC19: PASS
- AC20: PASS

## R22 - Triggered stop-limit (Sub-Task: ST5)
Status: PASS

### Evidence
- AC21 rested sell stop-limit `#2` at price `100` with remaining quantity `3`.

### Acceptance Criteria
- AC21: PASS

## R23 - Empty opposite side (Sub-Task: ST5)
Status: PASS

### Evidence
- AC20 triggered buy stop `#2` after the only sell was filled, cancelled quantity `2`, and did not rest.

### Acceptance Criteria
- AC20: PASS

## R24 - Cancel an armed stop (Sub-Task: ST5)
Status: PASS

### Evidence
- AC22 cancel of armed stop `#2` emitted `Cancelled` quantity `2` and left sell `#1` at quantity `5`.

### Acceptance Criteria
- AC22: PASS

## R25 - Stop rejects (Sub-Task: ST4)
Status: PASS

### Evidence
- AC23 `add_stop` quantity `0` returned `InvalidQuantity` at sequence `1`. The same id was later accepted and stayed hidden.
- AC24 `add_stop` stop price `0` returned `InvalidPrice`. The same id was later accepted and stayed hidden.
- `StopLimitRejectsAndDuplicateId` returned `InvalidQuantity` for stop-limit quantity `0`, `InvalidPrice` for limit price `0`, and `DuplicateOrderId` for a repeated stop id and a repeated stop-limit id.

### Acceptance Criteria
- AC23: PASS
- AC24: PASS

## R26 - Stop sequence (Sub-Task: ST4)
Status: PASS

### Evidence
- AC28 `add_stop` used sequence `2`.
- AC23 reject used sequence `1`, and the later accept used sequence `2`.
- Probe worked-trace trigger command kept caller sequence `4`. The next add used sequence `6`, so the triggered entry used sequence `5`. `add_stop_limit` used sequence `7`.

### Acceptance Criteria
- AC28: PASS

## R27 - S2 boundary (Sub-Task: ST5)
Status: PASS

### Evidence
- `./build/e4_st1_iceberg` passed 12 tests.
- `git diff` of `include/lob/order_book.hpp` and `src/order_book.cpp` was empty.
- `include/lob/order_book.hpp` has no `add_stop` method.
- `PooledOrderBook` has no self-trade, auction, or risk method.

### Acceptance Criteria
- AC26: PASS
- AC27: PASS

## R28 - S2 worked trace (Sub-Task: ST5)
Status: PASS

### Evidence
- `E4St2Stop.Ac17ThroughAc19AndAc28WorkedTrace` rested sell `#1` at `101` for `5`, armed buy stop `#2`, left the stop armed after buy `#3` at `100`, then buy `#4` at `101` triggered the stop and left sell `#1` at quantity `2`.

### Acceptance Criteria
- AC17: PASS
- AC18: PASS
- AC19: PASS


## R29 - Participant overloads (Sub-Task: ST6)
Status: PASS

### Implementation
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- Existing entry signatures stay. Overloads take `participant_id`.

### Evidence
- AC29 accepted `add` with participant `7`.
- AC33 accepted `add_iceberg` with participant `7`.
- AC34 accepted `add_stop` with participant `7`.
- Probe accepted `add_stop_limit` with participant `7` at sequence `1`, and `find_order(1)` was empty.

### Acceptance Criteria
- AC29: PASS

## R30 - Participant id type (Sub-Task: ST6)
Status: PASS

### Evidence
- The overloads take `std::uint64_t`. AC29 used participant `7`.

### Acceptance Criteria
- AC29: PASS

## R31 - Missing participant id (Sub-Task: ST6)
Status: PASS

### Evidence
- AC31 traded a buy entered through the earlier `add` signature with a resting sell that had participant `7`.

### Acceptance Criteria
- AC31: PASS

## R32 - Same participant cancels the resting order (Sub-Task: ST6)
Status: PASS

### Evidence
- AC30 cancelled sell `#1` for quantity `5` and did not reject buy `#3`.

### Acceptance Criteria
- AC30: PASS

## R33 - Different participants still match (Sub-Task: ST6)
Status: PASS

### Evidence
- AC30 traded `3` with sell `#2`, participant `8`.
- AC32 traded a buy with participant `8` against a sell with participant `7`.

### Acceptance Criteria
- AC30: PASS
- AC32: PASS

## R34 - Iceberg self-trade cancel (Sub-Task: ST7)
Status: PASS

### Evidence
- AC33 cancelled the iceberg for quantity `10`, printed no trade, and left `find_order(1)` empty.

### Acceptance Criteria
- AC33: PASS

## R35 - Triggered stop uses the same rule (Sub-Task: ST7)
Status: PASS

### Evidence
- AC34 cancelled remaining buy `#1` for quantity `1` after the trigger trade. The triggered stop did not trade with `#1`.

### Acceptance Criteria
- AC34: PASS

## R36 - FOK excludes same-participant quantity (Sub-Task: ST7)
Status: PASS

### Evidence
- AC35 returned `FokInsufficientLiquidity` and left sell `#1` at quantity `5`.

### Acceptance Criteria
- AC35: PASS

## R37 - PostOnly rejects a same-participant cross (Sub-Task: ST7)
Status: PASS

### Evidence
- AC36 returned `PostOnlyWouldCross` and left sell `#1` at quantity `2`.

### Acceptance Criteria
- AC36: PASS

## R38 - Self-trade sequence (Sub-Task: ST6)
Status: PASS

### Evidence
- AC37 buy `#3` used sequence `3`. The next add used sequence `4`.

### Acceptance Criteria
- AC37: PASS

## R39 - Modify uses the same rule (Sub-Task: ST7)
Status: PASS

### Evidence
- AC38 modify of sell `#2` to `100` cancelled buy `#1`. Sell `#2` rested at `100` with remaining quantity `1`.

### Acceptance Criteria
- AC38: PASS

## R40 - S3 boundary (Sub-Task: ST7)
Status: PASS

### Evidence
- `./build/e4_st1_iceberg` passed 12 tests.
- `./build/e4_st2_stop` passed 8 tests.
- `git diff` of `include/lob/order_book.hpp` and `src/order_book.cpp` was empty.
- `include/lob/order_book.hpp` has no participant overload.

### Acceptance Criteria
- AC39: PASS
- AC40: PASS

## R41 - S3 worked trace (Sub-Task: ST6)
Status: PASS

### Evidence
- AC29 and AC30 rested sell `#1` participant `7` and sell `#2` participant `8`, then buy `#3` participant `7` cancelled `#1` for `5`, traded `3` with `#2`, and rested remainder `1` at `100`.

### Acceptance Criteria
- AC29: PASS
- AC30: PASS

## R42 - Auction entry (Sub-Task: ST8)
Status: PASS

### Implementation
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `start_auction` and `uncross` return `CommandResult`.

### Evidence
- `E4St4Auction.Ac41ThroughAc44WorkedTrace` passed. `start_auction(Opening, 100)` returned sequence `1` and was not rejected.

### Acceptance Criteria
- AC41: PASS

## R43 - Auction rest (Sub-Task: ST8)
Status: PASS

### Evidence
- After the opening auction, buy `#1` at `102` for `10`, sell `#2` at `99` for `6`, and sell `#3` at `101` for `6` rested. No trade printed. Buy depth showed `#1`. Ask depth showed `#2` and `#3`.

### Acceptance Criteria
- AC42: PASS

## R44 - Uncross price (Sub-Task: ST9)
Status: PASS

### Evidence
- The worked-trace uncross printed trades at price `101` for total quantity `10`. Prices `101` and `102` both have executable quantity `10`; `101` is closer to reference `100`.

### Acceptance Criteria
- AC43: PASS

## R45 - Uncross trades (Sub-Task: ST9)
Status: PASS

### Evidence
- AC43 trades printed at `101` for quantity `10`.
- `E4St4Auction.SameParticipantPairIsSkipped` skipped buy `#1` participant `7` against sell `#2` participant `7`, traded `4` with sell `#3` participant `8` at `100`, and left sell `#2` resting at quantity `4`.

### Acceptance Criteria
- AC43: PASS

## R46 - Unmatched remainder (Sub-Task: ST9)
Status: PASS

### Evidence
- After the worked uncross, sell `#3` remained at quantity `2` and price `101`. A later continuous buy at `101` for `2` traded that remainder.

### Acceptance Criteria
- AC44: PASS

## R47 - Empty uncross (Sub-Task: ST9)
Status: PASS

### Evidence
- Buy at `100` and sell at `101` uncrossed with no trade and stayed resting. A later continuous buy at `101` traded the resting sell.

### Acceptance Criteria
- AC45: PASS

## R48 - Auction rejects (Sub-Task: ST8)
Status: PASS

### Evidence
- A second `start_auction` returned `AuctionAlreadyOpen` and the book stayed in the open auction.
- `uncross` with no open auction returned `NoAuctionOpen` and left the resting buy unchanged.
- `start_auction(Opening, 0)` returned `InvalidPrice`. A later `uncross` returned `NoAuctionOpen`.

### Acceptance Criteria
- AC46: PASS
- AC47: PASS
- AC48: PASS

## R49 - Auction time in force (Sub-Task: ST8)
Status: PASS

### Evidence
- While an auction was open, `IOC`, `FOK`, and `PostOnly` adds returned `InvalidTimeInForce`. The resting sell stayed at quantity `2`.

### Acceptance Criteria
- AC49: PASS

## R50 - Iceberg uncross quantity (Sub-Task: ST9)
Status: PASS

### Evidence
- A resting sell iceberg with display `4` and total `10` showed remaining quantity `4`. The uncross traded quantity `10` at `100`. Both orders were gone.

### Acceptance Criteria
- AC50: PASS

## R51 - Stops during auction (Sub-Task: ST9)
Status: PASS

### Evidence
- Buy stop `#4` at stop price `101` stayed armed after the worked uncross printed at `101`. Cancel of `#4` emitted `Cancelled` for quantity `1`.

### Acceptance Criteria
- AC51: PASS

## R52 - Auction sequence (Sub-Task: ST8)
Status: PASS

### Evidence
- AC41 `start_auction` was sequence `1`. The worked-trace `uncross` was sequence `5`. AC46 second start was sequence `2`. AC47 `uncross` was sequence `2`. AC48 invalid start was sequence `1`.

### Acceptance Criteria
- AC41: PASS

## R53 - Closing auction (Sub-Task: ST9)
Status: PASS

### Evidence
- A closing auction with the AC42 orders uncrossed at `101` for quantity `10`.

### Acceptance Criteria
- AC52: PASS

## R54 - S4 boundary (Sub-Task: ST9)
Status: PASS

### Evidence
- `./build/e4_st1_iceberg` passed 12 tests.
- `./build/e4_st2_stop` passed 8 tests.
- `./build/e4_st3_stp` passed 8 tests.
- `git diff` of `include/lob/order_book.hpp` and `src/order_book.cpp` was empty.
- `include/lob/order_book.hpp` and `src/order_book.cpp` have no `start_auction` or `uncross`.

### Acceptance Criteria
- AC54: PASS

## R55 - Cancel during auction (Sub-Task: ST8)
Status: PASS

### Evidence
- While an auction was open, cancel of resting buy `#1` emitted `Cancelled` for quantity `10`. `find_order(1)` was empty.

### Acceptance Criteria
- AC53: PASS

## R56 - S4 worked trace (Sub-Task: ST9)
Status: PASS

### Evidence
- AC41 through AC43 ran the accepted trace on `create(8, 8, 90, 110, Direct)` and uncrossed quantity `10` at price `101`.

### Acceptance Criteria
- AC41: PASS
- AC42: PASS
- AC43: PASS

## R57 - Router create (Sub-Task: ST10)
Status: PASS

### Implementation
- `include/lob/instrument_router.hpp`
- `src/instrument_router.cpp`
- `InstrumentRouter::create` takes instrument ids and the shared `PooledOrderBook` create parameters.

### Evidence
- `E4St5Router.Ac55ThroughAc59WorkedTrace` created a router with instruments `1` and `2` and shared `create(8, 8, 90, 110, Direct)`.

### Acceptance Criteria
- AC55: PASS

## R58 - Instrument id (Sub-Task: ST10)
Status: PASS

### Implementation
- Instrument ids on create, commands, and queries are `uint64_t`.

### Evidence
- AC55 used instrument ids `1` and `2`. AC59 used instrument id `9`.

### Acceptance Criteria
- AC55: PASS

## R59 - Known instrument (Sub-Task: ST11)
Status: PASS

### Implementation
- A known-instrument command is forwarded to that book and returns that book's `CommandResult`.

### Evidence
- AC56 accepted sell `#1` on instrument `1`. AC58 traded buy `#3` with that sell on instrument `1`.

### Acceptance Criteria
- AC56: PASS
- AC58: PASS

## R60 - No cross-instrument match (Sub-Task: ST11)
Status: PASS

### Implementation
- Each book matches only its own orders.

### Evidence
- AC57 buy `#2` on instrument `2` rested and printed no trade. Instrument `1` sell `#1` remained at quantity `5`.

### Acceptance Criteria
- AC57: PASS

## R61 - Unknown instrument (Sub-Task: ST10)
Status: PASS

### Implementation
- `UnknownInstrument` is appended to `RejectReason`.
- An unknown-instrument command returns sequence `0` and leaves every book unchanged.

### Evidence
- AC59 command for instrument `9` returned sequence `0` and `UnknownInstrument`. Instrument `1` stayed empty and instrument `2` kept one resting order.
- The S5 probe returned sequence `0` for an unknown add and an unknown cancel, and a later known add on instrument `1` used sequence `2` after that book's sequence-`1` window reject.

### Acceptance Criteria
- AC59: PASS

## R62 - Routed commands (Sub-Task: ST11)
Status: PASS

### Implementation
- The router routes `add`, `add_iceberg`, `add_stop`, `add_stop_limit`, `cancel`, `modify`, `start_auction`, and `uncross`, plus the participant overloads.

### Evidence
- AC63 cancelled `#1` on instrument `1` and left instrument `2` sell `#1` resting.
- AC64 opened an auction on instrument `1` only. A GTC buy on instrument `2` still matched continuously.
- The S5 probe accepted routed iceberg, stop, stop-limit, and participant overloads, modified a resting order on instrument `1`, and uncrossed an auction on instrument `1`.

### Acceptance Criteria
- AC63: PASS
- AC64: PASS

## R63 - Routed queries (Sub-Task: ST10)
Status: PASS

### Implementation
- Each book query takes a leading instrument id.
- An unknown instrument returns the empty query result.

### Evidence
- AC61 `find_order(1, 1)` returned price `100` and `find_order(2, 1)` returned price `101`.
- `E4St5Router.UnknownQueryIsEmpty` returned empty `find_order`, empty depth, and zero resting count for instrument `9`.
- The S5 probe read `best_ask`, `best_bid`, `spread`, level counts, and `level_at` on instrument `1`, and returned the empty query result for instrument `9`.

### Acceptance Criteria
- AC61: PASS

## R64 - Order ids stay per book (Sub-Task: ST11)
Status: PASS

### Implementation
- Each book keeps its own order-id table.

### Evidence
- AC60 sell `#1` at `100` on instrument `1` and sell `#1` at `101` on instrument `2` both rested.

### Acceptance Criteria
- AC60: PASS

## R65 - Create rejects (Sub-Task: ST10)
Status: PASS

### Implementation
- Create returns no router for an empty list, a duplicate id, or shared parameters that cannot create a `PooledOrderBook`.

### Evidence
- AC62 empty create and instruments `1` and `1` both returned no router.
- The S5 probe returned no router for `max_resting` `0` and for window `110` through `90`.

### Acceptance Criteria
- AC62: PASS

## R66 - Shared book parameters (Sub-Task: ST10)
Status: PASS

### Implementation
- Every book is created with the same resting maximum, accepted-id maximum, price window, and ladder kind.

### Evidence
- AC55 used one shared `create(8, 8, 90, 110, Direct)`.
- The S5 probe rejected price `89` with `PriceOutsideWindow` on both instrument `1` and instrument `2`.

### Acceptance Criteria
- AC55: PASS

## R67 - S5 boundary (Sub-Task: ST11)
Status: PASS

### Implementation
- S5 did not edit `OrderBook`.
- S1 through S4 behavior stayed on each instrument book.

### Evidence
- AC65: `./build/e4_st1_iceberg` passed 12 tests, `./build/e4_st2_stop` passed 8 tests, `./build/e4_st3_stp` passed 8 tests, and `./build/e4_st4_auction` passed 11 tests.
- AC66: `git diff -- include/lob/order_book.hpp src/order_book.cpp` was empty.

### Acceptance Criteria
- AC65: PASS
- AC66: PASS

## R68 - S5 worked trace (Sub-Task: ST11)
Status: PASS

### Evidence
- AC55 through AC59 ran the accepted trace: sell `#1` rested on instrument `1`, buy `#2` rested on instrument `2` without trading, buy `#3` traded on instrument `1`, and instrument `9` returned `UnknownInstrument`.

### Acceptance Criteria
- AC55: PASS
- AC56: PASS
- AC57: PASS
- AC58: PASS
- AC59: PASS

## R69 - Risk setter (Sub-Task: ST12)
Status: PASS

### Implementation
- `include/lob/pooled_order_book.hpp`
- `src/pooled_order_book.cpp`
- `set_risk_limits` stores the three limits and returns `CommandResult`.

### Evidence
- `E4St6Risk.Ac67SetterStoresLimits` returned sequence `1` with no reject, then accepted buy `#1` at `100` for `5`.

### Acceptance Criteria
- AC67: PASS

## R70 - Limit types (Sub-Task: ST12)
Status: PASS

### Evidence
- AC67 stored maximum quantity `5`, maximum notional `1000`, and collar `2`.
- AC71 rejected price `103` after a trade at `100` with collar `2`.

### Acceptance Criteria
- AC67: PASS
- AC71: PASS

## R71 - Zero disables a check (Sub-Task: ST12)
Status: PASS

### Evidence
- AC68 accepted quantity `6` on a new book and again after `set_risk_limits(0, 0, 0)`.

### Acceptance Criteria
- AC68: PASS

## R72 - Checked commands (Sub-Task: ST13)
Status: PASS

### Evidence
- AC74 modify of quantity `6` returned `MaxQuantityExceeded`.
- AC75 iceberg total `6` returned `MaxQuantityExceeded`.
- AC77 auction GTC buy of quantity `6` returned `MaxQuantityExceeded`.
- The S6 probe rejected a participant add of quantity `6` with `MaxQuantityExceeded`, and cancel of a resting order still succeeded while limits were set.

### Acceptance Criteria
- AC74: PASS
- AC75: PASS
- AC77: PASS

## R73 - Quantity check (Sub-Task: ST12)
Status: PASS

### Evidence
- AC69 buy `#3` at `100` for `6` returned `MaxQuantityExceeded` and left the book empty.

### Acceptance Criteria
- AC69: PASS

## R74 - Notional check (Sub-Task: ST12)
Status: PASS

### Evidence
- AC70 buy at `100` for `6` after `set_risk_limits(20, 500, 0)` returned `MaxNotionalExceeded`.
- The S6 probe rejected `add_stop` quantity `6` at stop price `100` and `add_stop_limit` quantity `6` at limit price `100` with `MaxNotionalExceeded`.
- The corrected probe rejected quantity `uint64` max at price `100` with `MaxNotionalExceeded` when the quantity check was off.

### Acceptance Criteria
- AC70: PASS

## R75 - Collar check (Sub-Task: ST12)
Status: PASS

### Evidence
- AC72 sell `#1` at `100` for `3` was accepted before any trade.
- AC71 buy `#4` at `103` for `4` returned `PriceOutsideCollar` after the trade at `100`.
- The S6 probe rejected `add_stop` at stop price `103` with `PriceOutsideCollar` after a trade at `100`.

### Acceptance Criteria
- AC71: PASS
- AC72: PASS

## R76 - Check order (Sub-Task: ST12)
Status: PASS

### Evidence
- AC73 `add` with quantity `0` returned `InvalidQuantity`, not `MaxQuantityExceeded`.

### Acceptance Criteria
- AC73: PASS

## R77 - Reject leaves the book unchanged (Sub-Task: ST12)
Status: PASS

### Evidence
- AC69, AC70, and AC71 left the book with no resting orders after the reject.

### Acceptance Criteria
- AC69: PASS
- AC70: PASS
- AC71: PASS

## R78 - Sequence (Sub-Task: ST12)
Status: PASS

### Evidence
- AC67 `set_risk_limits` returned sequence `1`.
- The S6 probe returned sequence `4` for the quantity reject after sequences `1`, `2`, and `3`, and sequence `5` for the next risk reject.

### Acceptance Criteria
- AC67: PASS

## R79 - Modify reject (Sub-Task: ST13)
Status: PASS

### Evidence
- AC74 modify reject left `find_order(1)` at quantity `2` and price `100`.

### Acceptance Criteria
- AC74: PASS

## R80 - Triggered stop recheck (Sub-Task: ST13)
Status: PASS

### Evidence
- AC76 printed the trigger trade, then rejected the triggered stop with `MaxQuantityExceeded`. `find_order(1)` was empty.
- The S6 probe repeated that recheck for a triggered stop-limit.

### Acceptance Criteria
- AC76: PASS

## R81 - Auction (Sub-Task: ST13)
Status: PASS

### Evidence
- AC77 set limits while the auction was open and rejected the GTC buy of quantity `6`.

### Acceptance Criteria
- AC77: PASS

## R82 - Router setter (Sub-Task: ST13)
Status: PASS

### Evidence
- AC78 rejected quantity `6` on instrument `1`, accepted quantity `6` on instrument `2`, and returned sequence `0` plus `UnknownInstrument` for instrument `9`.

### Acceptance Criteria
- AC78: PASS

## R83 - S6 boundary (Sub-Task: ST13)
Status: PASS

### Evidence
- AC79: S1 through S5 suites passed: iceberg 12, stop 8, self-trade 8, auction 11, router 6.
- AC80: `git diff -- include/lob/order_book.hpp src/order_book.cpp` was empty.
- AC68 showed a new book still accepts quantity `6` while limits are `0`.

### Acceptance Criteria
- AC79: PASS
- AC80: PASS

## R84 - S6 worked trace (Sub-Task: ST13)
Status: PASS

### Evidence
- AC69, AC71, AC72, and AC81 ran the accepted trace and rested buy `#5` at `101` for `4`.

### Acceptance Criteria
- AC69: PASS
- AC71: PASS
- AC72: PASS
- AC81: PASS

## R85 - Kept suites and combined suite (Sub-Task: ST14)
Status: PASS

### Implementation
- `tests/e4_st7_suite.cpp`
- `CMakeLists.txt`
- Executables `e4_st1_iceberg` through `e4_st6_risk` remain. `e4_st7_suite` and ctest `e4_st7` were added.

### Evidence
- Debug and sanitizer ctest `e4_st1` through `e4_st7` each passed 7 of 7.
- `./build/e4_st7_suite` passed 6 tests.

### Acceptance Criteria
- AC82: PASS

## R86 - Iceberg case (Sub-Task: ST14)
Status: PASS

### Evidence
- `E4St7Suite.Ac83IcebergWorkedTrace` passed on the Debug build and the sanitizer build. Display rest, replenishment, partial fill, and cancel remainder `2` were observed.

### Acceptance Criteria
- AC83: PASS

## R87 - Stop case (Sub-Task: ST14)
Status: PASS

### Evidence
- `E4St7Suite.Ac84StopWorkedTrace` passed on both builds. The stop stayed armed after the buy at `100`. The trade at `101` triggered the stop, which matched `2` and did not rest. Sell `#1` remained `2`.

### Acceptance Criteria
- AC84: PASS

## R88 - Self-trade case (Sub-Task: ST14)
Status: PASS

### Evidence
- `E4St7Suite.Ac85SelfTradeWorkedTrace` passed on both builds. Participant `7` cancelled `#1` for `5`, traded `3` with `#2`, and rested remainder `1` at `100`.

### Acceptance Criteria
- AC85: PASS

## R89 - Auction case (Sub-Task: ST14)
Status: PASS

### Evidence
- `E4St7Suite.Ac86AuctionWorkedTrace` passed on both builds. The three orders rested on entry, and `uncross` traded quantity `10` at price `101`.

### Acceptance Criteria
- AC86: PASS

## R90 - Routing case (Sub-Task: ST14)
Status: PASS

### Evidence
- `E4St7Suite.Ac87RoutingWorkedTrace` passed on both builds. The buy on instrument `2` did not trade with the sell on instrument `1`. Instrument `9` returned sequence `0` and `UnknownInstrument`.

### Acceptance Criteria
- AC87: PASS

## R91 - Risk case (Sub-Task: ST14)
Status: PASS

### Evidence
- `E4St7Suite.Ac88RiskWorkedTrace` passed on both builds. Quantity `6` returned `MaxQuantityExceeded`, price `103` returned `PriceOutsideCollar`, and buy `#5` at `101` for `4` rested.

### Acceptance Criteria
- AC88: PASS

## R92 - Debug build (Sub-Task: ST15)
Status: PASS

### Evidence
- Debug `e4_st7_suite` flags were `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror` with no `-fsanitize`. `LOB_SANITIZE=OFF`.
- Debug binaries and ctest `e4_st1` through `e4_st7` passed.

### Acceptance Criteria
- AC89: PASS

## R93 - Sanitizer build (Sub-Task: ST15)
Status: PASS

### Evidence
- Sanitizer `e4_st7_suite` flags included `-fsanitize=address,undefined -fno-sanitize-recover=undefined`. `LOB_SANITIZE=ON`.
- Sanitizer binaries and ctest `e4_st1` through `e4_st7` passed. No `AddressSanitizer` or `runtime error` report was printed.

### Acceptance Criteria
- AC90: PASS

## R94 - Earlier Epic 4 tests stay (Sub-Task: ST14)
Status: PASS

### Evidence
- Debug and sanitizer runs passed `e4_st1` 12, `e4_st2` 8, `e4_st3` 8, `e4_st4` 11, `e4_st5` 6, and `e4_st6` 10. Those suites were not weakened.

### Acceptance Criteria
- AC91: PASS

## R95 - No new product behavior (Sub-Task: ST14)
Status: PASS

### Evidence
- S7 added `tests/e4_st7_suite.cpp` and the CMake target only. `include/lob/pooled_order_book.hpp`, `src/pooled_order_book.cpp`, `include/lob/instrument_router.hpp`, and `src/instrument_router.cpp` were not edited for S7.
- The earlier Epic 4 suites still passed.

### Acceptance Criteria
- AC91: PASS

## R96 - OrderBook stays unchanged (Sub-Task: ST15)
Status: PASS

### Evidence
- `git diff -- include/lob/order_book.hpp src/order_book.cpp` was empty.
- The open-folder `OrderBook` header and source matched the session copies.

### Acceptance Criteria
- AC92: PASS

## R97 - No benchmark (Sub-Task: ST15)
Status: PASS

### Evidence
- `CMakeLists.txt` contains no benchmark target.

### Acceptance Criteria
- AC93: PASS

## R98 - Earlier unverified records stay (Sub-Task: ST15)
Status: PASS

### Evidence
- `verify/limit_order_book_itch_verification.md` still records E3-S1 R9 and AC7 as `UNVERIFIED`, and its final status stays `UNVERIFIED`.
- `verify/limit_order_book_verification.md` final status stays `UNVERIFIED` for Epic 1 S5.

### Acceptance Criteria
- AC94: PASS

## R99 - S7 worked trace (Sub-Task: ST15)
Status: PASS

### Evidence
- The Debug build ran the six combined-suite cases and the earlier Epic 4 suites.
- The sanitizer build ran the same tests and printed no sanitizer report.
- `OrderBook` stayed unchanged.

### Acceptance Criteria
- AC95: PASS


# Final Status
PASS

## Issues
- None for E4-S1, E4-S2, E4-S3, E4-S4, E4-S5, E4-S6, or E4-S7.
- E3-S1 R9 and AC7 stay UNVERIFIED.
- Epic 1 S5 stays UNVERIFIED.

## Traceability
- R1 -> ST1 -> plan -> `add_iceberg` -> AC1 -> PASS
- R2 -> ST1 -> plan -> quantity rejects -> AC6, AC7, AC8 -> PASS
- R3 -> ST1 -> plan -> existing rejects -> AC13 -> PASS
- R4 -> ST2 -> plan -> full match -> AC2, AC12 -> PASS
- R5 -> ST1 -> plan -> display rest -> AC1 -> PASS
- R6 -> ST2 -> plan -> replenish -> AC2, AC4, AC16 -> PASS
- R7 -> ST2 -> plan -> partial fill -> AC3 -> PASS
- R8 -> ST2 -> plan -> display queries -> AC1–AC4 -> PASS
- R9 -> ST3 -> plan -> cancel -> AC5 -> PASS
- R10 -> ST3 -> plan -> time in force -> AC9, AC10, AC11 -> PASS
- R11 -> ST1 -> plan -> window and capacity -> AC14 and capacity probe -> PASS
- R12 -> ST1 -> plan -> sequence -> AC1, AC6 -> PASS
- R13 -> ST3 -> plan -> modify unchanged -> AC15 -> PASS
- R14 -> ST3 -> plan -> OrderBook unchanged -> AC15 -> PASS
- R15 -> ST3 -> plan -> existing commands -> AC15 -> PASS
- R16 -> ST2 -> plan -> worked trace -> AC1–AC5 -> PASS
- R17 -> ST4 -> plan -> `add_stop` and `add_stop_limit` -> AC17 -> PASS
- R18 -> ST4 -> plan -> hidden armed stop -> AC17 -> PASS
- R19 -> ST5 -> plan -> trigger direction -> AC18, AC19, AC25 -> PASS
- R20 -> ST5 -> plan -> arrival order -> AC19 and probe -> PASS
- R21 -> ST5 -> plan -> triggered stop -> AC19, AC20 and probe -> PASS
- R22 -> ST5 -> plan -> triggered stop-limit -> AC21 -> PASS
- R23 -> ST5 -> plan -> empty opposite side -> AC20 -> PASS
- R24 -> ST5 -> plan -> cancel armed stop -> AC22 -> PASS
- R25 -> ST4 -> plan -> stop rejects -> AC23, AC24 -> PASS
- R26 -> ST4 -> plan -> stop sequence -> AC28 and probe -> PASS
- R27 -> ST5 -> plan -> S2 boundary -> AC26, AC27 -> PASS
- R28 -> ST5 -> plan -> worked trace -> AC17, AC18, AC19 -> PASS
- R29 -> ST6 -> plan -> participant overloads -> AC29 and probe -> PASS
- R30 -> ST6 -> plan -> uint64 participant id -> AC29 -> PASS
- R31 -> ST6 -> plan -> missing participant id -> AC31 -> PASS
- R32 -> ST6 -> plan -> cancel same-participant rest -> AC30 -> PASS
- R33 -> ST6 -> plan -> different participants match -> AC30, AC32 -> PASS
- R34 -> ST7 -> plan -> iceberg self-trade cancel -> AC33 -> PASS
- R35 -> ST7 -> plan -> triggered stop self-trade -> AC34 -> PASS
- R36 -> ST7 -> plan -> FOK excludes same participant -> AC35 -> PASS
- R37 -> ST7 -> plan -> PostOnly same-participant cross -> AC36 -> PASS
- R38 -> ST6 -> plan -> self-trade sequence -> AC37 -> PASS
- R39 -> ST7 -> plan -> modify self-trade -> AC38 -> PASS
- R40 -> ST7 -> plan -> S3 boundary -> AC39, AC40 -> PASS
- R41 -> ST6 -> plan -> worked trace -> AC29, AC30 -> PASS
- R42 -> ST8 -> plan -> `start_auction` and `uncross` -> AC41 -> PASS
- R43 -> ST8 -> plan -> auction rest -> AC42 -> PASS
- R44 -> ST9 -> plan -> uncross price -> AC43 -> PASS
- R45 -> ST9 -> plan -> uncross trades and same-participant skip -> AC43 -> PASS
- R46 -> ST9 -> plan -> unmatched remainder -> AC44 -> PASS
- R47 -> ST9 -> plan -> empty uncross -> AC45 -> PASS
- R48 -> ST8 -> plan -> auction rejects -> AC46, AC47, AC48 -> PASS
- R49 -> ST8 -> plan -> auction time in force -> AC49 -> PASS
- R50 -> ST9 -> plan -> iceberg uncross quantity -> AC50 -> PASS
- R51 -> ST9 -> plan -> stops stay armed -> AC51 -> PASS
- R52 -> ST8 -> plan -> auction sequence -> AC41 -> PASS
- R53 -> ST9 -> plan -> closing auction -> AC52 -> PASS
- R54 -> ST9 -> plan -> S4 boundary -> AC54 -> PASS
- R55 -> ST8 -> plan -> cancel during auction -> AC53 -> PASS
- R56 -> ST9 -> plan -> worked trace -> AC41, AC42, AC43 -> PASS
- R57 -> ST10 -> plan -> router create -> AC55 -> PASS
- R58 -> ST10 -> plan -> uint64 instrument id -> AC55 -> PASS
- R59 -> ST11 -> plan -> known instrument forward -> AC56, AC58 -> PASS
- R60 -> ST11 -> plan -> no cross-instrument match -> AC57 -> PASS
- R61 -> ST10 -> plan -> UnknownInstrument sequence 0 -> AC59 -> PASS
- R62 -> ST11 -> plan -> routed commands -> AC63, AC64 and probe -> PASS
- R63 -> ST10 -> plan -> routed queries -> AC61 and probe -> PASS
- R64 -> ST11 -> plan -> per-book order ids -> AC60 -> PASS
- R65 -> ST10 -> plan -> create rejects -> AC62 and probe -> PASS
- R66 -> ST10 -> plan -> shared book parameters -> AC55 and probe -> PASS
- R67 -> ST11 -> plan -> S5 boundary -> AC65, AC66 -> PASS
- R68 -> ST11 -> plan -> worked trace -> AC55–AC59 -> PASS
- R69 -> ST12 -> plan -> set_risk_limits -> AC67 -> PASS
- R70 -> ST12 -> plan -> unsigned limits and collar distance -> AC67, AC71 -> PASS
- R71 -> ST12 -> plan -> zero disables a check -> AC68 -> PASS
- R72 -> ST13 -> plan -> checked commands -> AC74, AC75, AC77 and probe -> PASS
- R73 -> ST12 -> plan -> MaxQuantityExceeded -> AC69 -> PASS
- R74 -> ST12 -> plan -> MaxNotionalExceeded -> AC70 and probe -> PASS
- R75 -> ST12 -> plan -> PriceOutsideCollar -> AC71, AC72 and probe -> PASS
- R76 -> ST12 -> plan -> check order -> AC73 -> PASS
- R77 -> ST12 -> plan -> reject leaves book unchanged -> AC69, AC70, AC71 -> PASS
- R78 -> ST12 -> plan -> sequence -> AC67 and probe -> PASS
- R79 -> ST13 -> plan -> modify reject keeps order -> AC74 -> PASS
- R80 -> ST13 -> plan -> triggered stop recheck -> AC76 and probe -> PASS
- R81 -> ST13 -> plan -> auction setter and entry -> AC77 -> PASS
- R82 -> ST13 -> plan -> router setter -> AC78 -> PASS
- R83 -> ST13 -> plan -> S6 boundary -> AC79, AC80 -> PASS
- R84 -> ST13 -> plan -> worked trace -> AC69, AC71, AC72, AC81 -> PASS
- R85 -> ST14 -> plan -> kept suites and `e4_st7_suite` -> AC82 -> PASS
- R86 -> ST14 -> plan -> iceberg worked trace -> AC83 -> PASS
- R87 -> ST14 -> plan -> stop worked trace -> AC84 -> PASS
- R88 -> ST14 -> plan -> self-trade worked trace -> AC85 -> PASS
- R89 -> ST14 -> plan -> auction worked trace -> AC86 -> PASS
- R90 -> ST14 -> plan -> routing worked trace -> AC87 -> PASS
- R91 -> ST14 -> plan -> risk worked trace -> AC88 -> PASS
- R92 -> ST15 -> plan -> Debug build -> AC89 -> PASS
- R93 -> ST15 -> plan -> sanitizer build -> AC90 -> PASS
- R94 -> ST14 -> plan -> earlier Epic 4 suites -> AC91 -> PASS
- R95 -> ST14 -> plan -> no product change -> AC91 -> PASS
- R96 -> ST15 -> plan -> OrderBook unchanged -> AC92 -> PASS
- R97 -> ST15 -> plan -> no benchmark -> AC93 -> PASS
- R98 -> ST15 -> plan -> earlier unverified records -> AC94 -> PASS
- R99 -> ST15 -> plan -> Debug and sanitizer trace -> AC95 -> PASS

