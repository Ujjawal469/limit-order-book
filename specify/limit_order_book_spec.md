# Specification: S1 GTC Price-Time Matching

## Status
APPROVED

The user approved this specification, including S5. R1–R28 and AC1–AC56 were already approved and are unchanged.

## Intent
Provide a deterministic way to add one order to a single-instrument book. A `GTC` rests when it does not cross, and otherwise matches by price-time priority at the maker's price. An `IOC` matches the same way and cancels any remainder. A `FOK` fills completely or does not change the book. A `PostOnly` rests only when it would not trade. `Cancel` removes a resting order. `Modify` changes its price or its remaining quantity, and matches under the same price-time rules when the new price crosses. A caller can read the best prices, the spread, the depth, one resting order, and the counts without changing the book or the sequence. An add whose time in force is not one of the four is rejected after the three existing checks, and that id is not stored. Tests can ask whether the five book invariants hold, and the same tests run clean under AddressSanitizer and UndefinedBehaviorSanitizer.

Accepted designs: `prototype/limit_order_book_prototype_v1.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/1, `prototype/limit_order_book_prototype_v2.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/3, `prototype/limit_order_book_prototype_v3.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/5, `prototype/limit_order_book_prototype_v4.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/6, and `prototype/limit_order_book_prototype_v5.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/7.

## Story Coverage
- **S1 (GTC price-time matching):** R1, R2, R3, R4, R5, R6, R7, R8, R9
- **S2 (IOC, FOK, and PostOnly):** R10, R11, R12, R13, R14
- **S3 (Cancel and Modify):** R15, R16, R17, R18, R19, R20, R21
- **S4 (Queries, events, and rejections):** R22, R23, R24, R25, R26, R27, R28
- **S5 (Build and sanitizer tests):** R29, R30, R31, R32, R33, R34, R35

## Requirements

### R1 - Command result
A GTC add returns one sequence number and one ordered list of events. The first add returns sequence `1`. Every later add returns a sequence exactly one greater than the previous add. Rejected adds consume a sequence number too. The sequence number is not a field of any event.

### R2 - Reject a zero quantity
If the quantity is `0`, the result is exactly one `Rejected` event with reason `InvalidQuantity`. There is no `Accepted` event and no `Trade`. The book is unchanged. The order id is not recorded as accepted. This check comes before the price check.

### R3 - Reject a non-positive price
If the quantity is greater than `0` and the price is less than or equal to `0`, the result is exactly one `Rejected` event with reason `InvalidPrice`. There is no `Accepted` event and no `Trade`. The book is unchanged. The order id is not recorded as accepted.

### R4 - Reject an id that was already accepted
If the order id has already appeared on an `Accepted` event, including when that order has since filled and left the book, the result is exactly one `Rejected` event with reason `DuplicateOrderId`. The book is unchanged. An id that has only been rejected has not been accepted, and a later valid add may use it.

### R5 - Rest when the order does not cross
If the add is valid and does not cross the opposite side, the event list is exactly one `Accepted` event for that id, side, price, original quantity, and `GTC`. The order rests at the tail of its price level with remaining quantity equal to the original quantity and filled quantity `0`. If that price has no level yet, the add creates one. An empty opposite side does not cross. A buy crosses only when its price is greater than or equal to the best ask. A sell crosses only when its price is less than or equal to the best bid.

### R6 - Match by price, then time, at the maker price
A valid crossing buy matches resting asks while the ask price is less than or equal to the buy price, lowest ask first. A valid crossing sell matches resting bids while the bid price is greater than or equal to the sell price, highest bid first. At one price, the oldest resting order matches first. Each trade's price is the resting order's price, never the incoming order's price. The event list is one `Accepted` event for the original quantity, followed by one `Trade` per fill, in match order. Each `Trade` carries the maker id, the taker id, the taker side, the maker price, the traded quantity, the maker's remaining quantity after that trade, and the taker's remaining quantity after that trade.

### R7 - Remove filled orders and empty levels immediately
The traded quantity is the smaller of the taker's remaining quantity and the maker's remaining quantity. A maker whose remaining quantity reaches `0` is removed before the next fill is considered. A price level with no orders left is removed in that same step. A maker that is only partly filled stays at the head of its level. Its remaining quantity decreases by the traded quantity and its filled quantity increases by the same amount.

### R8 - Rest only a GTC remainder
When matching stops, a taker with remaining quantity greater than `0` is inserted at the tail of its limit price. No event is added after the trades. A taker whose remaining quantity is `0` is not inserted, and `Cancelled` is not emitted. Its filled quantity equals its original quantity.

### R9 - The book is consistent after every add
After every add returns, these facts hold. If both sides have at least one order, the best bid price is strictly less than the best ask price. The best bid is the highest resting bid price, and the best ask is the lowest resting ask price. Every resting order has remaining quantity greater than `0`. Every level has at least one order and a total quantity greater than `0`. A level's total quantity equals the sum of its orders' remaining quantities, and its order count equals the number of orders in it. For every accepted order, filled quantity plus remaining quantity plus cancelled quantity equals the original quantity. In this specification the cancelled quantity is `0`. An order is resting if and only if it sits in a level. The set of accepted ids is exactly the set of ids that have appeared on an `Accepted` event.

### R10 - An IOC matches and cancels any remainder
If the add passes R2, R3, and R4 and the time in force is `IOC`, the event list begins with one `Accepted` event for that id, side, price, original quantity, and `IOC`. The id is then accepted. The order matches by R6 and R7. It is not inserted into a level. If quantity remains after matching, the event list ends with one `Cancelled` event for that id and that remaining quantity, the order's cancelled quantity is that amount, and its remaining quantity is `0`. If nothing remains, no `Cancelled` event is emitted and the cancelled quantity is `0`. Filled quantity is the sum of that order's trades. Filled plus remaining plus cancelled equals the original quantity.

### R11 - A FOK fills completely or not at all
If the add passes R2, R3, and R4 and the time in force is `FOK`, the crossing quantity is fixed before `Accepted` and before any trade or other book change. For a buy it is the sum of the remaining quantities of resting asks at or below the buy price. For a sell it is the sum of the remaining quantities of resting bids at or above the sell price. An empty opposite side has crossing quantity `0`. If that sum is less than the order quantity, the result is exactly one `Rejected` event with reason `FokInsufficientLiquidity`. There is no `Accepted` event and no `Trade`. The book is unchanged. The id is not accepted. If that sum is greater than or equal to the order quantity, the event list begins with `Accepted` for the original quantity and `FOK`, and R6 and R7 fill the whole order. There is no `Cancelled` event. The order does not rest. Its filled quantity equals its original quantity and its cancelled quantity is `0`.

### R12 - A PostOnly rests only when it would not trade
If the add passes R2, R3, and R4 and the time in force is `PostOnly`, the cross check happens before `Accepted` and before any trade. A buy would trade when an ask is resting and the buy price is greater than or equal to the best ask. A sell would trade when a bid is resting and the sell price is less than or equal to the best bid. An empty opposite side would not trade. If it would trade, the result is exactly one `Rejected` event with reason `PostOnlyWouldCross`. There is no `Accepted` event and no `Trade`. The book is unchanged. The id is not accepted. If it would not trade, the result is exactly one `Accepted` event for that id, side, price, original quantity, and `PostOnly`, and the order rests at the tail of its price as in R5. There is no `Trade`. Its filled quantity and cancelled quantity are `0`.

### R13 - S2 adds use the same command result
An `IOC`, `FOK`, or `PostOnly` add returns one sequence number and one ordered list of events, under the same rules as R1. R2, R3, and R4 run first, in that order. A reject from one of them is not `FokInsufficientLiquidity` and not `PostOnlyWouldCross`. One add consumes one sequence, however many events it returns.

### R14 - The book stays consistent after an S2 add
After an `IOC`, `FOK`, or `PostOnly` add returns, R9 holds, except that an `IOC` cancelled quantity is the quantity on its `Cancelled` event, or `0` when that event is absent. A `FOK` and a `PostOnly` have cancelled quantity `0`. An `IOC` is not resting. A `FOK` is not resting. A rejected `FOK` or `PostOnly` is not in the accepted set. An `IOC` id is in the accepted set even when `Cancelled` follows `Accepted`.

### R15 - Cancel a resting order
If `cancel` is called with an id that is resting, the result is exactly one `Cancelled` event for that id and the remaining quantity it had when the command began. The order leaves its FIFO place. Orders ahead of it and behind it keep their relative order. The level total decreases by that remaining quantity. A level with no orders left is removed. The order's cancelled quantity increases by that remaining quantity, its remaining quantity becomes `0`, and its filled quantity stays. The id stays accepted. There is no `Trade` and no `Modified`.

### R16 - Reject a cancel of an id that is not resting
If `cancel` is called with an id that is not resting, the result is exactly one `Rejected` event with reason `UnknownOrderId`. The book is unchanged. This includes an id that was never accepted, an id that was already cancelled, and an id that has filled and left the book.

### R17 - Keep place when a modify does not increase the quantity
If `modify` passes R19, the new price equals the order's resting price, and the new quantity is less than or equal to its current remaining quantity, the order stays in its FIFO place. The only event is `Modified` for that id, the old price, the new price, the old remaining quantity, the new remaining quantity, and priority preserved `true`. There is no `Trade` and no `Cancelled`. Filled quantity stays. If the new quantity is smaller, cancelled quantity increases by the difference and the initial quantity stays. If the new quantity is equal, the quantity fields stay as they are.

### R18 - Lose place when a modify increases the quantity or changes the price
If `modify` passes R19, and either the new price differs from the resting price or the new quantity is greater than the current remaining quantity, priority preserved is `false` and the order leaves its old FIFO place. An old level with no orders left is removed. Before any trade, a smaller new quantity increases cancelled quantity by the difference and leaves the initial quantity unchanged. An equal new quantity leaves those fields unchanged. A greater new quantity increases the initial quantity by the difference and leaves the cancelled quantity unchanged. The `Modified` event reports the old price, the new price, the old remaining quantity, and this new remaining quantity. If the new price does not cross, there is no `Trade` and the order rests at the tail of the new price. If the new price crosses, the amended order matches by R6 and R7. The event list is that one `Modified` event, then one `Trade` per fill. A remainder rests at the tail of the new price with no further event. A full fill does not rest and emits no `Cancelled`. Trades increase filled quantity and decrease remaining quantity. They do not change the initial quantity or the cancelled quantity. A resting `PostOnly` uses this match. It is not rejected with `PostOnlyWouldCross`.

### R19 - Reject a modify before it changes the book
A `modify` takes its sequence number, then checks in this order. If the new quantity is `0`, the result is exactly one `Rejected` event with reason `InvalidQuantity`. Otherwise, if the new price is less than or equal to `0`, the result is exactly one `Rejected` event with reason `InvalidPrice`. Otherwise, if the id is not resting, the result is exactly one `Rejected` event with reason `UnknownOrderId`. The book is unchanged. A new quantity of `0` is not a cancel. These checks apply even when the id is not resting.

### R20 - Cancel and Modify use the same command result
`cancel` and `modify` return one sequence number and one ordered list of events. They share the sequence counter with `add`. The next command returns a sequence exactly one greater than the previous command. A reject still consumes one sequence. One command consumes one sequence, however many events it returns. R1's rule that each add is exactly one greater than the previous add holds when no `cancel` or `modify` runs between those adds.

### R21 - The book stays consistent after Cancel or Modify
After `cancel` or `modify` returns, R9 holds, except that cancelled quantity is not required to be `0`, and the initial quantity of a modified order may be larger than the quantity on its `Accepted` event. Filled quantity plus remaining quantity plus cancelled quantity equals that initial quantity. The accepted set does not gain or lose an id. An id that was cancelled, or that left the book because a modify filled it, is still accepted, so a later add of that id is `DuplicateOrderId`. The order is resting if and only if it sits in a level. If both sides have at least one order, the best bid is strictly below the best ask.

### R22 - A query does not change the book or the sequence
`best_bid`, `best_ask`, `spread`, `depth`, `find_order`, `total_resting_orders`, `bid_level_count`, and `ask_level_count` emit no event and take no sequence number. They do not change a level, the accepted set, or the next command's sequence. R1 still holds when only queries run between two adds: the later add is exactly one greater than the previous add.

### R23 - Best bid and best ask
`best_bid` returns the highest resting bid price, that level's total remaining quantity, and that level's order count. `best_ask` returns the lowest resting ask price, that level's total remaining quantity, and that level's order count. If that side has no resting order, the result is empty. These prices are the best bid and best ask named in R9.

### R24 - Spread
When both sides have at least one resting order, `spread` returns the best ask price minus the best bid price. The difference is an integer number of ticks. If either side has no resting order, `spread` is empty.

### R25 - Depth
`depth` for a side and a maximum level count returns that side's levels from the best price toward worse prices. Each level is its price, its total remaining quantity, and its order count. The result does not include order ids. A maximum of `0` returns no levels. If the side has fewer levels than the maximum, the result contains only the levels that exist.

### R26 - Find a resting order
`find_order` returns empty when the id is not resting. That includes an id that was never accepted, an id that was only rejected, an id that was cancelled, and an id that filled and left the book. When the id is resting, the result is its side, its price, its initial quantity, its remaining quantity, and its filled quantity. The result does not include cancelled quantity.

### R27 - Resting and level counts
`total_resting_orders` is the number of orders sitting in levels. `bid_level_count` is the number of distinct bid prices. `ask_level_count` is the number of distinct ask prices. An empty side has level count `0`.

### R28 - Reject an invalid time in force
If an add passes R2, R3, and R4, and its time in force is not `GTC`, `IOC`, `FOK`, or `PostOnly`, the result is exactly one `Rejected` event with reason `InvalidTimeInForce`. There is no `Accepted` event and no `Trade`. The book is unchanged. The id is not accepted, so a later valid add may use it. This check runs before the FOK size check and before the PostOnly cross check. `cancel` and `modify` do not return `InvalidTimeInForce`.

### R29 - Invariant check result
`check_invariants()` is a public const method on the book. It returns `true` when all five checks in R30 hold, and `false` when any one of them fails. The call takes no sequence, emits no event, and does not change the book, the accepted-order accounting, or the next sequence. A `false` result does not repair the book. Tests assert `true` after each command.

### R30 - The five invariant checks
`check_invariants()` verifies all of the following. The book is uncrossed: if both sides have orders, the best bid price is strictly below the best ask price. Every resting order has remaining quantity greater than `0`, and every level has an order count greater than `0` and a total quantity greater than `0`. For every level, the total quantity equals the sum of the remaining quantities of its orders, and the order count equals the number of orders in that level. For every accepted order, filled quantity plus remaining quantity plus cancelled quantity equals initial quantity. Every resting order is findable by its id, and the resting lookup holds no entry for an id that is not resting.

### R31 - Accounting for every accepted id
Quantity accounting is kept for every accepted id, including an order that has filled or been cancelled. The kept quantities are initial, remaining, filled, and cancelled. A rejected id is not given that accounting. After a fill or a cancel, remaining quantity is `0` and the id is no longer resting. `find_order` still returns empty when the id is not resting, and a resting lookup still omits cancelled quantity.

### R32 - The check runs after every command
The existing story tests and the S5 coverage call `check_invariants()` after every command and assert that the result is `true`. A rejected command still leaves the book able to pass that check. A failed check fails the test. The check is not weakened to obtain a pass.

### R33 - Required cases and the same result twice
The GoogleTest suite covers an empty book, a no-cross rest, an exact fill, a partial fill, a multi-level sweep, FIFO within a level, the maker-price rule, each order type including a failed `FOK` that does not touch the book and a `PostOnly` that rejects when it would cross, cancel of the head, middle, and tail of a level, modify with priority kept, modify with priority lost, a modify that crosses, and every rejection path. The same command sequence produces the same events and the same final book. Matching uses no clock and no randomness.

### R34 - Debug build
The project is ISO C++20 with CMake and the directories `include/`, `src/`, and `tests/`. The Debug build compiles cleanly with `-Wall -Wextra -Wpedantic -Wshadow -Werror`. That Debug build stays in `build/` in the open project folder and does not enable sanitizers.

### R35 - Sanitizer build
A separate build in `build-san/`, beside `build/`, compiles the same library and the same tests with AddressSanitizer and UndefinedBehaviorSanitizer together. That build uses the same warning flags. The sanitizer run is clean. The same commands produce the same events, the same accepted-order accounting, and the same `check_invariants()` results as the Debug build.

## Acceptance Criteria

### AC1 - An empty book rests the first bid
Requirements: R1, R5
Start from an empty book. Add buy `#1` at `100` for `50` as `GTC`. The sequence is `1`. The only event is `Accepted(#1, Buy, 100, 50, GTC)`. The only resting order is `#1` at `100` with remaining `50` and filled `0`. There is no ask.

### AC2 - A second order at the same price joins the tail
Requirements: R5
After AC1's book, add buy `#2` at `100` for `30` as `GTC`. The only event is `Accepted` for `#2`. At price `100` the order is `#1` then `#2`.

### AC3 - A higher bid becomes the best bid
Requirements: R5, R9
After AC2's book, add buy `#3` at `102` for `20` as `GTC`. The best bid price is `102` and that level contains only `#3`. Price `100` is unchanged: `#1` then `#2`.

### AC4 - A sell above the best bid rests
Requirements: R5, R9
After AC3's book, add sell `#4` at `105` for `40` as `GTC`. There is no `Trade`. `#4` rests alone at `105`. The best bid is still `102` and the best ask is `105`.

### AC5 - A crossing sell sweeps two bid levels at maker prices
Requirements: R6, R7, R8, R9
After AC4's book, add sell `#5` at `99` for `60` as `GTC`. The events, in order, are:
- `Accepted(#5, Sell, 99, 60, GTC)`
- `Trade(maker #3, taker #5, Sell, price 102, qty 20, maker remaining 0, taker remaining 40)`
- `Trade(maker #1, taker #5, Sell, price 100, qty 40, maker remaining 10, taker remaining 0)`

There is no `Cancelled` event. `#5` is not resting. `#3` is not resting and price `102` has no level. At `100` the orders are `#1` with remaining `10`, then `#2` with remaining `30`. `#4` still rests at `105` for `40`. The best bid `100` is below the best ask `105`.

### AC6 - A zero quantity does not change the book
Requirements: R1, R2
After AC5's book, add any id with quantity `0` and a positive price. The sequence is `6`. The only event is `Rejected` with `InvalidQuantity`. The resting book is the same as at the end of AC5.

### AC7 - A non-positive price does not accept the id
Requirements: R1, R3
From an empty book, add buy `#9` at price `0` for `10` as `GTC`. The only event is `Rejected` with `InvalidPrice`. `#9` is not accepted.

### AC8 - A rejected id can be added later
Requirements: R3, R4, R5
After AC7, add buy `#9` at `100` for `10` as `GTC`. The only event is `Accepted` for `#9`, and `#9` rests at `100`.

### AC9 - An accepted id cannot be added again
Requirements: R4
After AC5's book, add `#1` again as a valid GTC. The only event is `Rejected` with `DuplicateOrderId`, and the book is unchanged. Separately, add `#5` again as a valid GTC. The only event is `Rejected` with `DuplicateOrderId`, even though `#5` is not resting.

### AC10 - Sequences have no gaps
Requirements: R1
The six adds in AC1 through AC6, run in that order on one book, return sequences `1` through `6`. The rejected add is `6`, not a repeated `5`.

### AC11 - Partial and full fills keep quantity accounting
Requirements: R7, R8, R9
After AC5, `#1` has filled `40` and remaining `10`. `#2` has filled `0` and remaining `30`. `#4` has filled `0` and remaining `40`. `#3` and `#5` are not resting. For each of the five accepted orders, filled plus remaining plus cancelled equals the original quantity, and cancelled is `0`.

### AC12 - The same adds produce the same result
Requirements: R1, R6, R9
Running AC1 through AC5 twice from an empty book produces the same events, the same sequences, and the same resting book both times.

### AC13 - An IOC takes one level and cancels the rest
Requirements: R6, R7, R10, R13
Start from an empty book. Add sell `#1` at `100` for `20` as `GTC`, then sell `#2` at `105` for `40` as `GTC`. The best ask is `100`. Then add buy `#3` at `100` for `50` as `IOC`. The sequence is `3`. The events, in order, are:
- `Accepted(#3, Buy, 100, 50, IOC)`
- `Trade(maker #1, taker #3, Buy, price 100, qty 20, maker remaining 0, taker remaining 30)`
- `Cancelled(#3, 30)`

`#3` is not resting. Price `100` has no level. `#2` still rests at `105` for `40`. `#3` has filled `20`, remaining `0`, and cancelled `30`.

### AC14 - A FOK larger than the crossing size does not trade
Requirements: R11, R13
After AC13's book, add buy `#4` at `105` for `50` as `FOK`. The sequence is `4`. The only event is `Rejected` with `FokInsufficientLiquidity`. There is no `Trade`. `#2` still rests at `105` for `40`. `#4` is not accepted.

### AC15 - A FOK equal to the crossing size fills and leaves nothing
Requirements: R6, R7, R11
After AC14's book, add buy `#5` at `105` for `40` as `FOK`. The sequence is `5`. The events, in order, are:
- `Accepted(#5, Buy, 105, 40, FOK)`
- `Trade(maker #2, taker #5, Buy, price 105, qty 40, maker remaining 0, taker remaining 0)`

There is no `Cancelled` event. The book has no resting order. `#5` is not resting. `#5` has filled `40` and cancelled `0`.

### AC16 - A PostOnly on an empty book rests
Requirements: R5, R12
After AC15's book, add sell `#6` at `110` for `15` as `PostOnly`. The sequence is `6`. The only event is `Accepted(#6, Sell, 110, 15, PostOnly)`. There is no `Trade`. `#6` rests alone at `110` with remaining `15`, filled `0`, and cancelled `0`.

### AC17 - A PostOnly at the best ask is rejected
Requirements: R12, R13
After AC16's book, add buy `#7` at `110` for `10` as `PostOnly`. The sequence is `7`. The only event is `Rejected` with `PostOnlyWouldCross`. There is no `Trade`. `#6` is unchanged. `#7` is not accepted.

### AC18 - An IOC that crosses nothing is accepted and fully cancelled
Requirements: R10, R14
After AC17's book, add buy `#8` at `100` for `12` as `IOC`. The sequence is `8`. The events, in order, are `Accepted(#8, Buy, 100, 12, IOC)` and `Cancelled(#8, 12)`. There is no `Trade`. `#8` is not resting. `#6` still rests at `110` for `15`. `#8` has filled `0`, remaining `0`, and cancelled `12`.

### AC19 - A complete IOC fill emits no Cancelled
Requirements: R10, R14
Start from an empty book. Add sell `#1` at `100` for `20` as `GTC`, then buy `#2` at `100` for `20` as `IOC`. The events for `#2` are `Accepted(#2, Buy, 100, 20, IOC)` and one `Trade` of `20` at `100` with maker remaining `0` and taker remaining `0`. There is no `Cancelled` event. Neither order is resting. Price `100` has no level.

### AC20 - An IOC sweeps two ask prices and cancels what is left
Requirements: R6, R7, R10
Start from an empty book. Add sell `#1` at `100` for `20` as `GTC`, then sell `#2` at `101` for `20` as `GTC`, then buy `#3` at `101` for `50` as `IOC`. The events for `#3`, in order, are:
- `Accepted(#3, Buy, 101, 50, IOC)`
- `Trade(maker #1, taker #3, Buy, price 100, qty 20, maker remaining 0, taker remaining 30)`
- `Trade(maker #2, taker #3, Buy, price 101, qty 20, maker remaining 0, taker remaining 10)`
- `Cancelled(#3, 10)`

`#3` is not resting. Prices `100` and `101` have no level.

### AC21 - A FOK smaller than the level leaves the maker in place
Requirements: R6, R7, R11
Start from an empty book. Add sell `#1` at `100` for `30` as `GTC`, then buy `#2` at `100` for `10` as `FOK`. The events for `#2` are `Accepted(#2, Buy, 100, 10, FOK)` and one `Trade` of `10` at `100` with maker remaining `20` and taker remaining `0`. There is no `Cancelled` event. `#1` still rests at the head of `100` with remaining `20` and filled `10`. `#2` is not resting.

### AC22 - A FOK on an empty book is rejected
Requirements: R11, R13
Start from an empty book. Add buy `#1` at `100` for `10` as `FOK`. The sequence is `1`. The only event is `Rejected` with `FokInsufficientLiquidity`. There is no resting order. `#1` is not accepted.

### AC23 - A PostOnly joins the tail of its price
Requirements: R5, R12
Start from an empty book. Add buy `#1` at `100` for `10` as `GTC`, then buy `#2` at `100` for `5` as `PostOnly`. The only event for `#2` is `Accepted(#2, Buy, 100, 5, PostOnly)`. There is no `Trade`. At `100` the order is `#1` then `#2`.

### AC24 - A PostOnly sell at the best bid is rejected
Requirements: R12
Start from an empty book. Add buy `#1` at `100` for `10` as `GTC`, then sell `#2` at `100` for `10` as `PostOnly`. The only event for `#2` is `Rejected` with `PostOnlyWouldCross`. `#1` still rests at `100` for `10`. `#2` is not accepted.

### AC25 - An IOC sell cancels what the bids do not take
Requirements: R6, R10
Start from an empty book. Add buy `#1` at `100` for `20` as `GTC`, then sell `#2` at `100` for `50` as `IOC`. The events for `#2`, in order, are `Accepted(#2, Sell, 100, 50, IOC)`, a `Trade` of `20` at `100` with maker remaining `0` and taker remaining `30`, and `Cancelled(#2, 30)`. `#2` is not resting. Price `100` has no bid.

### AC26 - The three rejects still come before an IOC, FOK, or PostOnly result
Requirements: R2, R3, R4, R13
Start from an empty book. Add buy `#1` at `100` for `0` as `IOC`. The only event is `Rejected` with `InvalidQuantity`, and `#1` is not accepted. Add buy `#2` at price `0` for `10` as `IOC`. The only event is `Rejected` with `InvalidPrice`. Separately, after AC18's book, add `#8` again as a valid `IOC`. The only event is `Rejected` with `DuplicateOrderId`, and `#6` is unchanged. Separately, after AC15's book, add `#5` again as a valid `FOK`. The only event is `Rejected` with `DuplicateOrderId`, and the book stays empty.

### AC27 - A cancelled IOC id and a filled FOK id stay accepted
Requirements: R4, R10, R11, R14
After AC18, `#8` is not resting and a later add of `#8` is `DuplicateOrderId`. After AC15, `#5` is not resting and a later add of `#5` is `DuplicateOrderId`. `#4` from AC14 and `#7` from AC17 are not accepted, so those ids are not duplicates merely because they were rejected.

### AC28 - The S2 trace has no sequence gaps
Requirements: R1, R13
The eight adds in AC13 through AC18, run in that order on one book, return sequences `1` through `8`.

### AC29 - The same S2 adds produce the same result
Requirements: R13, R14
Running AC13 through AC18 twice from an empty book produces the same events, the same sequences, and the same resting book both times.

### AC30 - Cancel the tail of a level
Requirements: R15, R20
Start from an empty book. Add buy `#1` at `100` for `50` as `GTC`, buy `#2` at `100` for `30` as `GTC`, and buy `#3` at `100` for `20` as `GTC`. Their sequences are `1`, `2`, and `3`, and each result is only `Accepted`. Cancel `#3`. The sequence is `4`. The only event is `Cancelled(#3, 20)`. Level `100` is `#1` then `#2`. `#3` is not resting. `#3` has filled `0`, remaining `0`, cancelled `20`, and initial `20`. `#3` is accepted.

### AC31 - Cancel the middle of a level
Requirements: R15
After AC30, add buy `#4` at `100` for `10` as `GTC`. The sequence is `5`. Cancel `#2`. The sequence is `6`. The only event is `Cancelled(#2, 30)`. Level `100` is `#1` then `#4`. `#2` is not resting and is accepted.

### AC32 - Cancel the head of a level
Requirements: R15
After AC31, cancel `#1`. The sequence is `7`. The only event is `Cancelled(#1, 50)`. Level `100` is `#4` with remaining `10`, filled `0`, and cancelled `0`. Price `100` still has a level.

### AC33 - A modify that changes nothing keeps place
Requirements: R17, R20
After AC32, modify `#4` to price `100` and quantity `10`. The sequence is `8`. The only event is `Modified(#4, 100, 100, 10, 10, true)`. `#4` is still the only order at `100`. Filled, remaining, cancelled, and initial stay `0`, `10`, `0`, and `10`.

### AC34 - A smaller quantity at the same price keeps place
Requirements: R17
After AC33, modify `#4` to price `100` and quantity `6`. The sequence is `9`. The only event is `Modified(#4, 100, 100, 10, 6, true)`. `#4` is still the only order at `100`. Filled is `0`, remaining is `6`, cancelled is `4`, and initial is `10`.

### AC35 - A larger quantity at the same price loses place
Requirements: R18
After AC34, add buy `#5` at `100` for `15` as `GTC`. The sequence is `10`. Level `100` is `#4` then `#5`. Modify `#4` to price `100` and quantity `9`. The sequence is `11`. The only event is `Modified(#4, 100, 100, 6, 9, false)`. Level `100` is `#5` remaining `15`, then `#4` remaining `9`. `#4` has filled `0`, cancelled `4`, and initial `13`.

### AC36 - A new price that does not cross rests at the tail
Requirements: R18
After AC35, modify `#5` to price `99` and quantity `15`. The sequence is `12`. The only event is `Modified(#5, 100, 99, 15, 15, false)`. There is no `Trade`. `#5` rests alone at `99` with remaining `15`, filled `0`, and cancelled `0`. Bid `100` is only `#4` remaining `9`.

### AC37 - A crossing modify fills and emits no Cancelled
Requirements: R18, R6, R7
After AC36, add sell `#6` at `105` for `40` as `GTC`. The sequence is `13`. There is no `Trade`. Modify `#5` to price `105` and quantity `15`. The sequence is `14`. The events, in order, are `Modified(#5, 99, 105, 15, 15, false)` and one `Trade` of `15` at `105` against `#6`, with maker remaining `25` and taker remaining `0`. There is no `Cancelled`. `#5` is not resting. `#5` has filled `15`, remaining `0`, cancelled `0`, and initial `15`. Bid `100` is still `#4` remaining `9`.

### AC38 - A smaller quantity at a crossing price trades the new size
Requirements: R17, R18
After AC37, modify `#4` to price `105` and quantity `4`. The sequence is `15`. The events, in order, are `Modified(#4, 100, 105, 9, 4, false)` and one `Trade` of `4` at `105` against `#6`, with maker remaining `21` and taker remaining `0`. There is no `Cancelled`. There is no bid. `#4` has filled `4`, remaining `0`, cancelled `9`, and initial `13`. `#6` rests at `105` for `21`.

### AC39 - Modify checks run in order
Requirements: R19, R20
After AC38, modify `#4` to price `100` and quantity `0`. The sequence is `16`. The only event is `Rejected` with `InvalidQuantity`. Modify `#4` to price `0` and quantity `5`. The sequence is `17`. The only event is `Rejected` with `InvalidPrice`. Modify `#4` to price `100` and quantity `5`. The sequence is `18`. The only event is `Rejected` with `UnknownOrderId`. After each of these, `#6` still rests at `105` for `21`.

### AC40 - Cancel rejects an id that is not resting
Requirements: R16
After AC39, cancel `#4`. The sequence is `19`. The only event is `Rejected` with `UnknownOrderId`. Cancel `#99`. The sequence is `20`. The only event is `Rejected` with `UnknownOrderId`. `#6` still rests at `105` for `21`.

### AC41 - A zero modify quantity wins over the price and the id
Requirements: R19
Start from an empty book. Modify `#7` to price `100` and quantity `0`. The sequence is `1`. The only event is `Rejected` with `InvalidQuantity`. `#7` is not accepted. Modify `#7` to price `0` and quantity `5`. The sequence is `2`. The only event is `Rejected` with `InvalidPrice`. The book stays empty.

### AC42 - A resting PostOnly that is modified onto the opposite side matches
Requirements: R18
After AC40, add sell `#10` at `110` for `10` as `PostOnly`. The sequence is `21`. The only event is `Accepted`. Asks are `#6` at `105` for `21`, then `#10` at `110` for `10`. Add buy `#11` at `100` for `10` as `GTC`. The sequence is `22`. The only event is `Accepted`. `#11` rests at `100`. There is no `Trade`. Modify `#10` to price `100` and quantity `10`. The sequence is `23`. The events, in order, are `Modified(#10, 110, 100, 10, 10, false)` and one `Trade` of `10` at `100` against `#11`, with maker remaining `0` and taker remaining `0`. There is no `Cancelled`. The reason is not `PostOnlyWouldCross`. `#10` is not resting. `#10` has filled `10`, remaining `0`, and cancelled `0`. There is no bid. `#6` still rests at `105` for `21`.

### AC43 - A crossing modify rests what the other side does not take
Requirements: R18, R21
Start from an empty book. Add buy `#1` at `100` for `10` as `GTC`, then sell `#2` at `105` for `10` as `GTC`. Modify `#1` to price `105` and quantity `25`. The sequence is `3`. The events, in order, are `Modified(#1, 100, 105, 10, 25, false)` and one `Trade` of `10` at `105` against `#2`, with maker remaining `0` and taker remaining `15`. There is no `Cancelled`. Price `100` has no bid. `#1` rests alone at `105` with remaining `15` and filled `10`. `#1` has cancelled `0` and initial `25`. `#2` is not resting.

### AC44 - The same S3 commands produce the same result
Requirements: R20, R21
Running the commands of AC30 through AC42 twice, each time from an empty book, produces the same events, the same sequences, and the same resting book both times.

### AC45 - A cancelled id stays accepted
Requirements: R4, R15, R21
Separately, after AC30's book, add `#3` again at `100` for `10` as `GTC`. The sequence is `5`. The only event is `Rejected` with `DuplicateOrderId`. Level `100` is still `#1` then `#2`.

### AC46 - An empty book has nothing to read
Requirements: R22, R23, R24, R25, R26, R27
Start from an empty book. `best_bid` is empty. `best_ask` is empty. `spread` is empty. `depth` of one bid level has no levels. `depth` of one ask level has no levels. Resting orders are `0`. Bid levels are `0`. Ask levels are `0`. `find_order` of `#1` is empty. The next add is still sequence `1`.

### AC47 - One resting bid is the whole best bid
Requirements: R22, R23, R26, R27
After AC1, `best_bid` is price `100`, total `50`, and count `1`. `best_ask` is empty. `spread` is empty. Resting orders are `1`. Bid levels are `1`. Ask levels are `0`. `find_order` of `#1` is Buy, price `100`, initial `50`, remaining `50`, and filled `0`. The next add is still sequence `2`.

### AC48 - Both sides expose the spread and clipped depth
Requirements: R22, R23, R24, R25, R27
Start from an empty book. Add buy `#1` at `100` for `50` as `GTC`, buy `#2` at `100` for `30` as `GTC`, buy `#3` at `102` for `20` as `GTC`, and sell `#4` at `105` for `40` as `GTC`. Their sequences are `1`, `2`, `3`, and `4`, and each result is only `Accepted`. `best_bid` is price `102`, total `20`, and count `1`. `best_ask` is price `105`, total `40`, and count `1`. `spread` is `3`. Resting orders are `4`. Bid levels are `2`. Ask levels are `1`. `depth` of two bid levels is price `102`, total `20`, count `1`, then price `100`, total `80`, count `2`, and neither level carries order ids. `depth` of zero bid levels has no levels. `depth` of five bid levels is those same two levels. `depth` of five ask levels is price `105`, total `40`, count `1`. The book is unchanged by those reads. The next command is still sequence `5`.

### AC49 - Find omits cancelled quantity
Requirements: R26, R23, R25
After AC48, modify `#1` to price `100` and quantity `40`. The sequence is `5`. The only event is `Modified(#1, 100, 100, 50, 40, true)`. `find_order` of `#1` is Buy, price `100`, initial `50`, remaining `40`, and filled `0`. That result does not include the cancelled quantity `10`. `best_bid` stays price `102`, total `20`, count `1`. `depth` of two bid levels is price `102`, total `20`, count `1`, then price `100`, total `70`, count `2`.

### AC50 - A zero quantity wins over an invalid time in force
Requirements: R2, R28
After AC49, add buy `#5` at `100` for `0` with a time in force other than `GTC`, `IOC`, `FOK`, or `PostOnly`. The sequence is `6`. The only event is `Rejected` with `InvalidQuantity`. The reason is not `InvalidTimeInForce`. `#5` is not accepted. `best_bid` stays price `102`, total `20`, count `1`.

### AC51 - A non-positive price wins over an invalid time in force
Requirements: R3, R28
After AC50, add buy `#5` at price `0` for `10` with a time in force other than `GTC`, `IOC`, `FOK`, or `PostOnly`. The sequence is `7`. The only event is `Rejected` with `InvalidPrice`. `#5` is not accepted.

### AC52 - A duplicate id wins over an invalid time in force
Requirements: R4, R28
After AC51, add `#1` again at `100` for `10` with a time in force other than `GTC`, `IOC`, `FOK`, or `PostOnly`. The sequence is `8`. The only event is `Rejected` with `DuplicateOrderId`. The reason is not `InvalidTimeInForce`. `find_order` of `#1` is still Buy, price `100`, initial `50`, remaining `40`, and filled `0`.

### AC53 - An invalid time in force does not store the id
Requirements: R28, R22, R26
After AC52, add buy `#8` at `100` for `10` with a time in force other than `GTC`, `IOC`, `FOK`, or `PostOnly`. The sequence is `9`. The only event is `Rejected` with `InvalidTimeInForce`. `find_order` of `#8` is empty. `best_bid` stays price `102`, total `20`, count `1`. Add buy `#8` at `100` for `10` as `GTC`. The sequence is `10`. The only event is `Accepted`. Bid `100` is `#1` remaining `40`, then `#2` remaining `30`, then `#8` remaining `10`. That level's total is `80` and its count is `3`.

### AC54 - A cancelled id is not found
Requirements: R16, R22, R26, R27
After AC53, cancel `#2`. The sequence is `11`. The only event is `Cancelled(#2, 30)`. `find_order` of `#2` is empty. Bid `100` is `#1` remaining `40`, then `#8` remaining `10`. That level's total is `50` and its count is `2`. Add `#2` again at `100` for `10` as `GTC`. The sequence is `12`. The only event is `Rejected` with `DuplicateOrderId`. `find_order` of `#2` stays empty. Resting orders are `4`. Bid levels are `2`. Ask levels are `1`. `spread` is `3`.

### AC55 - A filled id is not found
Requirements: R4, R26
Start from an empty book. Add buy `#1` at `100` for `10` as `GTC`, then sell `#2` at `100` for `10` as `GTC`. After sequence `2` the book is empty. `find_order` of `#1` is empty. `find_order` of `#2` is empty. Add `#1` again at `100` for `10` as `GTC`. The sequence is `3`. The only event is `Rejected` with `DuplicateOrderId`. The book stays empty.

### AC56 - The same S4 commands and queries produce the same result
Requirements: R22, R28
Running the commands and queries of AC48 through AC54 twice, each time from an empty book, produces the same events, the same sequences, the same query results, and the same resting book both times.

### AC57 - An empty book passes the invariant check
Requirements: R29, R30
Start from an empty book. `check_invariants()` returns `true`. Calling it again still returns `true`. The next add is still sequence `1`.

### AC58 - A resting order keeps its accounting and passes the check
Requirements: R29, R30, R31, R32
After AC57, add buy `#1` at `100` for `50` as `GTC`. The sequence is `1`. The only event is `Accepted`. `#1` rests with initial `50`, remaining `50`, filled `0`, and cancelled `0`. `find_order` of `#1` is Buy, price `100`, initial `50`, remaining `50`, and filled `0`. `check_invariants()` returns `true`. Add buy `#2` at `100` for `30` as `GTC`. The sequence is `2`. The only event is `Accepted`. Level `100` is `#1` then `#2`. `#2` has initial `30`, remaining `30`, filled `0`, and cancelled `0`. `check_invariants()` returns `true`. The next command is sequence `3`.

### AC59 - A cancelled order keeps its accounting and is not found
Requirements: R29, R30, R31, R32
After AC58, cancel `#1`. The sequence is `3`. The only event is `Cancelled(#1, 50)`. `find_order` of `#1` is empty. `#1` keeps initial `50`, remaining `0`, filled `0`, and cancelled `50`. `#2` still rests. `check_invariants()` returns `true`.

### AC60 - A filled order keeps its accounting and the empty book passes the check
Requirements: R29, R30, R31, R32
After AC59, sell `#3` at `100` for `30` as `GTC`. The sequence is `4`. The events are `Accepted` for `#3`, then one `Trade` of `30` at `100` against `#2`. The book is empty. `#2` keeps initial `30`, remaining `0`, filled `30`, and cancelled `0`. `#3` keeps initial `30`, remaining `0`, filled `30`, and cancelled `0`. `find_order` of `#2` is empty. `find_order` of `#3` is empty. `check_invariants()` returns `true`.

### AC61 - A duplicate reject leaves the accounting unchanged
Requirements: R29, R31, R32
After AC60, add buy `#1` at `100` for `10` as `GTC`. The sequence is `5`. The only event is `Rejected` with `DuplicateOrderId`. The accounting of `#1`, `#2`, and `#3` is unchanged. `find_order` of `#1` stays empty. `check_invariants()` returns `true`.

### AC62 - A zero-quantity reject does not start accounting
Requirements: R29, R31, R32
After AC61, add buy `#4` at `100` for `0` as `GTC`. The sequence is `6`. The only event is `Rejected` with `InvalidQuantity`. `#4` has no accepted-order accounting. `find_order` of `#4` is empty. `check_invariants()` returns `true`. The next command is sequence `7`.

### AC63 - The same invariant trace produces the same result
Requirements: R29, R32, R33
Running the commands of AC57 through AC62 twice, each time from an empty book, produces the same events, the same sequences, the same `find_order` results, and the same `check_invariants()` results both times.

### AC64 - The required cases call the check after every command
Requirements: R32, R33
The GoogleTest suite covers each case named in R33. After every command in those cases, and after every command in the existing story tests, the test calls `check_invariants()` and asserts `true`.

### AC65 - The Debug build is clean and has no sanitizers
Requirements: R34
The Debug build in `build/` compiles the library and the tests as C++20 with `-Wall -Wextra -Wpedantic -Wshadow -Werror`. That build does not enable AddressSanitizer or UndefinedBehaviorSanitizer. The tests in that build pass.

### AC66 - The sanitizer build is clean and matches the Debug result
Requirements: R33, R35
The build in `build-san/` compiles the same tests with AddressSanitizer and UndefinedBehaviorSanitizer together, and with the same warning flags. That run is clean. The commands of AC57 through AC62 produce the same events, the same sequences, the same accounting, and the same `check_invariants()` results as the Debug build.

## Constraints
- One instrument. One caller thread. The caller waits until `add`, `cancel`, `modify`, a query, or `check_invariants()` returns. No network, lock, queue, or second thread. A query returns a copy and does not hand back a view into the book.
- `Price` is an `int64_t` tick and must be greater than `0` to rest or match. `Quantity` is a `uint64_t` and must be greater than `0` to rest or match. No `float` or `double` is used for either.
- `OrderId` is a caller-supplied `uint64_t`. `Side` is `Buy` or `Sell`. This specification uses time in force `GTC`, `IOC`, `FOK`, and `PostOnly`.
- The accepted prototype places bids in a price map ordered highest first, asks in a price map ordered lowest first, and orders at one price in a FIFO list, with a resting lookup and an accepted-order ledger of initial, remaining, filled, and cancelled. Those structures are the reference layout. A test judges the observable book, the events, and the invariant result, not the container type names.
- Matching uses no clock and no random source.
- The first command on a new book has sequence `1`, as R1 and R20 state. The user approved that starting value for adds. S3 and S4 use the same counter. A query does not use it. `check_invariants()` does not use it.
- The Debug build stays in `build/`. The sanitizer build is `build-san/` beside it.

## Out of Scope
- `Market` orders.
- An `IOC` remainder uses the `Cancelled` event. That remainder is not the `Cancel` command.
- A public query that returns cancelled quantity, or that returns a filled or cancelled order.
- Custom allocators, protocol parsers, networking, threads, iceberg and stop orders, self-trade prevention, auctions, multiple instruments, and benchmarks.

## Unresolved Ambiguities (if any)
- None. The user approved S5 with this text.
