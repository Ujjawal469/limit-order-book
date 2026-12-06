# Specification: S1 GTC Price-Time Matching

## Status
APPROVED

The user approved this specification, including S2. R1–R9 and AC1–AC12 were already approved and are unchanged.

## Intent
Provide a deterministic way to add one order to a single-instrument book. A `GTC` rests when it does not cross, and otherwise matches by price-time priority at the maker's price. An `IOC` matches the same way and cancels any remainder. A `FOK` fills completely or does not change the book. A `PostOnly` rests only when it would not trade.

Accepted designs: `prototype/limit_order_book_prototype_v1.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/1, and `prototype/limit_order_book_prototype_v2.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/3.

## Story Coverage
- **S1 (GTC price-time matching):** R1, R2, R3, R4, R5, R6, R7, R8, R9
- **S2 (IOC, FOK, and PostOnly):** R10, R11, R12, R13, R14

S3, S4, and S5 have no accepted prototype, so they have no requirement ids in this draft.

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

## Constraints
- One instrument. One caller thread. The caller waits until the add returns. No network, lock, queue, or second thread.
- `Price` is an `int64_t` tick and must be greater than `0` to rest or match. `Quantity` is a `uint64_t` and must be greater than `0` to rest or match. No `float` or `double` is used for either.
- `OrderId` is a caller-supplied `uint64_t`. `Side` is `Buy` or `Sell`. This specification uses time in force `GTC`, `IOC`, `FOK`, and `PostOnly`.
- The accepted prototype places bids in a price map ordered highest first, asks in a price map ordered lowest first, and orders at one price in a FIFO list, with a resting lookup and a set of accepted ids. Those structures are the reference layout. A test judges the observable book and the events, not the container type names.
- Matching uses no clock and no random source.
- The first add's sequence is `1`, as R1 states. The user approved that starting value with this specification.

## Out of Scope
- `Market` orders.
- The `Cancel` command and `Modify`, including a modify that changes nothing. An `IOC` remainder uses the `Cancelled` event. That is not the `Cancel` command.
- The read-only query API: best bid, best ask, spread, depth, and find-by-id. This draft states the book that those queries must later observe. It does not specify their signatures.
- `InvalidTimeInForce` and any time in force other than `GTC`, `IOC`, `FOK`, and `PostOnly`.
- Custom allocators, protocol parsers, networking, threads, iceberg and stop orders, self-trade prevention, auctions, multiple instruments, and benchmarks.
- S3, S4, and S5. They need their own accepted prototype before they are specified.

## Unresolved Ambiguities (if any)
- None in S2. R1–R9 and AC1–AC12 remain the previously approved S1 text, including sequence `1`. S2 is ready for review.
