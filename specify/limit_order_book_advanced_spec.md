# Specification: E4-S1 Iceberg and Reserve, E4-S2 Stop and Stop-Limit, E4-S3 Self-Trade Prevention, E4-S4 Auction Uncrossing, E4-S5 Multi-Instrument Routing, E4-S6 Pre-Trade Risk Limits, and E4-S7 Tests

## Status
APPROVED

S1, S2, S3, S4, S5, and S6 stay the previously approved text. R1–R84 and AC1–AC81 are unchanged. S7 adds R85–R99 and AC82–AC95. On 31 Dec 2026 the user approved this text with the message "ok approve continue".

## Intent
S1 intent stays: iceberg and reserve orders on `PooledOrderBook`.

S2 intent: add stop and stop-limit orders. An armed stop waits off the visible book until a trade prints at or through its stop price. A triggered stop-limit enters as a limit order. A triggered stop matches at any available price and does not rest. `OrderBook` stays unchanged.

S3 intent: prevent a trade between two orders of the same participant. The resting order is cancelled and the incoming order continues. `OrderBook` stays unchanged.

S4 intent: open an opening or closing auction, rest orders without continuous matching, and uncross at the price that maximizes executable quantity. `OrderBook` stays unchanged.

S5 intent: route each command to one instrument's `PooledOrderBook`. Books do not match across instruments. `OrderBook` stays unchanged.

S6 intent: reject an order that breaches a caller-set maximum quantity, maximum notional, or price collar, and leave the book unchanged. `OrderBook` stays unchanged.

S7 intent: GoogleTest uses crafted cases for iceberg, stop, self-trade, auction, routing, and risk. The Debug build and the existing sanitizer build both run these tests. S7 adds no new product behavior. `OrderBook` stays unchanged.

Accepted S1 design: `prototype/limit_order_book_advanced_prototype_v1.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/25 at `7b5d454`.

Accepted S2 design: `prototype/limit_order_book_advanced_prototype_v2.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/26 at `cf146b8`.

Accepted S3 design: `prototype/limit_order_book_advanced_prototype_v3.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/27 at `d4683e0`.

Accepted S4 design: `prototype/limit_order_book_advanced_prototype_v4.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/28 at `88cf539`.

Accepted S5 design: `prototype/limit_order_book_advanced_prototype_v5.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/29 at `4a42296`.

Accepted S6 design: `prototype/limit_order_book_advanced_prototype_v6.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/30 at `9a14af4`.

Accepted S7 design: `prototype/limit_order_book_advanced_prototype_v7.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/31 at `00d9f08`.

The S2 prototype questions were declined. D21 through D25 are `[Domain Best-Practice Default]`.

## Story Coverage
- **S1 (Iceberg and reserve):** R1, R2, R3, R4, R5, R6, R7, R8, R9, R10, R11, R12, R13, R14, R15, R16
- **S2 (Stop and stop-limit):** R17, R18, R19, R20, R21, R22, R23, R24, R25, R26, R27, R28
- **S3 (Self-trade prevention):** R29, R30, R31, R32, R33, R34, R35, R36, R37, R38, R39, R40, R41
- **S4 (Auction uncrossing):** R42, R43, R44, R45, R46, R47, R48, R49, R50, R51, R52, R53, R54, R55, R56
- **S5 (Multi-instrument routing):** R57, R58, R59, R60, R61, R62, R63, R64, R65, R66, R67, R68
- **S6 (Pre-trade risk limits):** R69, R70, R71, R72, R73, R74, R75, R76, R77, R78, R79, R80, R81, R82, R83, R84
- **S7 (Tests):** R85, R86, R87, R88, R89, R90, R91, R92, R93, R94, R95, R96, R97, R98, R99

## Requirements

### R1 - Iceberg entry
`PooledOrderBook` provides `add_iceberg(id, side, price, display_qty, total_qty, time_in_force)`. The call returns the existing `CommandResult`. The command is synchronous on the caller thread.

### R2 - Iceberg quantity rejects
`add_iceberg` rejects the order and leaves the book unchanged when `display_qty` is `0`, `total_qty` is `0`, or `display_qty` is greater than `total_qty`. The reject reason is `InvalidQuantity`. `[Domain Best-Practice Default]`

### R3 - Existing add rejects
After the iceberg quantity checks, `add_iceberg` applies the existing add rejects for a non-positive price, a duplicate id, and an invalid time in force. A rejected iceberg is not stored.

### R4 - Full quantity can match
An accepted iceberg can match its full `total_qty` by price-time at the maker price. Matching is not limited to the display quantity.

### R5 - GTC remainder rests the display
A `GTC` iceberg whose unmatched quantity is greater than zero rests. The resting display quantity is the unmatched quantity, or `display_qty`, whichever is smaller. Any quantity above that display is hidden reserve.

### R6 - Display replenishment
When a trade fully fills the resting display slice and hidden reserve remains, the book replenishes the display quantity, or the remaining reserve if that reserve is smaller, and places the new slice at the tail of the price level. The replenished slice loses time priority. Replenishment emits no extra event. `[Domain Best-Practice Default]`

### R7 - Partial display fill
A trade that fills only part of the display slice reduces the display quantity and leaves the order in its current queue place. Hidden reserve is unchanged. No replenishment occurs.

### R8 - Display-only queries
`depth`, `best_bid`, `best_ask`, and `find_order` use the current display quantity. They do not include the hidden reserve. `find_order` of a resting iceberg returns the display quantity as the remaining quantity.

### R9 - Cancel the full remainder
Cancel of a resting iceberg removes the display slice and the hidden reserve. `Cancelled` reports the full remaining quantity, display plus hidden reserve.

### R10 - Time in force
An iceberg may use `GTC`, `IOC`, `FOK`, or `PostOnly`. An `IOC` iceberg matches its total quantity and does not rest. A `FOK` iceberg fills its total quantity or is rejected with `FokInsufficientLiquidity` and leaves the book unchanged. A `PostOnly` iceberg that would cross is rejected with `PostOnlyWouldCross` and leaves the book unchanged. Only a `GTC` remainder can rest as an iceberg.

### R11 - Price window and capacity
An iceberg price outside the constructed window is `PriceOutsideWindow`. A resting iceberg that needs a resting slot or an accepted-id slot when those stores are full is `CapacityExhausted`. These checks keep the existing pooled-book order relative to the existing rejects, after the new iceberg quantity checks.

### R12 - Sequence
Each `add_iceberg` call consumes one sequence number, including a reject. Replenishment does not consume a sequence number.

### R13 - Modify stays out of S1
S1 does not change `modify`. Modify of a resting iceberg is not given new S1 behavior. `[Domain Best-Practice Default]`

### R14 - OrderBook unchanged
`OrderBook` is not modified. S1 tests check the iceberg rules on `PooledOrderBook` directly.

### R15 - Existing commands unchanged
Existing `add`, `cancel`, and `modify` of a non-iceberg order keep the approved Epic 1 and Epic 2 results. The Epic 3 pipeline does not carry `add_iceberg`.

### R16 - Worked trace
The worked trace in the accepted prototype is required behavior: display `4` and total `10` at price `100`, replenishment after each full display fill, a partial display fill that does not replenish, and cancel of the final remainder `2`.

### R17 - Stop entry
`PooledOrderBook` provides `add_stop(id, side, stop_price, qty)` and `add_stop_limit(id, side, stop_price, limit_price, qty, time_in_force)`. Each returns the existing `CommandResult`. `[Domain Best-Practice Default]`

### R18 - Armed stop stays hidden
An accepted stop or stop-limit is armed and does not rest on the visible book. `depth` does not include an armed stop. `find_order` of an armed stop is empty.

### R19 - Trigger direction
A buy stop or buy stop-limit triggers when a trade prints at or above its stop price. A sell stop or sell stop-limit triggers when a trade prints at or below its stop price. `[Domain Best-Practice Default]`

### R20 - Trigger order
After a command prints one or more trades, armed stops are checked in arrival order. A triggered stop is removed from the armed set before it enters.

### R21 - Triggered stop
A triggered stop matches at any available opposite price, best price first, and does not rest. Any unfilled quantity is cancelled.

### R22 - Triggered stop-limit
A triggered stop-limit enters as a limit order at its limit price with the time in force supplied on `add_stop_limit`. A `GTC` remainder can rest as a normal limit order. `[Domain Best-Practice Default]`

### R23 - Empty opposite side
A triggered stop that finds no opposite-side quantity matches nothing, does not rest, and cancels its unfilled quantity. `[Domain Best-Practice Default]`

### R24 - Cancel an armed stop
Cancel of an armed stop removes it and emits `Cancelled` for its full quantity. The visible book is unchanged. `[Domain Best-Practice Default]`

### R25 - Stop rejects
`add_stop` and `add_stop_limit` reject quantity `0` with `InvalidQuantity`, and a non-positive stop price or limit price with `InvalidPrice`. A duplicate id is `DuplicateOrderId`. A rejected stop is not armed.

### R26 - Stop sequence
Each `add_stop` or `add_stop_limit` call consumes one sequence number, including a reject. Trigger evaluation does not consume a separate caller sequence. The triggered entry uses the next book sequence.

### R27 - S2 boundary
S2 does not change `OrderBook`. S1 iceberg behavior stays. Self-trade prevention, auctions, routing, and risk limits stay out of S2.

### R28 - S2 worked trace
Sell `#1` at `101` for `5` rests. Buy stop `#2` at stop price `101` for `2` arms. Buy `#3` at `100` does not trade and leaves the stop armed. Buy `#4` at `101` trades at `101` and triggers the stop, which matches `2` and does not rest.

### R29 - Participant overloads
`PooledOrderBook` keeps the current `add`, `add_iceberg`, `add_stop`, and `add_stop_limit` signatures, and adds overloads that also take a `participant_id`. Each overload returns the existing `CommandResult`.

### R30 - Participant id type
The participant id is `uint64_t`.

### R31 - Missing participant id
An order entered without a participant id does not participate in self-trade prevention. It can trade with an order that has a participant id.

### R32 - Same participant cancels the resting order
When an incoming order would trade with a resting order, both participant ids are present, and the ids are equal, the resting order is cancelled in full and the incoming order continues to the next resting order. The incoming order is not rejected for that self-trade.

### R33 - Different participants still match
When both participant ids are present and the ids differ, matching proceeds as before.

### R34 - Iceberg self-trade cancel
A same-participant resting iceberg is cancelled for its display plus hidden reserve.

### R35 - Triggered stop uses the same rule
A triggered stop or stop-limit applies the same self-trade rule as a normal incoming order, using the participant id stored when the stop was armed.

### R36 - FOK excludes same-participant quantity
Same-participant resting quantity does not count as fillable `FOK` liquidity. A `FOK` order can be rejected with `FokInsufficientLiquidity` even when that same-participant quantity is resting. The reject leaves the book unchanged.

### R37 - PostOnly rejects a same-participant cross
A `PostOnly` order that would meet a same-participant resting order is rejected with `PostOnlyWouldCross`. The book is unchanged.

### R38 - Self-trade sequence
A self-trade cancel is an event of the incoming command. It does not consume a separate sequence number.

### R39 - Modify uses the same rule
When `modify` changes a resting order so it would trade with a same-participant order, the opposite resting order is cancelled and the modified order continues.

### R40 - S3 boundary
S3 does not change `OrderBook`. S1 iceberg behavior and S2 stop behavior stay, except that matching now applies the self-trade rule. Auctions, routing, and risk limits stay out of S3.

### R41 - S3 worked trace
Sell `#1` at `100` for `5`, participant `7`, rests. Sell `#2` at `100` for `3`, participant `8`, rests behind `#1`. Buy `#3` at `100` for `4`, participant `7`, cancels `#1` for `5`, trades `3` with `#2`, and rests the remainder `1` at `100`.

### R42 - Auction entry
`PooledOrderBook` provides `start_auction(kind, reference_price)` and `uncross()`. `kind` is Opening or Closing. Each returns the existing `CommandResult`.

### R43 - Auction rest
While an auction is open, an accepted order rests and does not match.

### R44 - Uncross price
`uncross` chooses the price that maximizes executable quantity. A tie uses the price closest to the reference price supplied on `start_auction`, then the higher price. Opening and closing auctions use this same rule.

### R45 - Uncross trades
Uncross trades print at the chosen uncross price. A same-participant pair is skipped, and matching continues with the next eligible orders.

### R46 - Unmatched remainder
After the uncross, unmatched quantity stays resting and continuous trading resumes.

### R47 - Empty uncross
If the uncross finds no executable quantity, it prints no trade, leaves orders resting, and returns to continuous trading.

### R48 - Auction rejects
`start_auction` while an auction is open, and `uncross` when no auction is open, are rejected and leave the book unchanged. The reject reasons are `AuctionAlreadyOpen` and `NoAuctionOpen`. `[Domain Best-Practice Default]` A non-positive reference price is `InvalidPrice`.

### R49 - Auction time in force
While an auction is open, only a `GTC` order may enter and rest. `IOC`, `FOK`, and `PostOnly` are rejected and leave the book unchanged. The reject reason is `InvalidTimeInForce`. `[Domain Best-Practice Default]`

### R50 - Iceberg uncross quantity
During the uncross, an iceberg can trade its full remaining quantity, display plus hidden reserve.

### R51 - Stops during auction
While an auction is open, armed stops stay armed. An uncross trade does not trigger them. After continuous trading resumes, a later continuous trade can trigger them.

### R52 - Auction sequence
Each `start_auction` or `uncross` call consumes one sequence number, including a reject.

### R53 - Closing auction
A closing auction uses the same rest and uncross rules as an opening auction.

### R54 - S4 boundary
S4 does not change `OrderBook`. S1, S2, and S3 behavior stays while no auction is open. Routing and risk limits stay out of S4.

### R55 - Cancel during auction
Cancel of a resting order is allowed while an auction is open and removes that order.

### R56 - S4 worked trace
`start_auction(Opening, 100)`. Buy `#1` at `102` for `10` rests. Sell `#2` at `99` for `6` rests. Sell `#3` at `101` for `6` rests. None of those orders trade on entry. `uncross` trades quantity `10` at price `101`.

### R57 - Router create
`InstrumentRouter::create` takes the instrument ids and one shared `PooledOrderBook` create parameter set. A successful create returns a router with one book per instrument id.

### R58 - Instrument id
The instrument id is `uint64_t`.

### R59 - Known instrument
A command that names a known instrument is applied to that instrument's book and returns that book's `CommandResult`.

### R60 - No cross-instrument match
Books do not match across instruments. An order on one instrument does not trade with an order on another instrument.

### R61 - Unknown instrument
A command that names an unknown instrument is rejected with `UnknownInstrument`. The reject sequence is `0`. Every book stays unchanged.

### R62 - Routed commands
The router accepts `add`, `add_iceberg`, `add_stop`, `add_stop_limit`, `cancel`, `modify`, `start_auction`, and `uncross`, each naming an instrument. The participant overloads of the entry commands are also routed.

### R63 - Routed queries
`best_bid`, `best_ask`, `spread`, `depth`, `find_order`, `level_at`, and the other existing book queries each name an instrument and read only that book. A query for an unknown instrument returns the empty query result. `[Domain Best-Practice Default]`

### R64 - Order ids stay per book
The same order id may rest on two different instruments. Each book keeps its own order-id table.

### R65 - Create rejects
Router create returns no router when the instrument list is empty or contains a duplicate id. It also returns no router when the shared book create parameters would not create a `PooledOrderBook`.

### R66 - Shared book parameters
Every book created by the router uses the same resting maximum, accepted-id maximum, price window, and ladder kind.

### R67 - S5 boundary
S5 does not change `OrderBook`. S1, S2, S3, and S4 behavior stays on each instrument book. Risk limits stay out of S5.

### R68 - S5 worked trace
The router is created with instruments `1` and `2`, and shared book parameters `create(8, 8, 90, 110, Direct)`. Sell `#1` at `100` for `5` on instrument `1` rests on book `1`. Buy `#2` at `100` for `5` on instrument `2` rests on book `2` and does not trade. Buy `#3` at `100` for `5` on instrument `1` trades with sell `#1`. A command for instrument `9` returns `UnknownInstrument`.



### R69 - Risk setter
`set_risk_limits(max_quantity, max_notional, price_collar)` stores the three limits on `PooledOrderBook`. The current create signatures stay unchanged. `[Domain Best-Practice Default]` for the setter name.

### R70 - Limit types
Maximum quantity, maximum notional, and the price collar are unsigned integers. The collar is an absolute tick distance from the last trade price on that book.

### R71 - Zero disables a check
A limit of `0` disables that check. A new book starts with all three checks off.

### R72 - Checked commands
`add`, `add_iceberg`, `add_stop`, `add_stop_limit`, and `modify` are risk-checked, including the participant overloads. An iceberg uses its total quantity. Cancel, `start_auction`, and `uncross` are not risk-checked.

### R73 - Quantity check
If maximum quantity is not `0` and the checked quantity is greater than that maximum, the command is rejected with `MaxQuantityExceeded`.

### R74 - Notional check
If maximum notional is not `0`, notional is the integer product of the checked price and the checked quantity. A stop uses the stop price. A stop-limit uses the limit price. Modify uses the new price and new quantity. If the product does not fit in `uint64_t`, or the product is greater than the maximum notional, the command is rejected with `MaxNotionalExceeded`.

### R75 - Collar check
If the price collar is not `0` and that book has a last trade price, a checked price outside `last_trade_price - collar` through `last_trade_price + collar` is rejected with `PriceOutsideCollar`. If no trade has printed on that book, the collar check is skipped. A stop uses the stop price. A stop-limit uses the limit price. Modify uses the new price.

### R76 - Check order
Risk checks run after `InvalidQuantity`, `InvalidPrice`, `DuplicateOrderId`, and `InvalidTimeInForce`, and before `PriceOutsideWindow` and `CapacityExhausted`. Among the risk checks, quantity is first, then notional, then the collar.

### R77 - Reject leaves the book unchanged
A risk reject leaves resting orders, armed stops, auction state, and the last trade price unchanged.

### R78 - Sequence
`set_risk_limits` consumes one sequence. A risk reject also consumes one sequence.

### R79 - Modify reject
If `modify` fails a risk check, the resting order stays at its previous price and quantity.

### R80 - Triggered stop recheck
When a stop or stop-limit triggers, the triggered entry is risk-checked again against the current limits and last trade price.

### R81 - Auction
`set_risk_limits` is allowed while an auction is open. A GTC order entered during an auction is still risk-checked.

### R82 - Router setter
`InstrumentRouter::set_risk_limits` takes a leading instrument id and forwards the setter to that book. An unknown instrument returns sequence `0` and `UnknownInstrument`. Limits set on one instrument do not apply to another instrument.

### R83 - S6 boundary
S6 does not change `OrderBook`. S1, S2, S3, S4, and S5 behavior stays when every limit is `0`.

### R84 - S6 worked trace
On `create(8, 8, 90, 110, Direct)`, `set_risk_limits(5, 1000, 2)`. Sell `#1` at `100` for `3` rests. Buy `#2` at `100` for `3` trades at `100`. Buy `#3` at `100` for `6` is `MaxQuantityExceeded`. Buy `#4` at `103` for `4` is `PriceOutsideCollar`. Buy `#5` at `101` for `4` rests.


### R85 - Kept suites and combined suite
The existing executables `e4_st1_iceberg` through `e4_st6_risk` stay. S7 adds `tests/e4_st7_suite.cpp`, executable `e4_st7_suite`, and ctest `e4_st7`. The combined suite re-runs one crafted case for each of the six capabilities. `[Domain Best-Practice Default]` for the suite names and for using each story's approved worked trace as that crafted case.

### R86 - Iceberg case
The combined suite includes the S1 worked trace: display `4` and total `10` at price `100`, replenishment after each full display fill, a partial display fill that does not replenish, and cancel of the final remainder `2`.

### R87 - Stop case
The combined suite includes the S2 worked trace: sell `#1` at `101` for `5` rests, buy stop `#2` at stop price `101` for `2` arms, buy `#3` at `100` does not trade and leaves the stop armed, and buy `#4` at `101` trades at `101` and triggers the stop, which matches `2` and does not rest.

### R88 - Self-trade case
The combined suite includes the S3 worked trace: sell `#1` at `100` for `5`, participant `7`, rests. Sell `#2` at `100` for `3`, participant `8`, rests behind `#1`. Buy `#3` at `100` for `4`, participant `7`, cancels `#1` for `5`, trades `3` with `#2`, and rests the remainder `1` at `100`.

### R89 - Auction case
The combined suite includes the S4 worked trace: `start_auction(Opening, 100)`, buy `#1` at `102` for `10`, sell `#2` at `99` for `6`, and sell `#3` at `101` for `6` rest without trading on entry. `uncross` trades quantity `10` at price `101`.

### R90 - Routing case
The combined suite includes the S5 worked trace: instruments `1` and `2`, shared `create(8, 8, 90, 110, Direct)`, sell `#1` at `100` for `5` on instrument `1` rests, buy `#2` at `100` for `5` on instrument `2` rests and does not trade, buy `#3` at `100` for `5` on instrument `1` trades with sell `#1`, and instrument `9` returns `UnknownInstrument`.

### R91 - Risk case
The combined suite includes the S6 worked trace: `create(8, 8, 90, 110, Direct)`, `set_risk_limits(5, 1000, 2)`, sell `#1` at `100` for `3` rests, buy `#2` at `100` for `3` trades at `100`, buy `#3` at `100` for `6` is `MaxQuantityExceeded`, buy `#4` at `103` for `4` is `PriceOutsideCollar`, and buy `#5` at `101` for `4` rests.

### R92 - Debug build
The Debug build runs `e4_st1` through `e4_st7`.

### R93 - Sanitizer build
The existing sanitizer build runs `e4_st1` through `e4_st7`. A sanitizer report fails that run.

### R94 - Earlier Epic 4 tests stay
S7 does not change the S1, S2, S3, S4, S5, or S6 rules. Those tests still pass. A test does not weaken a check to obtain a pass.

### R95 - No new product behavior
S7 adds tests only. It does not add a product command, a reject reason, or a matching rule.

### R96 - OrderBook stays unchanged
S7 does not modify `OrderBook`. `include/lob/order_book.hpp` and `src/order_book.cpp` stay unchanged by S7.

### R97 - No benchmark
S7 adds no benchmark.

### R98 - Earlier unverified records stay
S7 does not rewrite the Epic 3 or Epic 1 verification records. Those records were later verified separately and are now `PASS`.

### R99 - S7 worked trace
Build the Debug tree, run `e4_st1` through `e4_st7`, build the sanitizer tree, and run the same Epic 4 tests. `OrderBook` stays unchanged.



## Acceptance Criteria

### AC1 - Resting iceberg shows display only
Requirements: R1, R5, R8
On `create(4, 5, 90, 110, Direct)`, `add_iceberg` sell `#1` at `100`, display `4`, total `10`, `GTC` returns sequence `1` and `Accepted`. Ask depth at `100` shows quantity `4`. `find_order(1)` remaining quantity is `4`.

### AC2 - Full display fill replenishes at the tail
Requirements: R4, R6, R8
After AC1, buy `#2` at `100` for `4`, `GTC` fills `#1` for `4`. `#1` replenishes display `4`. Ask depth at `100` shows quantity `4`. `find_order(1)` remaining quantity is `4`.

### AC3 - Partial display fill does not replenish
Requirements: R7, R8
After AC2, buy `#3` at `100` for `2`, `GTC` leaves `#1` display at `2`. Ask depth at `100` shows quantity `2`.

### AC4 - Last reserve replenishes
Requirements: R6, R8
After AC3, buy `#4` at `100` for `2`, `GTC` fills the display. `#1` replenishes display `2`. `find_order(1)` remaining quantity is `2`.

### AC5 - Cancel reports the full remainder
Requirements: R9
After AC4, cancel `#1` emits `Cancelled` with quantity `2`. `find_order(1)` is empty. The book has no resting orders.

### AC6 - Display greater than total is InvalidQuantity
Requirements: R2, R12
`add_iceberg` with display `5` and total `3` returns `Rejected` with `InvalidQuantity`. The book is unchanged. The call consumes a sequence number.

### AC7 - Zero display is InvalidQuantity
Requirements: R2
`add_iceberg` with display `0` and total `4` returns `Rejected` with `InvalidQuantity`. The book is unchanged.

### AC8 - Zero total is InvalidQuantity
Requirements: R2
`add_iceberg` with display `1` and total `0` returns `Rejected` with `InvalidQuantity`. The book is unchanged.

### AC9 - Crossing PostOnly iceberg is rejected
Requirements: R10
A resting sell at `100` is present. A `PostOnly` buy iceberg at `100` returns `PostOnlyWouldCross`. The book is unchanged.

### AC10 - FOK iceberg uses the total quantity
Requirements: R4, R10
A resting sell of quantity `3` is present. A `FOK` buy iceberg with total `4` returns `FokInsufficientLiquidity` and leaves the book unchanged. A `FOK` buy iceberg with total `3` fills completely and does not rest.

### AC11 - IOC iceberg does not rest
Requirements: R10
An `IOC` buy iceberg whose total quantity is larger than the crossing sell quantity trades the available quantity and does not rest a reserve. The unfilled remainder is cancelled under the existing `IOC` rule.

### AC12 - Incoming iceberg can match more than its display
Requirements: R4, R5
A resting sell of quantity `6` is present. A buy iceberg with display `2` and total `6` fills `6` and does not rest.

### AC13 - Existing rejects still apply
Requirements: R3
`add_iceberg` with price `0` returns `InvalidPrice`. A duplicate id returns `DuplicateOrderId`. An invalid time in force returns `InvalidTimeInForce`. Each reject leaves the book unchanged.

### AC14 - Price outside the window is rejected
Requirements: R11
`add_iceberg` at price `89` on window `90` through `110` returns `PriceOutsideWindow`. The book is unchanged.

### AC15 - OrderBook has no iceberg method
Requirements: R14, R15
`include/lob/order_book.hpp` and `src/order_book.cpp` are unchanged by S1. A normal `add` still rests its full quantity.

### AC16 - Replenishment emits no extra event
Requirements: R6
The AC2 command emits `Accepted` and the trade events only. It emits no `Modified` event and no replenishment event.

### AC17 - Armed buy stop stays hidden
Requirements: R17, R18
Sell `#1` at `101` for `5` rests. `add_stop` buy `#2`, stop price `101`, quantity `2` is accepted. Ask depth still shows quantity `5`. `find_order(2)` is empty.

### AC18 - Trade below the stop does not trigger
Requirements: R19, R28
After AC17, buy `#3` at `100` for `1` does not trade. The stop stays armed. `find_order(2)` stays empty. Sell `#1` remains at quantity `5`.

### AC19 - Trade at the stop triggers the buy stop
Requirements: R19, R21, R28
After AC18, buy `#4` at `101` for `1` trades at `101`. Stop `#2` triggers and matches `2`. `find_order(2)` is empty. Sell `#1` remaining quantity is `2`.

### AC20 - Triggered stop does not rest
Requirements: R21, R23
A triggered stop with no remaining opposite quantity cancels its unfilled quantity and does not rest.

### AC21 - Stop-limit rests a GTC remainder
Requirements: R22
A triggered `GTC` stop-limit whose limit price does not fully fill rests the remainder at its limit price.

### AC22 - Cancel removes an armed stop
Requirements: R24
Cancel of an armed stop emits `Cancelled` for the full stop quantity. The visible book is unchanged.

### AC23 - Zero stop quantity is InvalidQuantity
Requirements: R25
`add_stop` with quantity `0` returns `InvalidQuantity`. No stop is armed.

### AC24 - Non-positive stop price is InvalidPrice
Requirements: R25
`add_stop` with stop price `0` returns `InvalidPrice`. No stop is armed.

### AC25 - Sell stop triggers at or below its stop price
Requirements: R19
A sell stop triggers when a trade prints at or below its stop price, and does not trigger when the trade prints above that price.

### AC26 - S1 iceberg tests still pass
Requirements: R27
The E4-S1 iceberg suite still passes after S2.

### AC27 - OrderBook stays unchanged
Requirements: R27
`include/lob/order_book.hpp` and `src/order_book.cpp` stay unchanged by S2.

### AC28 - Stop entry consumes a sequence
Requirements: R26
`add_stop` consumes one sequence number.

### AC29 - Participant overload accepts a resting order
Requirements: R29, R30
On `create(4, 8, 90, 110, Direct)`, `add` sell `#1` at `100` for `5`, `GTC`, participant `7` returns sequence `1` and `Accepted`. Ask depth at `100` shows quantity `5`.

### AC30 - Worked trace cancels the same participant and continues
Requirements: R32, R33, R41
After AC29, sell `#2` at `100` for `3`, `GTC`, participant `8` rests. Buy `#3` at `100` for `4`, `GTC`, participant `7` cancels `#1` for `5`, trades `3` with `#2`, and rests remainder `1` at `100`. `find_order(1)` and `find_order(2)` are empty. `find_order(3)` remaining quantity is `1`.

### AC31 - Missing participant id still matches
Requirements: R31
A resting sell with participant `7` trades with a buy entered through the earlier `add` signature that has no participant id.

### AC32 - Different participants match
Requirements: R33
A resting sell with participant `7` trades with a buy that has participant `8`.

### AC33 - Iceberg self-trade cancels display plus hidden
Requirements: R34
A resting sell iceberg with display `4`, total `10`, and participant `7` is present. A buy with participant `7` that would trade with it cancels the iceberg for quantity `10`. No trade prints. The iceberg is gone.

### AC34 - Triggered stop cancels a same-participant resting order
Requirements: R35
A resting buy with participant `7` remains after a trade that triggers a sell stop with participant `7`. The triggered stop cancels that resting buy and does not trade with it.

### AC35 - FOK ignores same-participant quantity
Requirements: R36
A resting sell of quantity `5` with participant `7` is present. A `FOK` buy of quantity `1` with participant `7` returns `FokInsufficientLiquidity`. The sell remains at quantity `5`.

### AC36 - PostOnly rejects a same-participant cross
Requirements: R37
A resting sell with participant `7` is present. A `PostOnly` buy with participant `7` at that price returns `PostOnlyWouldCross`. The book is unchanged.

### AC37 - Self-trade cancel keeps the incoming sequence
Requirements: R38
The AC30 buy is sequence `3`. The next command is sequence `4`.

### AC38 - Modify cancels a same-participant opposite order
Requirements: R39
Buy `#1` at `100` with participant `7` rests. Sell `#2` at `101` with participant `7` rests. Modify of `#2` to price `100` cancels `#1`. Sell `#2` rests at `100`.

### AC39 - S1 and S2 tests still pass
Requirements: R40
The E4-S1 iceberg suite and the E4-S2 stop suite still pass after S3.

### AC40 - OrderBook stays unchanged
Requirements: R40
`include/lob/order_book.hpp` and `src/order_book.cpp` stay unchanged by S3.

### AC41 - Start opening auction
Requirements: R42, R52
On `create(8, 8, 90, 110, Direct)`, `start_auction(Opening, 100)` returns sequence `1` and is accepted.

### AC42 - Auction orders rest without trading
Requirements: R43, R56
After AC41, buy `#1` at `102` for `10`, sell `#2` at `99` for `6`, and sell `#3` at `101` for `6` each rest. No trade prints. Buy depth shows `#1`. Ask depth shows `#2` and `#3`.

### AC43 - Uncross trades at 101 for 10
Requirements: R44, R45, R56
After AC42, `uncross` prints trades at price `101` for total quantity `10`.

### AC44 - Unmatched quantity stays resting
Requirements: R46
After AC43, unmatched quantity remains resting and a later continuous order can match.

### AC45 - Empty uncross prints no trade
Requirements: R47
An open auction whose book cannot trade uncrosses with no trade, leaves orders resting, and returns to continuous trading.

### AC46 - Second start is rejected
Requirements: R48
After AC41, a second `start_auction` returns `AuctionAlreadyOpen`. The book stays in the open auction.

### AC47 - Uncross without an auction is rejected
Requirements: R48
`uncross` with no open auction returns `NoAuctionOpen`. The book is unchanged.

### AC48 - Non-positive reference price is InvalidPrice
Requirements: R48
`start_auction(Opening, 0)` returns `InvalidPrice`. No auction opens.

### AC49 - IOC is rejected during an auction
Requirements: R49
While an auction is open, an `IOC` add returns `InvalidTimeInForce`. The book is unchanged.

### AC50 - Iceberg uncross uses the full remainder
Requirements: R50
A resting iceberg with display `4` and total `10` can trade `10` in the uncross.

### AC51 - Uncross does not trigger a stop
Requirements: R51
An armed stop whose stop price is met by an uncross trade stays armed after that uncross.

### AC52 - Closing auction uses the same rule
Requirements: R53
A closing auction with the AC42 orders uncrosses at `101` for quantity `10`.

### AC53 - Cancel during an auction
Requirements: R55
While an auction is open, cancel of a resting order removes it and reports its remaining quantity.

### AC54 - OrderBook stays unchanged
Requirements: R54
`include/lob/order_book.hpp` and `src/order_book.cpp` stay unchanged by S4. The S1, S2, and S3 suites still pass.

### AC55 - Router create builds one book per instrument
Requirements: R57, R58, R66
`InstrumentRouter::create` with instruments `1` and `2`, and shared parameters `create(8, 8, 90, 110, Direct)`, returns a router.

### AC56 - Sell on instrument 1 rests on that book
Requirements: R59, R68
After AC55, sell `#1` at `100` for `5` on instrument `1` is accepted. Instrument `1` ask depth shows quantity `5`. Instrument `2` has no resting orders.

### AC57 - Buy on instrument 2 does not trade across instruments
Requirements: R60, R68
After AC56, buy `#2` at `100` for `5` on instrument `2` rests. No trade prints. Instrument `1` sell `#1` remains at quantity `5`.

### AC58 - Buy on instrument 1 trades on that book
Requirements: R59, R68
After AC57, buy `#3` at `100` for `5` on instrument `1` trades with sell `#1`. Instrument `1` has no resting orders. Instrument `2` buy `#2` remains at quantity `5`.

### AC59 - Unknown instrument is rejected
Requirements: R61
A command for instrument `9` returns sequence `0` and `UnknownInstrument`. Both books stay unchanged.

### AC60 - The same order id may rest on two instruments
Requirements: R64
Sell `#1` at `100` for `1` on instrument `1` and sell `#1` at `101` for `1` on instrument `2` both rest.

### AC61 - A query names one instrument
Requirements: R63
After AC60, `find_order` for id `1` on instrument `1` returns price `100`. `find_order` for id `1` on instrument `2` returns price `101`.

### AC62 - Empty or duplicate create returns no router
Requirements: R65
Router create with an empty instrument list returns no router. Router create with instruments `1` and `1` returns no router.

### AC63 - Routed cancel stays on one book
Requirements: R62
After AC60, cancel of `#1` on instrument `1` removes that book's order. Instrument `2` sell `#1` remains.

### AC64 - Routed auction stays on one book
Requirements: R62
`start_auction(Opening, 100)` on instrument `1` opens an auction only on that book. A GTC order on instrument `2` still matches continuously.

### AC65 - S1 through S4 tests still pass
Requirements: R67
The E4-S1, E4-S2, E4-S3, and E4-S4 suites still pass after S5.

### AC66 - OrderBook stays unchanged
Requirements: R67
`include/lob/order_book.hpp` and `src/order_book.cpp` stay unchanged by S5.



### AC67 - Setter stores the three limits
Requirements: R69, R70, R78
On `create(8, 8, 90, 110, Direct)`, `set_risk_limits(5, 1000, 2)` returns a sequence and does not reject. A later buy at `100` for `5` is accepted.

### AC68 - Zero disables the checks
Requirements: R71, R83
A new book accepts buy `#1` at `100` for `6`. After `set_risk_limits(0, 0, 0)`, buy `#2` at `100` for `6` is also accepted.

### AC69 - Quantity breach is MaxQuantityExceeded
Requirements: R73, R77, R84
After the worked-trace trade at `100`, buy `#3` at `100` for `6` returns `MaxQuantityExceeded`. The book stays unchanged.

### AC70 - Notional breach is MaxNotionalExceeded
Requirements: R74, R77
On `create(8, 8, 90, 110, Direct)`, `set_risk_limits(20, 500, 0)`. Buy `#1` at `100` for `6` returns `MaxNotionalExceeded`. The book stays unchanged.

### AC71 - Collar breach is PriceOutsideCollar
Requirements: R75, R77, R84
After the worked-trace trade at `100`, buy `#4` at `103` for `4` returns `PriceOutsideCollar`. The book stays unchanged.

### AC72 - No last trade skips the collar
Requirements: R75, R84
After `set_risk_limits(5, 1000, 2)` and before any trade, sell `#1` at `100` for `3` is accepted.

### AC73 - Existing rejects run before risk checks
Requirements: R76
After `set_risk_limits(5, 1000, 2)`, `add` with quantity `0` returns `InvalidQuantity`, not `MaxQuantityExceeded`.

### AC74 - Modify risk reject keeps the resting order
Requirements: R72, R79
A resting buy `#1` at `100` for `2` is present and `set_risk_limits(5, 1000, 0)` is in force. `modify` of `#1` to quantity `6` returns `MaxQuantityExceeded`. `find_order(1)` still shows quantity `2` at price `100`.

### AC75 - Iceberg uses total quantity
Requirements: R72, R73
After `set_risk_limits(5, 1000, 0)`, `add_iceberg` with display `2` and total `6` returns `MaxQuantityExceeded`. The book stays unchanged.

### AC76 - Triggered stop is checked again
Requirements: R80
On `create(8, 8, 90, 110, Direct)`, `set_risk_limits(10, 10000, 0)` is in force. Buy stop `#1`, stop price `101`, quantity `6` is accepted. Then `set_risk_limits(5, 1000, 0)` tightens the quantity limit. Sell `#2` at `101` for `1` rests. Buy `#3` at `101` for `1` trades at `101` and triggers stop `#1`. The triggered stop is rejected with `MaxQuantityExceeded` and does not rest. The trigger trade itself still prints.

### AC77 - Auction entry is still risk-checked
Requirements: R81
While an auction is open and `set_risk_limits(5, 1000, 0)` is in force, a GTC buy at `100` for `6` returns `MaxQuantityExceeded`. The book stays unchanged.

### AC78 - Router setter stays on one instrument
Requirements: R82
The router is created with instruments `1` and `2`. `set_risk_limits` on instrument `1` with maximum quantity `5` rejects a later buy of quantity `6` on instrument `1`. The same buy of quantity `6` on instrument `2` is accepted. `set_risk_limits` for instrument `9` returns sequence `0` and `UnknownInstrument`.

### AC79 - S1 through S5 tests still pass
Requirements: R83
The E4-S1, E4-S2, E4-S3, E4-S4, and E4-S5 suites still pass after S6.

### AC80 - OrderBook stays unchanged
Requirements: R83
`include/lob/order_book.hpp` and `src/order_book.cpp` stay unchanged by S6.

### AC81 - Worked trace rests the passing buy
Requirements: R84
After the worked-trace rejects, buy `#5` at `101` for `4` is accepted and rests.


### AC82 - Combined suite is present
Requirements: R85
`tests/e4_st7_suite.cpp` builds as `e4_st7_suite`. ctest name `e4_st7` runs that binary. `e4_st1_iceberg` through `e4_st6_risk` remain.

### AC83 - Combined suite repeats the iceberg trace
Requirements: R86
The combined suite runs the R86 iceberg trace and observes the display rest, the replenishment, the partial fill, and the cancel remainder `2`.

### AC84 - Combined suite repeats the stop trace
Requirements: R87
The combined suite runs the R87 stop trace. The stop stays armed after the buy at `100`, and the trade at `101` triggers the stop, which matches `2` and does not rest.

### AC85 - Combined suite repeats the self-trade trace
Requirements: R88
The combined suite runs the R88 self-trade trace. Participant `7` cancels resting `#1`, trades `3` with `#2`, and rests remainder `1`.

### AC86 - Combined suite repeats the auction trace
Requirements: R89
The combined suite runs the R89 auction trace. The three orders rest on entry, and `uncross` trades quantity `10` at price `101`.

### AC87 - Combined suite repeats the routing trace
Requirements: R90
The combined suite runs the R90 routing trace. The buy on instrument `2` does not trade with the sell on instrument `1`. Instrument `9` returns `UnknownInstrument`.

### AC88 - Combined suite repeats the risk trace
Requirements: R91
The combined suite runs the R91 risk trace. Quantity `6` is `MaxQuantityExceeded`, price `103` is `PriceOutsideCollar`, and the buy at `101` for `4` rests.

### AC89 - Debug build runs the Epic 4 tests
Requirements: R92
The Debug binaries `e4_st1_iceberg` through `e4_st6_risk` and `e4_st7_suite` pass. ctest `e4_st1` through `e4_st7` pass.

### AC90 - Sanitizer build runs the Epic 4 tests
Requirements: R93
The sanitizer binaries for `e4_st1` through `e4_st7` pass and print no sanitizer report.

### AC91 - Earlier Epic 4 suites still pass
Requirements: R94
The E4-S1 through E4-S6 suites still pass after S7. No assertion is weakened.

### AC92 - OrderBook stays unchanged
Requirements: R96
`include/lob/order_book.hpp` and `src/order_book.cpp` stay unchanged by S7.

### AC93 - No benchmark is added
Requirements: R97
S7 adds no benchmark target.

### AC94 - Earlier unverified records stay unverified
Requirements: R98
The S7 record does not mark E3-S1 R9 and AC7, or Epic 1 S5, as `PASS`.

### AC95 - Worked trace
Requirements: R99
The Debug build runs the six combined-suite cases and the earlier Epic 4 suites. The sanitizer build runs the same tests and prints no sanitizer report. `OrderBook` stays unchanged.



## Constraints
- ISO C++20, the existing CMake layout, and the existing warning flags.
- Integer prices and quantities only.
- `OrderBook` stays unchanged.
- No benchmark.
- Epic 3 verification is now `PASS`. Epic 1 verification is now `PASS`.

## Out of Scope
- Changing `OrderBook`.
- Matching across instruments.
- Risk checks on cancel, `start_auction`, or `uncross`.
- A benchmark.
- New product behavior in S7.

## Unresolved Ambiguities (if any)
- None that block this specification. The user chose to keep `e4_st1` through `e4_st6` and add one combined suite, to run both the Debug build and the sanitizer build, and to cover all six capabilities without new product behavior. The suite names and the choice to repeat each story's approved worked trace in the combined suite are `[Domain Best-Practice Default]`.
