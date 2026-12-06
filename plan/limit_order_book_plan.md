# Implementation Plan: S2 trace, ST7

## Scope
- Specification: `specify/limit_order_book_spec.md` (`APPROVED`)
- Sub-Tasks: `specify/limit_order_book_subtasks.md`
- This update plans **ST7 only**: R4, R13, and R14 for the eight-add trace.
- ST1 through ST6 are already implemented. `/verify` on 6 Dec 2026 recorded `PASS` for R1–R14 and AC1–AC29, including this trace, from a one-off program that is not in the repository.
- The gap is the permanent test. `OrderBook::add` already keeps an accepted id after an IOC cancel and after a FOK fill, leaves a rejected FOK or PostOnly id unused, and returns one sequence per add. ST7 does not add a branch, a reject reason, or a query.
- ST7 adds `tests/st7_trace.cpp` for AC27, AC28, and AC29. AC28 is the sequence list inside the same eight adds that AC29 repeats.
- No `Cancel` command, no `Modify`, and no query API. Tests keep using `best_bid`, `best_ask`, and `level_at`.

## R1 - Command result (Sub-Task: ST1)

### Files
- `src/order_book.cpp`
- `tests/st3_match.cpp`

### Changes
- Already implemented. One `add` still takes one sequence before any reject or match. A match does not take another sequence. The sequence stays on the result, not on `Accepted` or `Trade`.
- ST3 does not change that assignment.

### Tests
- Existing sequence tests stay.
- AC10, in `tests/st3_match.cpp`: AC1 through AC6 on one book return sequences `1` through `6`. The quantity-`0` add is `6`.

### Verification
- `ctest --test-dir build --output-on-failure -R 'st1|st2|st3'`

## R2 - Reject a zero quantity (Sub-Task: ST1)

### Files
- `src/order_book.cpp`
- `tests/st3_match.cpp`

### Changes
- Already implemented. Quantity `0` is still the first check. It does not match and does not change a resting order.
- ST3 does not move this check.

### Tests
- Existing zero-quantity tests stay.
- AC6: after AC5's book, one add with quantity `0` and a positive price returns only `InvalidQuantity`. The levels are the AC5 book: no level at `102`, bid `100` is `#1` remaining `10` then `#2` remaining `30`, and `#4` remains at `105`.

### Verification
- `ctest --test-dir build --output-on-failure -R 'st1|st3'`

## R3 - Reject a non-positive price (Sub-Task: ST1)

### Files
- `src/order_book.cpp`
- `tests/st1_rejects.cpp`
- `tests/st2_rest.cpp`

### Changes
- Already implemented. ST3 does not change this check and does not match a non-positive price.

### Tests
- Existing AC7 and AC8 tests stay. No new price-reject test is required for the match.

### Verification
- `ctest --test-dir build --output-on-failure -R 'st1|st2'`

## R4 - Reject an id that was already accepted (Sub-Task: ST1)

### Files
- `src/order_book.cpp`
- `tests/st3_match.cpp`

### Changes
- A valid add inserts the id when it emits `Accepted`, including an add that then fully fills and does not rest.
- A fill removes the order from its level and from the resting index. It does not remove the id from the accepted set.
- The duplicate check stays after the quantity and price checks and before any match. A duplicate does not trade and does not change the book.

### Tests
- Existing resting-id test stays.
- AC9, after AC5's book. Add `#1` again as a valid `GTC`. The only event is `DuplicateOrderId`, and the book is unchanged. Separately, add `#5` again as a valid `GTC`. The only event is `DuplicateOrderId`, and `#5` is still not resting.

### Verification
- `ctest --test-dir build --output-on-failure -R st3`

## R5 - Rest when the order does not cross (Sub-Task: ST2)

### Files
- `src/order_book.cpp`
- `tests/st2_rest.cpp`

### Changes
- A valid add always emits `Accepted` first. The match step then runs. When the opposite side is empty, or the prices do not meet, the loop trades nothing and the whole remaining quantity rests at the tail, which is the current R5 result for a `GTC`.
- ST4 does not rest an `IOC`. ST5 does not rest a `FOK`. ST6 rests a `PostOnly` only when it would not trade. A crossing `PostOnly` is rejected and does not rest.
- ST2's tests stay the guard that a non-crossing `GTC` still does not trade.

### Tests
- Existing `tests/st2_rest.cpp` stays, including AC1–AC4, AC8, and the buy at `104` below the ask at `105`.

### Verification
- `ctest --test-dir build --output-on-failure -R st2`

## R6 - Match by price, then time, at the maker price (Sub-Task: ST3)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `tests/st3_match.cpp`
- `CMakeLists.txt`

### Changes
- Replace the crossing return. After the three reject checks, emit one `Accepted` for the id, side, price, original quantity, and the caller's `GTC`, and insert the id.
- Match while the taker still has remaining quantity and the opposite side is at or through the limit. A buy matches asks at or below its price, lowest ask first. A sell matches bids at or above its price, highest bid first. At one price the oldest order, the head of that level, matches first.
- Each fill appends one `Trade`: maker id, taker id, taker side, the maker's price, the traded quantity, the maker's remaining quantity after the fill, and the taker's remaining quantity after the fill. The trade price is the resting price.
- The event order is `Accepted`, then the trades in match order. Matching uses the price-map order and the FIFO list. It does not read a clock or a random source.
- `tests/st3_match.cpp` is a new GoogleTest file, registered as ctest name `st3`. The library and this binary keep `-Wall -Wextra -Wpedantic -Wshadow -Werror`.

### Tests
- AC5: after AC4, sell `#5` at `99` for `60`. The events are exactly `Accepted(#5, Sell, 99, 60, GTC)`, then `Trade` maker `#3` at price `102` for `20` with maker remaining `0` and taker remaining `40`, then `Trade` maker `#1` at price `100` for `40` with maker remaining `10` and taker remaining `0`.
- One crossing buy against two ask prices. It takes the lower ask first, each trade uses that ask's price, and a trade at the buy's own price happens only when that price is also the maker's price.
- One sell whose price equals the best bid. It trades at that bid price.

### Verification
- `cmake --build build`
- `ctest --test-dir build --output-on-failure -R st3`

## R7 - Remove filled orders and empty levels immediately (Sub-Task: ST3)

### Files
- `src/order_book.cpp`
- `tests/st3_match.cpp`

### Changes
- The traded quantity is the smaller of the taker's remaining quantity and the maker's remaining quantity. Both are integer quantities.
- Subtract that quantity from both remaining fields, add it to both filled fields, and subtract it from the level total.
- A maker whose remaining quantity is then `0` is removed from the head of the level and from the resting index before the next fill. Its id stays accepted. If the level's list is empty, erase that price in the same step. The stored count stays equal to the number of orders left.
- A maker with remaining quantity still above `0` stays at the head. The next order at that price stays behind it.

### Tests
- AC5's book after the sell: `#3` is not resting and price `102` has no level. At `100`, `#1` has remaining `10` and filled `40`, then `#2` has remaining `30` and filled `0`. The stored total at `100` is `40` and the stored count is `2`.
- AC11: `#1` filled `40` remaining `10`. `#2` filled `0` remaining `30`. `#4` filled `0` remaining `40`. `#3` and `#5` are not resting. `#3`'s trade reports maker remaining `0`. `#5`'s last trade reports taker remaining `0`.

### Verification
- `ctest --test-dir build --output-on-failure -R st3`

## R8 - Rest only a GTC remainder (Sub-Task: ST3)

### Files
- `src/order_book.cpp`
- `tests/st3_match.cpp`

### Changes
- When the match loop stops, a taker with remaining quantity above `0` rests at the tail of its own limit price. The level total uses that remaining quantity. No event is appended after the trades.
- A taker whose remaining quantity is `0` is not inserted and is not put in the resting index. Its filled quantity equals its original quantity. A `GTC` result has no `Cancelled` event. The id remains accepted.
- A non-crossing `GTC` is the same rule with no trades: the whole original quantity rests, and the only event is `Accepted`.
- ST4 does not emit `Cancelled` for a `GTC`. `Cancelled` is only the `IOC` remainder in R10.

### Tests
- AC5: the event list has three events and no further event. `#5` is not resting at `99` or at any other price in that book. `#4` is still alone at `105` for `40`.
- One add whose opposite quantity is smaller than the incoming quantity. The events are `Accepted` and one `Trade`. The taker then rests alone at its own price with remaining quantity equal to the original minus the trade, and filled quantity equal to the trade.

### Verification
- `ctest --test-dir build --output-on-failure -R st3`

## R9 - The book is consistent after every add (Sub-Task: ST2 and ST3)

### Files
- `src/order_book.cpp`
- `tests/st3_match.cpp`

### Changes
- After the match and the optional remainder rest, the best bid is still the highest resting bid and the best ask is still the lowest resting ask. If both sides rest, the best bid is strictly below the best ask.
- Every level that remains has at least one order, a stored count equal to that number, and a stored total equal to the sum of remaining quantities. Every resting remaining quantity is above `0`.
- For each accepted order, filled plus remaining plus cancelled equals the original quantity. Cancelled stays `0`. A filled order is not in a level. An order is in the resting index only while it is in a level. The accepted set is still exactly the ids that appeared on `Accepted`, including ids whose orders have filled.

### Tests
- After AC5, the best bid is `100` and the best ask is `105`.
- AC11's accounting on the three resting orders, and the trade remainings for `#3` and `#5`, with cancelled `0`.
- AC12: two fresh books each run AC1 through AC5. The sequences, the event lists, and the resting levels match each other. `OrderBook` is not copied; each run builds its own book.

### Verification
- `ctest --test-dir build --output-on-failure -R st3`

## R10 - An IOC matches and cancels any remainder (Sub-Task: ST4)

### Files
- `include/lob/event.hpp`
- `src/order_book.cpp`
- `tests/st4_ioc.cpp`
- `CMakeLists.txt`

### Changes
- Add a `Cancelled` event with the order id and the cancelled quantity, and include it in the event variant after the existing alternatives. `Accepted`, `Rejected`, and `Trade` stay as they are. No new reject reason is added.
- `match` stays the R6 and R7 loop. An `IOC` uses that loop unchanged. The trade price stays the maker price, the head of a level stays first, and a filled maker and an empty level still disappear before the next fill.
- After the three reject checks, an `IOC` still emits one `Accepted` for the original quantity and `IOC`, and the id is inserted before any fill. The same sequence number covers that `Accepted`, every `Trade`, and the optional `Cancelled`.
- After matching, an `IOC` is not passed to `rest`. If quantity remains, append one `Cancelled` for that id and that remaining quantity, record that amount as the order's cancelled quantity, and set its remaining quantity to `0`. If nothing remains, append no `Cancelled` and leave the cancelled quantity at `0`. The order is not stored in a level or in the resting index in either case. Its filled quantity is the sum of its trades.
- A `GTC` with remaining quantity still rests. ST5 takes `FOK` off that rest. ST6 lets a non-crossing `PostOnly` use it, and rejects a crossing `PostOnly` before `Accepted`.
- `tests/st4_ioc.cpp` is a new GoogleTest file, registered as ctest name `st4`. The library and this binary keep `-Wall -Wextra -Wpedantic -Wshadow -Werror`.

### Tests
- AC13: from an empty book, sell `#1` at `100` for `20` as `GTC`, sell `#2` at `105` for `40` as `GTC`, then buy `#3` at `100` for `50` as `IOC`. The sequence is `3`. The events are `Accepted(#3, Buy, 100, 50, IOC)`, one `Trade` of `20` at `100` against `#1` with maker remaining `0` and taker remaining `30`, then `Cancelled(#3, 30)`. `#3` is not at any price. Price `100` has no level. `#2` still rests at `105` for `40`. Filled `20`, remaining `0`, and cancelled `30` come from that trade and that `Cancelled` event.
- AC19: sell `#1` at `100` for `20` as `GTC`, then buy `#2` at `100` for `20` as `IOC`. The events are `Accepted` and one `Trade` of `20` at `100` with both remainings `0`. There is no `Cancelled`. Neither order is resting, and price `100` has no level.
- AC20: two asks, `#1` at `100` for `20` and `#2` at `101` for `20`, then buy `#3` at `101` for `50` as `IOC`. The events are `Accepted`, a trade of `20` at `100` with taker remaining `30`, a trade of `20` at `101` with taker remaining `10`, then `Cancelled(#3, 10)`. `#3` is not resting. Prices `100` and `101` have no level.
- AC25: buy `#1` at `100` for `20` as `GTC`, then sell `#2` at `100` for `50` as `IOC`. The events are `Accepted(#2, Sell, 100, 50, IOC)`, a trade of `20` at `100` with taker remaining `30`, and `Cancelled(#2, 30)`. Price `100` has no bid.
- AC18's `IOC` result, on a book with one ask at `110` for `15`: buy `#8` at `100` for `12` as `IOC` returns `Accepted` then `Cancelled(#8, 12)`, with no `Trade`. `#8` is not resting. The ask is unchanged. The ask in this test is a `GTC`, because the `PostOnly` that creates `#6` in the written AC18 chain is ST6. The `IOC` events and the unchanged ask are the ST4 assertion. The sequence `8` belongs to AC28, not to this isolated setup.

### Verification
- `cmake --build build`
- `ctest --test-dir build --output-on-failure -R st4`

## R11 - A FOK fills completely or not at all (Sub-Task: ST5)

### Files
- `include/lob/types.hpp`
- `src/order_book.cpp`
- `tests/st5_fok.cpp`
- `CMakeLists.txt`

### Changes
- Add reject reason `FokInsufficientLiquidity`. Do not add `PostOnlyWouldCross`.
- After the quantity, price, and duplicate checks, and before `Accepted` or any book change, a `FOK` sums crossing size. For a buy that is the stored total of each ask whose price is less than or equal to the buy price. For a sell it is the stored total of each bid whose price is greater than or equal to the sell price. An empty opposite side sums to `0`. The sum only reads the book.
- If the sum is less than the order quantity, return one `Rejected` event with `FokInsufficientLiquidity`. Do not emit `Accepted` or `Trade`. Do not insert the id. Leave every level as it was. This result still consumes the one sequence already taken.
- If the sum is greater than or equal to the order quantity, emit `Accepted` for the original quantity and `FOK`, insert the id, and fill with the existing `match` loop. Do not call `rest`. Do not emit `Cancelled`. The same cross rule as `match` is what makes the fill complete: a buy keeps taking asks at or below its price, and a sell keeps taking bids at or above its price, until the taker remaining quantity is `0`. A maker that is only partly needed stays at the head of its price.
- `GTC` and `IOC` do not perform this size check. `PostOnly` still does not either.
- `tests/st5_fok.cpp` is a new GoogleTest file, registered as ctest name `st5`. The library and this binary keep `-Wall -Wextra -Wpedantic -Wshadow -Werror`.

### Tests
- AC14 and AC15 on one book. Sell `#1` at `100` for `20` as `GTC`, sell `#2` at `105` for `40` as `GTC`, then buy `#3` at `100` for `50` as `IOC`. That is the AC13 book: ask `105` is `#2` for `40`. Buy `#4` at `105` for `50` as `FOK` is sequence `4` and only `FokInsufficientLiquidity`. There is no `Trade`. `#2` still rests at `105` for `40`. Buy `#5` at `105` for `40` as `FOK` is sequence `5` with `Accepted(#5, Buy, 105, 40, FOK)` and one trade of `40` at `105` against `#2`, both remainings `0`. There is no `Cancelled`. The book has no resting order. `#5` is not resting.
- AC26's filled-`FOK` sentence, on that same book: add `#5` again as a valid `FOK`. The only event is `DuplicateOrderId`, and the book stays empty.
- A separate book stops after the AC14 reject and adds `#4` again as a non-crossing `GTC`. That add is `Accepted`, which shows the rejected `FOK` id was not stored.
- AC21: sell `#1` at `100` for `30` as `GTC`, then buy `#2` at `100` for `10` as `FOK`. The events are `Accepted(#2, Buy, 100, 10, FOK)` and one trade of `10` at `100` with maker remaining `20` and taker remaining `0`. There is no `Cancelled`. `#1` stays at the head of `100` with remaining `20` and filled `10`. `#2` is not resting.
- AC22: from an empty book, buy `#1` at `100` for `10` as `FOK` is sequence `1` and only `FokInsufficientLiquidity`. There is no resting order. A later `GTC` add of `#1` at `100` for `10` is `Accepted` and rests, so the rejected id was not stored.
- One sell whose price is above the best bid. The crossing size is `0`, so the result is only `FokInsufficientLiquidity` and the bid is unchanged.
- One sell whose size equals the best bid. It fills at that bid price, emits no `Cancelled`, and does not rest.
- One `FOK` with quantity `0`, and one `FOK` with price `0`. The reasons are `InvalidQuantity` and `InvalidPrice`, not `FokInsufficientLiquidity`.
- One already resting id submitted again as `FOK`. The only event is `DuplicateOrderId`, and the book does not trade.

### Verification
- `cmake --build build`
- `ctest --test-dir build --output-on-failure -R st5`

## R12 - A PostOnly rests only when it would not trade (Sub-Task: ST6)

### Files
- `include/lob/types.hpp`
- `src/order_book.cpp`
- `tests/st6_post_only.cpp`
- `CMakeLists.txt`

### Changes
- Add reject reason `PostOnlyWouldCross`. Do not add another reason.
- After the quantity, price, and duplicate checks, and before `Accepted` or any book change, a `PostOnly` checks the cross. A buy would trade when an ask exists and the buy price is greater than or equal to the best ask. A sell would trade when a bid exists and the sell price is less than or equal to the best bid. An empty opposite side would not trade. An equal price would trade. The check only reads the book.
- If it would trade, return one `Rejected` event with `PostOnlyWouldCross`. Do not emit `Accepted` or `Trade`. Do not insert the id. Leave every level as it was. This result still consumes the one sequence already taken.
- If it would not trade, emit one `Accepted` for the original quantity and `PostOnly`, then use the existing `match` and `rest` path. `match` trades nothing. The order rests at the tail of its price. Filled quantity and cancelled quantity stay `0`. There is no `Cancelled` event.
- `GTC`, `IOC`, and `FOK` do not perform this check. The `FOK` size check stays where it is.
- `tests/st6_post_only.cpp` is a new GoogleTest file, registered as ctest name `st6`. The library and this binary keep `-Wall -Wextra -Wpedantic -Wshadow -Werror`.

### Tests
- AC16 and AC17 on one book that first runs AC13 through AC15. Sell `#6` at `110` for `15` as `PostOnly` is sequence `6` and only `Accepted(#6, Sell, 110, 15, PostOnly)`. There is no `Trade`. `#6` rests alone at `110` with remaining `15`, filled `0`, and cancelled `0`. Buy `#7` at `110` for `10` as `PostOnly` is sequence `7` and only `PostOnlyWouldCross`. There is no `Trade`. `#6` is unchanged. A later non-crossing add of `#7` is `Accepted`, so the rejected id was not stored.
- AC23: buy `#1` at `100` for `10` as `GTC`, then buy `#2` at `100` for `5` as `PostOnly`. The only event for `#2` is `Accepted(#2, Buy, 100, 5, PostOnly)`. There is no `Trade`. At `100` the order is `#1` then `#2`.
- AC24: buy `#1` at `100` for `10` as `GTC`, then sell `#2` at `100` for `10` as `PostOnly`. The only event is `PostOnlyWouldCross`. `#1` still rests at `100` for `10`. `#2` is not accepted.
- A `PostOnly` buy below the best ask rests and does not trade. A `PostOnly` sell above the best bid rests and does not trade.
- A `PostOnly` with quantity `0` is `InvalidQuantity`. A `PostOnly` with price `0` is `InvalidPrice`. An already accepted id submitted as `PostOnly` is `DuplicateOrderId` and does not trade.

### Verification
- `cmake --build build`
- `ctest --test-dir build --output-on-failure -R st6`

## R13 - S2 adds use the same command result (Sub-Task: ST4 for IOC)

### Files
- `src/order_book.cpp`
- `tests/st4_ioc.cpp`

### Changes
- The sequence is still taken once at the start of `add`, before the checks and before the match. An `IOC` does not take a second sequence for `Cancelled`.
- Quantity `0`, then a non-positive price, then an already accepted id, stay the first three checks for an `IOC`. Those rejects stay `InvalidQuantity`, `InvalidPrice`, and `DuplicateOrderId`. They do not become an `IOC` cancel. The id from one of these rejects is still not inserted.
- An `IOC` id that was accepted, including one whose result ended in `Cancelled`, stays in the accepted set. A later add of that id is `DuplicateOrderId` and does not change the resting book.

### Tests
- AC13's `IOC` is sequence `3` on that book, and that one result holds `Accepted`, the `Trade`, and `Cancelled`.
- AC26 for `IOC`: from an empty book, buy `#1` at `100` for `0` as `IOC` returns only `InvalidQuantity`, and a later valid add of `#1` can still be accepted. Buy `#2` at price `0` for `10` as `IOC` returns only `InvalidPrice`. After the zero-fill `IOC` book, adding that `IOC` id again returns only `DuplicateOrderId`, and the resting ask is unchanged.
- ST5 adds the `FOK` half of this rule. AC14 is one sequence for one `FokInsufficientLiquidity` event. AC15 is one sequence for `Accepted` and its `Trade`. A `FOK` quantity of `0` and a `FOK` price of `0` stay `InvalidQuantity` and `InvalidPrice`.
- ST6 adds the `PostOnly` half of this rule. AC16 is one sequence for one `Accepted`. AC17 is one sequence for one `PostOnlyWouldCross`. A `PostOnly` quantity of `0` and a `PostOnly` price of `0` stay `InvalidQuantity` and `InvalidPrice`.
- AC28 is not run in ST6. Its sequences `1` through `8` become runnable after AC16 and AC17 exist, and ST7 runs that trace.

### Verification
- `ctest --test-dir build --output-on-failure -R st4`

## R14 - The book stays consistent after an S2 add (Sub-Task: ST7)

### Files
- `tests/st7_trace.cpp`
- `CMakeLists.txt`

### Changes
- Do not change `src/order_book.cpp` or the headers. The IOC, FOK, and PostOnly branches already implement this rule.
- `tests/st7_trace.cpp` is a new GoogleTest file, registered as ctest name `st7`. It keeps `-Wall -Wextra -Wpedantic -Wshadow -Werror`.
- One helper runs AC13 through AC18 on a fresh book and returns the sequences, the event lists, and the resting book. The test runs that helper twice. `OrderBook` is not copied. Each run builds its own book.

### Tests
- AC28: the eight adds return sequences `1` through `8`. Add 3 is the IOC with `Accepted`, one trade of `20` at `100`, and `Cancelled` for `30`. Add 4 is only `FokInsufficientLiquidity`. Add 5 is `Accepted` and one trade of `40` at `105`, with no `Cancelled`. Add 6 is only `Accepted` for PostOnly `#6`. Add 7 is only `PostOnlyWouldCross`. Add 8 is `Accepted` and `Cancelled` for `12`, with no trade.
- AC29: the second run matches the first event for event, sequence for sequence, and level for level. After each run the only resting order is `#6` at `110` with remaining `15`, filled `0`, and cancelled `0`. There is no bid. The best ask is `110`.
- AC27: after the first run, `#8` is not resting and adding it again is only `DuplicateOrderId`, with `#6` unchanged. On a book stopped after add 5, `#5` is not resting and adding it again is only `DuplicateOrderId`, and the book stays empty. On the book after add 8, a later add of `#4` is `Accepted`, and a later add of `#7` is `Accepted`. Those two ids were rejected earlier, so the reject did not store them. `#6` still rests at `110` for `15`.

### Verification
- `cmake --build build`
- `ctest --test-dir build --output-on-failure -R st7`

## Final Verification
- `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug`
- `cmake --build build`
- `ctest --test-dir build --output-on-failure -R st7`
- `ctest --test-dir build --output-on-failure -R 'st1|st2|st3|st4|st5|st6|st7'`

The build stays C++20. AddressSanitizer and UndefinedBehaviorSanitizer belong to story S5 and are not part of sub-task ST7.

## Completion check
- [x] R1–R12 keep their implemented path. ST7 plans a permanent test for R4, R13, and R14. It does not plan an engine change.
- [x] `src/order_book.cpp`, `tests/st6_post_only.cpp`, and `CMakeLists.txt` were read.
- [x] No implementation file is changed by this plan.
