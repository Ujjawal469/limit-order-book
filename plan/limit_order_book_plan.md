# Implementation Plan: S4 invalid time in force, ST14

## Scope
- Specification: `specify/limit_order_book_spec.md` (`APPROVED`)
- Sub-Tasks: `specify/limit_order_book_subtasks.md`
- This update plans **ST14 only**. It is not implemented by this plan.
- ST14 covers R28 and the query-between-commands clause of R22 on the AC48 through AC54 chain. The linked checks are AC50, AC51, AC52, AC53, and AC56. AC54's literal sequences `11` and `12` are in this chain, so this plan also runs AC54 on its stated book.
- R1 through R27 are already implemented. Their sections below stay that path. `cancel`, `modify`, `match`, `rest`, `level_at`, `depth`, `find_order`, and the six ST11 reads stay as they are.
- Append `InvalidTimeInForce` after the six existing reject reasons. Do not reorder `InvalidQuantity`, `InvalidPrice`, `DuplicateOrderId`, `FokInsufficientLiquidity`, `PostOnlyWouldCross`, or `UnknownOrderId`.
- On `add`, keep the sequence assignment. After quantity `0`, a non-positive price, and a duplicate id, and before the FOK size check and the PostOnly cross check, a time in force that is not `GTC`, `IOC`, `FOK`, or `PostOnly` returns exactly one `Rejected` event with `InvalidTimeInForce`. Do not insert the id. Do not match. Do not rest. The book stays unchanged. A later valid add may use that id.
- Today an out-of-range time in force falls through and rests like `GTC`. The new check must return before the id is accepted, so that fall-through does not run.
- `cancel` and `modify` do not take a time in force. They do not return `InvalidTimeInForce`.
- The out-of-range value used by the tests is the integer `4`, converted to `TimeInForce`. `GTC`, `IOC`, `FOK`, and `PostOnly` are `0`, `1`, `2`, and `3`. Use `4` on every invalid-time-in-force add so the two AC56 runs match.
- The ST14 test runs AC48 through AC54 once, with the literal sequences `1` through `12`. AC56 runs that same chain twice from an empty book and compares the events, the sequences, the query results, and the resting book.
- After AC50 and after AC51, `find_order` of `#5` is empty. After the AC54 assertions, one extra valid `GTC` add of `#5` is accepted. That extra add is sequence `13`. It proves `#5` was not stored. It is not part of AC54 or AC56.
- One further test shows the new check runs before the FOK size check and before the PostOnly cross check. A crossing add with time in force `4` is `InvalidTimeInForce`, not `PostOnlyWouldCross` and not `FokInsufficientLiquidity`.
- Existing tests pass only the four valid times in force, so they stay unchanged. The ST13 shorter book stays as it is. It is not the proof of AC54.
- Compile in the open project folder, `/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book`. Do not create a second `build/` in the session worktree. That folder already has `build/`.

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
- ST14's AC50 rechecks this order when the time in force is also outside the four. The reason stays `InvalidQuantity`.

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
- ST14's AC51 rechecks this order when the time in force is also outside the four. The reason stays `InvalidPrice`.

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
- ST14's AC52 rechecks this order when the time in force is also outside the four. The reason stays `DuplicateOrderId`.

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

## R15 - Cancel a resting order (Sub-Task: ST8)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `tests/st8_cancel.cpp`
- `CMakeLists.txt`

### Changes
- Add `CommandResult cancel(OrderId id)` next to `add`. Do not add `modify`.
- Take one sequence from `next_sequence_` and increment it before the lookup, the same way `add` does.
- Find the id in `resting_index_`. That entry already holds the side, the price, and the FIFO iterator.
- Unlink that iterator from the level list. Subtract the order's remaining quantity from the level total and decrease the level count. Erase the price from the bid or ask map when the list is empty.
- Add that remaining quantity to the order's cancelled quantity, then set remaining to `0`. Filled quantity stays. Erase the index entry. Do not erase the id from `accepted_ids_`.
- Return one `Cancelled` event for that id and the remaining quantity that left the book. Do not emit `Trade` or `Modified`. Do not call `match`.
- Orders that were ahead of the cancelled order and behind it stay in that order. Head, middle, and tail use this same unlink.
- `Cancelled` already exists on `Event`. Do not reorder the variant.

### Tests
- `tests/st8_cancel.cpp` is a new GoogleTest file, registered as ctest name `st8`. It keeps `-Wall -Wextra -Wpedantic -Wshadow -Werror`.
- AC30: buy `#1` at `100` for `50`, buy `#2` at `100` for `30`, and buy `#3` at `100` for `20`, all `GTC`. Sequences `1`, `2`, and `3` are only `Accepted`. Cancel `#3` is sequence `4` and only `Cancelled(#3, 20)`. Level `100` is `#1` then `#2`. `#3` is not on that level. A later add of `#3` is the AC45 check below, on a separate book stopped after this cancel.
- AC31: on the AC30 book, buy `#4` at `100` for `10` as `GTC` is sequence `5`. Cancel `#2` is sequence `6` and only `Cancelled(#2, 30)`. Level `100` is `#1` then `#4`.
- AC32: cancel `#1` is sequence `7` and only `Cancelled(#1, 50)`. Level `100` is `#4` with remaining `10`, filled `0`, and cancelled `0`.
- One cancel of the last order at a price. The level is gone afterward. One cancel of a resting ask, from the middle of that ask level, leaves the other asks in order.
- AC45, on a book stopped after AC30: add `#3` again at `100` for `10` as `GTC`. The sequence is `5`. The only event is `DuplicateOrderId`. Level `100` is still `#1` then `#2`.

### Verification
- `cmake --build "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build"`
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st8`

## R16 - Reject a cancel of an id that is not resting (Sub-Task: ST8)

### Files
- `include/lob/types.hpp`
- `src/order_book.cpp`
- `tests/st8_cancel.cpp`

### Changes
- Add reject reason `UnknownOrderId`. Do not add a `Modified` event and do not add another reason.
- If `resting_index_` has no entry for the id, return one `Rejected` event with `UnknownOrderId`. Do not change a level, the index, or `accepted_ids_`. The sequence taken at the start is still consumed.
- This covers an id that was never accepted, an id already removed by `cancel`, and an id that filled and left the book. `add` does not use this reason.

### Tests
- After AC32's book, cancel `#1` again. The only event is `UnknownOrderId`. `#4` still rests at `100` for `10`. The sequence is `8`, because this book has not run the modify commands.
- Cancel `#99` on that book. The only event is `UnknownOrderId`. `#4` is unchanged. The sequence is `9`.
- On an empty book, cancel `#1`. The sequence is `1` and the only event is `UnknownOrderId`. The book stays empty.
- After a full `GTC` fill that leaves the taker id accepted and not resting, cancel that id. The only event is `UnknownOrderId`, and the resting book is unchanged.
- AC40's sequences `19` and `20` are not in `tests/st8_cancel.cpp`. The ST10 chain runs them after AC39: cancel `#4` is sequence `19` and only `UnknownOrderId`, cancel `#99` is sequence `20` and only `UnknownOrderId`, and `#6` still rests at `105` for `21`.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st8`

## R17 - Keep place when a modify does not increase the quantity (Sub-Task: ST9)

### Files
- `include/lob/event.hpp`
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `tests/st9_modify.cpp`
- `CMakeLists.txt`

### Changes
- Add `CommandResult modify(OrderId id, Price new_price, Quantity new_qty)`. Do not change `add` or `cancel`.
- Append `Modified` to the event variant. Its fields are the id, the old price, the new price, the old remaining quantity, the new remaining quantity, and whether priority is preserved. Do not reorder `Accepted`, `Rejected`, `Trade`, or `Cancelled`.
- Take one sequence from `next_sequence_` and increment it before the checks.
- When R19 passes, the new price equals the resting price, and the new quantity is less than or equal to the current remaining quantity, keep that FIFO node. Priority preserved is true.
- A smaller quantity adds the difference to cancelled and leaves the initial quantity unchanged. Remaining becomes the new quantity. The level total decreases by the same difference. Filled quantity stays.
- An equal quantity changes no quantity field and does not move the order.
- Return one `Modified` event. Do not emit `Trade` or `Cancelled`. Do not call `match` on this keep-place path. A crossing price is the R18 path.

### Tests
- `tests/st9_modify.cpp` is a new GoogleTest file, registered as ctest name `st9`. It keeps `-Wall -Wextra -Wpedantic -Wshadow -Werror`.
- Build the AC32 book first: the three buys, cancel the tail, add `#4`, cancel the middle, cancel the head. That ends at sequence `7` with `#4` alone at `100` for `10`.
- AC33: modify `#4` to `100 x 10` is sequence `8` and only `Modified(#4, 100, 100, 10, 10, true)`. `#4` is still the only order at `100`. Filled, remaining, cancelled, and initial stay `0`, `10`, `0`, and `10`.
- AC34: modify `#4` to `100 x 6` is sequence `9` and only `Modified(#4, 100, 100, 10, 6, true)`. `#4` stays the only order at `100`. Filled is `0`, remaining is `6`, cancelled is `4`, and initial is `10`.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st9`

## R18 - Lose place when a modify increases the quantity or changes the price (Sub-Task: ST10 for the crossing half)

### Files
- `src/order_book.cpp`
- `tests/st10_cross.cpp`
- `CMakeLists.txt`

### Changes
- Keep the ST9 rule for losing place. A larger quantity, or any new price, still leaves the old FIFO place with no `Cancelled` event. The quantity rule still runs before any trade. A decrease adds the difference to cancelled and leaves the initial quantity unchanged. An increase adds the difference to the initial quantity and leaves cancelled unchanged. An equal quantity changes neither. `Modified` still reports the old price, the new price, the old remaining quantity, and the new remaining quantity from before the trade. Priority preserved stays false.
- A buy would trade when an ask exists and the new price is greater than or equal to the best ask. A sell would trade when a bid exists and the new price is less than or equal to the best bid. A same-price increase is not this case.
- Replace the return that emits no events for a price that would trade. Unlink the order first, apply the quantity rule, and set the new price. Then append `Modified`. Then call the existing `match`. Do not write a second matcher. The trade price stays the maker price, and each fill is one `Trade`.
- After `match`, rest the order at the tail of the new price only when its remaining quantity is still greater than `0`. A full fill does not rest and emits no `Cancelled`. Trades change filled and remaining only.
- Do not call `cancel`. Do not insert or erase `accepted_ids_`. Do not read the order's original time in force. A resting `PostOnly` that is modified onto the opposite side uses this match. It is not `PostOnlyWouldCross`.
- A new price that does not trade still rests at the tail and still returns only `Modified`. `tests/st9_modify.cpp` stays as it is.

### Tests
- `tests/st10_cross.cpp` is a new GoogleTest file, registered as ctest name `st10`. It keeps `-Wall -Wextra -Wpedantic -Wshadow -Werror`.
- Continue the AC36 book. Sell `#6` at `105` for `40` as `GTC` is sequence `13` and only `Accepted`. There is no `Trade`. The best bid is `100` and the best ask is `105`.
- AC37: modify `#5` to `105 x 15` is sequence `14`. The events are `Modified(#5, 99, 105, 15, 15, false)`, then one `Trade` of `15` at `105` against `#6`, maker remaining `25`, taker remaining `0`. There is no `Cancelled`. `#5` is not resting. `#5` has filled `15`, remaining `0`, cancelled `0`, and initial `15`. Bid `100` is still `#4` remaining `9`.
- AC38: modify `#4` to `105 x 4` is sequence `15`. The events are `Modified(#4, 100, 105, 9, 4, false)`, then one `Trade` of `4` at `105` against `#6`, maker remaining `21`, taker remaining `0`. There is no `Cancelled`. There is no bid. `#4` has filled `4`, remaining `0`, cancelled `9`, and initial `13`. `#6` rests at `105` for `21`.
- AC42, after AC40 on that same book: sell `#10` at `110` for `10` as `PostOnly` is sequence `21` and only `Accepted`. Asks are `#6` at `105` for `21`, then `#10` at `110` for `10`. Buy `#11` at `100` for `10` as `GTC` is sequence `22` and only `Accepted`. `#11` rests at `100`. There is no `Trade`. Modify `#10` to `100 x 10` is sequence `23`. The events are `Modified(#10, 110, 100, 10, 10, false)`, then one `Trade` of `10` at `100` against `#11`, both remainings `0`. There is no `Cancelled` and no `Rejected`. `#10` is not resting. `#10` has filled `10`, remaining `0`, and cancelled `0`. There is no bid. `#6` still rests at `105` for `21`.
- AC43, on a separate empty book: buy `#1` at `100` for `10` as `GTC`, then sell `#2` at `105` for `10` as `GTC`. Modify `#1` to `105 x 25` is sequence `3`. The events are `Modified(#1, 100, 105, 10, 25, false)`, then one `Trade` of `10` at `105` against `#2`, maker remaining `0`, taker remaining `15`. There is no `Cancelled`. Price `100` has no bid. `#1` rests alone at `105` with remaining `15`, filled `10`, cancelled `0`, and initial `25`. `#2` is not resting.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st10`

## R19 - Reject a modify before it changes the book (Sub-Task: ST9)

### Files
- `src/order_book.cpp`
- `tests/st9_modify.cpp`

### Changes
- After the sequence is taken, check in this order. `new_qty == 0` returns one `Rejected` / `InvalidQuantity`. Otherwise `new_price <= 0` returns one `Rejected` / `InvalidPrice`. Otherwise an id that is not resting returns one `Rejected` / `UnknownOrderId`.
- The book does not change. A zero quantity is not a cancel. These checks apply even when the id is not resting. Reuse `UnknownOrderId`. Do not add a new reason.

### Tests
- AC41, on an empty book: modify `#7` to `100 x 0` is sequence `1` and only `InvalidQuantity`. `#7` is not accepted. Modify `#7` to price `0` for `5` is sequence `2` and only `InvalidPrice`. The book stays empty.
- On a separate book with one resting order, the three rejects run in that order: quantity `0`, then a non-positive price with a positive quantity, then a valid price and quantity for an id that is not resting. Each leaves the resting order unchanged. Record the sequences that book returns.
- AC39's sequences `16` through `18` are not in `tests/st9_modify.cpp`. The ST10 chain runs them after AC38. Modify `#4` to `100 x 0` is sequence `16` and only `InvalidQuantity`. Modify `#4` to price `0` for `5` is sequence `17` and only `InvalidPrice`. Modify `#4` to `100 x 5` is sequence `18` and only `UnknownOrderId`. After each one, `#6` still rests at `105` for `21`.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st9`

## R20 - Cancel and Modify use the same command result (Sub-Task: ST9 for modify)

### Files
- `src/order_book.cpp`
- `tests/st9_modify.cpp`

### Changes
- `modify` uses the same `next_sequence_` as `add` and `cancel`. It increments that counter once, before the checks. A `Modified` result and a reject each carry that one sequence. `modify` does not take a second sequence.
- `cancel` already uses this counter. ST9 does not give `cancel` a second counter.

### Tests
- AC33 through AC36 are sequences `8` through `12` on the book that already used sequences `1` through `7` for the cancel chain. Those checks already pass in `tests/st9_modify.cpp`.
- AC41's two rejects are sequences `1` and `2` on an empty book.
- ST10 extends the same counter through the crossing chain. Sequences `13` through `23` have no gap. The crossing modify at sequence `14` returns two events and still uses one sequence. AC44 compares two runs of AC30 through AC42.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st9`

## R21 - The book stays consistent after Cancel or Modify (Sub-Task: ST10)

### Files
- `src/order_book.cpp`
- `tests/st10_cross.cpp`

### Changes
- The crossing path must leave filled plus remaining plus cancelled equal to the initial quantity. `match` already changes only filled and remaining. The quantity rule from R18 already owns initial and cancelled, and it runs before `match`.
- Do not add or remove an id in `accepted_ids_` during `modify`. An id that a crossing modify fills completely stays accepted, and it is not resting.
- After the command returns, a level total is the sum of the orders still in that level. An empty level is already removed by the unlink and by `match`. When both sides have at least one order, the best bid stays strictly below the best ask, because a crossing remainder rests at the new price only after the opposing size is taken.

### Tests
- AC43 checks the split fill: `#1` has filled `10`, remaining `15`, cancelled `0`, and initial `25`. `#2` is not resting. There is no bid at `100`.
- AC44: run AC30 through AC42 twice, each from its own empty book. `OrderBook` is not copied. The two runs produce the same sequences, the same events, and the same resting book. After each run the only resting order is `#6` at `105` with remaining `21`. There is no bid.
- After one of those runs, add `#5` again. That command is sequence `24` and only `DuplicateOrderId`. It is outside AC30 through AC42, so the AC44 comparison stops at sequence `23`. `#6` still rests at `105` for `21`.
- After AC37, before AC38, the best bid is `100` and the best ask is `105`.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st10`

## R22 - A query does not change the book or the sequence (Sub-Task: ST11)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `tests/st11_quotes.cpp`
- `tests/st13_find.cpp`
- `CMakeLists.txt`

### Changes
- Add six const reads: `best_bid`, `best_ask`, `spread`, `total_resting_orders`, `bid_level_count`, and `ask_level_count`. Each returns a copy. None is a command.
- Do not increment `next_sequence_`. Do not push an event. Do not insert, erase, or rewrite a level, the resting index, or the accepted set.
- The six reads above are already implemented. `depth` and `find_order` are already implemented under this same rule: a const copy, no sequence, and no event.
- `add`, `cancel`, and `modify` keep the sequence assignment they have now.
- ST14 does not change a query. On the AC48 through AC54 chain, the queries between commands leave the next command on the sequence the criterion names. After the AC53 reject at sequence `9`, the find and the best-bid read leave the valid add of `#8` at sequence `10`. After the cancel at sequence `11`, the find leaves the duplicate add at sequence `12`.

### Tests
- `tests/st11_quotes.cpp`, ctest name `st11`, same warning flags as `st10`. Two tests. The first runs AC46 and then AC47 on one book. The second runs AC48 on a fresh book.
- AC46: on an empty book, the six reads return empty quotes, an empty spread, and zero counts. The following add, buy `#1` at `100` for `50` as `GTC`, is sequence `1` and only `Accepted`.
- AC47: after that add, the six reads match the one resting bid. A following add with quantity `0` is sequence `2` and only `InvalidQuantity`. `#1` still rests at `100` for `50`.
- AC48: four `GTC` adds, buy `#1` at `100` for `50`, buy `#2` at `100` for `30`, buy `#3` at `102` for `20`, and sell `#4` at `105` for `40`. Sequences are `1` through `4`, and each result is only `Accepted`. After the six reads, an add with quantity `0` is sequence `5` and only `InvalidQuantity`. Bid `102` is still `#3` for `20`, bid `100` is still `#1` then `#2`, and ask `105` is still `#4` for `40`.
- The ST11 tests do not call `depth` or `find_order`. `tests/st12_depth.cpp` checks that empty-book depth calls leave the first add at sequence `1`, and that the AC48 depth reads leave the following modify at sequence `5`.
- `tests/st13_find.cpp` checks the `find_order` half of this rule. After `find_order` of `#1` on an empty book, the AC1 add is still sequence `1`. After the AC47 find, an add with quantity `0` is still sequence `2`. After the AC49 finds, an add with quantity `0` is still sequence `6`.
- `tests/st14_tif.cpp` checks the same rule on the AC48 through AC54 chain. The queries between those commands do not change the sequences `5` through `12`.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st11`
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st13`
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st14`

## R23 - Best bid and best ask (Sub-Task: ST11)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `tests/st2_rest.cpp`
- `tests/st3_match.cpp`
- `tests/st4_ioc.cpp`
- `tests/st5_fok.cpp`
- `tests/st6_post_only.cpp`
- `tests/st7_trace.cpp`
- `tests/st8_cancel.cpp`
- `tests/st9_modify.cpp`
- `tests/st10_cross.cpp`
- `tests/st11_quotes.cpp`

### Changes
- Replace the price-only `best_bid` and `best_ask`. Each returns an optional public value with `price`, `total`, and `count`, or empty when that side has no level.
- The best bid is the first bid level, highest price first. The best ask is the first ask level, lowest price first. `price` is that level's key. `total` and `count` are the total and count that level already stores. Do not walk the FIFO list and do not recompute them.
- This is the D19 replacement. There is no second price-only reader.

### Tests
- AC46: both results are empty.
- AC47: `best_bid` is price `100`, total `50`, count `1`. `best_ask` is empty.
- AC48: `best_bid` is price `102`, total `20`, count `1`. `best_ask` is price `105`, total `40`, count `1`.
- In `tests/st2_rest.cpp` through `tests/st10_cross.cpp`, a comparison or a print that treats the result as a price reads the `price` field. An empty check stays an empty check. Those tests do not assert `total` or `count`.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R 'st2|st3|st4|st5|st6|st7|st8|st9|st10|st11'`

## R24 - Spread (Sub-Task: ST11)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `tests/st11_quotes.cpp`

### Changes
- `spread` returns the best ask price minus the best bid price when both sides have a level. The difference is the integer tick difference of those two prices. If either side is empty, `spread` is empty.
- It uses the same best levels as R23. It does not search past the first level on either side.

### Tests
- AC46 and AC47: `spread` is empty.
- AC48: `spread` is `3`.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st11`

## R25 - Depth (Sub-Task: ST12)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `tests/st12_depth.cpp`
- `CMakeLists.txt`

### Changes
- Add `depth(side, max_levels) const`. `max_levels` is a `std::uint64_t`. The result is a `std::vector` of `Quote` by value.
- For `Buy`, walk `bids_` from the beginning. For `Sell`, walk `asks_` from the beginning. Those maps are already best-first. Each entry contributes its price, its stored total, and its stored count. Stop when the result size equals `max_levels` or the side ends.
- `max_levels == 0` returns an empty vector and does not read a level. Do not iterate the orders inside a level. Do not touch `next_sequence_`, the resting index, or the accepted set.
- Depth does not look up an order by id. `find_order` is R26 and is planned by this ST13 update. Do not change `depth`.

### Tests
- `tests/st12_depth.cpp`, ctest name `st12`, same warning flags as `st11`. One test.
- Start from an empty book. `depth` of one bid level has no levels. `depth` of one ask level has no levels.
- Add buy `#1` at `100` for `50` as `GTC`, buy `#2` at `100` for `30` as `GTC`, buy `#3` at `102` for `20` as `GTC`, and sell `#4` at `105` for `40` as `GTC`. Sequences are `1` through `4`, and each result is only `Accepted`.
- `depth` of two bid levels is price `102`, total `20`, count `1`, then price `100`, total `80`, count `2`. The result type has no order id.
- `depth` of zero bid levels has no levels. `depth` of five bid levels is those same two levels. `depth` of five ask levels is price `105`, total `40`, count `1`.
- Bid `102` is still `#3` remaining `20`. Bid `100` is still `#1` then `#2`. Ask `105` is still `#4` remaining `40`.
- Modify `#1` to price `100` and quantity `40`. The sequence is `5`. The only event is `Modified(#1, 100, 100, 50, 40, true)`. `best_bid` stays price `102`, total `20`, count `1`. `depth` of two bid levels is price `102`, total `20`, count `1`, then price `100`, total `70`, count `2`.
- The test does not call `find_order`.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st12`

## R26 - Find a resting order (Sub-Task: ST13)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `tests/st13_find.cpp`
- `CMakeLists.txt`

### Changes
- Add a public value `OrderDetail` beside `Quote`. Its fields are `side`, `price`, `initial`, `remaining`, and `filled`. It has no `cancelled` field and no `id` field.
- Add `find_order(id) const`. The result is `std::optional<OrderDetail>`.
- Look up the id in `resting_index_` only. If it is absent, return empty. Do not consult `accepted_ids_`. A filled id and a cancelled id stay accepted and must still return empty. An id that was never accepted, and an id that was only rejected, are absent from the resting index and return empty.
- When the id is present, copy `side` and `price` from that resting location, copy `initial` from the order's `original` quantity, and copy `remaining` and `filled` from that order. Do not copy `cancelled`. Copy the values out. Do not return an iterator or a view into the book.
- The method is const. Do not increment `next_sequence_`. Do not emit an event. Do not insert, erase, or rewrite a level, the resting index, or the accepted set.
- Do not reuse `OrderView`. Do not reuse `Quote`. `InvalidTimeInForce` is R28 and is planned by ST14. Do not change `find_order`.

### Tests
- `tests/st13_find.cpp`, ctest name `st13`, same warning flags as `st12` (`-Wall -Wextra -Wpedantic -Wshadow -Werror`). Four tests. Existing tests stay unchanged.
- `St13Find.Ac46AndAc47Find`. Start from an empty book. `find_order` of `#1` is empty. Add buy `#1` at `100` for `50` as `GTC`. That add is sequence `1` and only `Accepted`. `find_order` of `#1` is Buy, price `100`, initial `50`, remaining `50`, and filled `0`. Add buy id `9` at `100` for `0` as `GTC`. That add is sequence `2` and only `InvalidQuantity`. `find_order` of id `9` is empty. `find_order` of `#1` is unchanged, and `#1` still rests.
- `St13Find.Ac49FindOmitsCancelled`. On a fresh book, add buy `#1` at `100` for `50` as `GTC`, buy `#2` at `100` for `30` as `GTC`, buy `#3` at `102` for `20` as `GTC`, and sell `#4` at `105` for `40` as `GTC`. Sequences are `1` through `4`, and each result is only `Accepted`. Modify `#1` to price `100` and quantity `40`. The sequence is `5`. The only event is `Modified(#1, 100, 100, 50, 40, true)`. `find_order` of `#1` is Buy, price `100`, initial `50`, remaining `40`, and filled `0`. The result has no cancelled field. Through `level_at`, `#1` still has cancelled quantity `10` and original quantity `50`. `best_bid` stays price `102`, total `20`, count `1`. `depth` of two bid levels is price `102`, total `20`, count `1`, then price `100`, total `70`, count `2`. After those reads, add buy id `9` at `100` for `0` as `GTC`. The sequence is `6` and the only event is `Rejected` with `InvalidQuantity`. Use `GTC`, not a time in force outside the four. This is the sequence proof. It is not AC50.
- `St13Find.Ac54CancelledIdIsNotFound`. This is the resting outcome of AC54 on a shorter book. The sequences below are the ones this test uses. They are not sequences `11` and `12`.
  - Sequence `1`: add buy `#1` at `100` for `50` as `GTC`. Only `Accepted`.
  - Sequence `2`: add buy `#2` at `100` for `30` as `GTC`. Only `Accepted`.
  - Sequence `3`: add buy `#3` at `102` for `20` as `GTC`. Only `Accepted`.
  - Sequence `4`: add sell `#4` at `105` for `40` as `GTC`. Only `Accepted`.
  - Sequence `5`: modify `#1` to price `100` and quantity `40`. Only `Modified(#1, 100, 100, 50, 40, true)`.
  - Sequence `6`: add buy `#8` at `100` for `10` as `GTC`. Only `Accepted`. There is no invalid-time-in-force reject before this add. That reject would not have changed the book, and it is ST14.
  - Sequence `7`: cancel `#2`. Only `Cancelled(#2, 30)`. `find_order` of `#2` is empty. Bid `100` is `#1` remaining `40`, then `#8` remaining `10`. That level's total is `50` and its count is `2`.
  - Sequence `8`: add `#2` again at `100` for `10` as `GTC`. Only `Rejected` with `DuplicateOrderId`. `find_order` of `#2` stays empty. Resting orders are `4`. Bid levels are `2`. Ask levels are `1`. `spread` is `3`.
- `St13Find.Ac55FilledIdIsNotFound`. Its own empty book, separate from the test above. Add buy `#1` at `100` for `10` as `GTC`. The sequence is `1`. Add sell `#2` at `100` for `10` as `GTC`. The sequence is `2`, the sell crosses, and the book is empty. `find_order` of `#1` is empty. `find_order` of `#2` is empty. Add `#1` again at `100` for `10` as `GTC`. The sequence is `3`. The only event is `Rejected` with `DuplicateOrderId`. The book stays empty.
- ST14's chain also calls `find_order` for AC52, AC53, and AC54. Those calls stay on the ST14 test. Do not change `tests/st13_find.cpp`.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st13`

## R27 - Resting and level counts (Sub-Task: ST11)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `tests/st11_quotes.cpp`

### Changes
- `bid_level_count` is the number of bid prices. `ask_level_count` is the number of ask prices. An empty side returns `0`.
- `total_resting_orders` is the sum of the stored level counts on both sides. It does not walk the orders inside a level, and it does not use the accepted set.
- No new container. The maps and the level counts already maintained by `add`, `cancel`, `modify`, and `match` are the source.

### Tests
- AC46: resting orders `0`, bid levels `0`, ask levels `0`.
- AC47: resting orders `1`, bid levels `1`, ask levels `0`.
- AC48: resting orders `4`, bid levels `2`, ask levels `1`.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st11`

## R28 - Reject an invalid time in force (Sub-Task: ST14)

### Files
- `include/lob/types.hpp`
- `src/order_book.cpp`
- `tests/st14_tif.cpp`
- `CMakeLists.txt`

### Changes
- Append `InvalidTimeInForce` after `UnknownOrderId`. Do not reorder the six existing reasons.
- In `add`, after the quantity check, the price check, and the duplicate-id check, and before the FOK size check and the PostOnly cross check, reject a time in force that is not `Gtc`, `Ioc`, `Fok`, or `PostOnly`. The result is exactly one `Rejected` event with `InvalidTimeInForce`. There is no `Accepted` event and no `Trade`.
- Do not insert the id into `accepted_ids_`. Do not call `match` or `rest`. Do not change a level or the resting index. The sequence taken at the start of `add` is still consumed.
- A later valid add of that id is accepted, because the id was not stored.
- Do not let an out-of-range time in force reach the current fall-through that rests a remainder.
- `cancel` and `modify` stay as they are. They do not return `InvalidTimeInForce`.

### Tests
- `tests/st14_tif.cpp`, ctest name `st14`, same warning flags as `st13` (`-Wall -Wextra -Wpedantic -Wshadow -Werror`). Three tests. Existing tests stay unchanged.
- The invalid time in force is the integer `4`, converted to `TimeInForce`.
- `St14Tif.Ac48ThroughAc54`. Start from an empty book and run the literal chain.
  - Sequences `1` through `4`: buy `#1` at `100` for `50` as `GTC`, buy `#2` at `100` for `30` as `GTC`, buy `#3` at `102` for `20` as `GTC`, and sell `#4` at `105` for `40` as `GTC`. Each result is only `Accepted`.
  - AC48 reads: `best_bid` is price `102`, total `20`, count `1`. `best_ask` is price `105`, total `40`, count `1`. `spread` is `3`. Resting orders are `4`. Bid levels are `2`. Ask levels are `1`. `depth` of two bid levels is price `102`, total `20`, count `1`, then price `100`, total `80`, count `2`. `depth` of zero bid levels has no levels. `depth` of five bid levels is those same two levels. `depth` of five ask levels is price `105`, total `40`, count `1`. The next command is sequence `5`.
  - Sequence `5`: modify `#1` to price `100` and quantity `40`. Only `Modified(#1, 100, 100, 50, 40, true)`. `find_order` of `#1` is Buy, price `100`, initial `50`, remaining `40`, and filled `0`. `best_bid` stays price `102`, total `20`, count `1`. `depth` of two bid levels is price `102`, total `20`, count `1`, then price `100`, total `70`, count `2`.
  - Sequence `6`: add buy `#5` at `100` for `0` with time in force `4`. Only `Rejected` with `InvalidQuantity`. The reason is not `InvalidTimeInForce`. `find_order` of `#5` is empty. `best_bid` stays price `102`, total `20`, count `1`.
  - Sequence `7`: add buy `#5` at price `0` for `10` with time in force `4`. Only `Rejected` with `InvalidPrice`. `find_order` of `#5` is empty.
  - Sequence `8`: add `#1` again at `100` for `10` with time in force `4`. Only `Rejected` with `DuplicateOrderId`. The reason is not `InvalidTimeInForce`. `find_order` of `#1` is still Buy, price `100`, initial `50`, remaining `40`, and filled `0`.
  - Sequence `9`: add buy `#8` at `100` for `10` with time in force `4`. Only `Rejected` with `InvalidTimeInForce`. `find_order` of `#8` is empty. `best_bid` stays price `102`, total `20`, count `1`.
  - Sequence `10`: add buy `#8` at `100` for `10` as `GTC`. Only `Accepted`. Bid `100` is `#1` remaining `40`, then `#2` remaining `30`, then `#8` remaining `10`. That level's total is `80` and its count is `3`.
  - Sequence `11`: cancel `#2`. Only `Cancelled(#2, 30)`. `find_order` of `#2` is empty. Bid `100` is `#1` remaining `40`, then `#8` remaining `10`. That level's total is `50` and its count is `2`.
  - Sequence `12`: add `#2` again at `100` for `10` as `GTC`. Only `Rejected` with `DuplicateOrderId`. `find_order` of `#2` stays empty. Resting orders are `4`. Bid levels are `2`. Ask levels are `1`. `spread` is `3`.
  - After those assertions, add buy `#5` at `100` for `10` as `GTC`. The sequence is `13` and the only event is `Accepted`. This proves `#5` was not stored. It is not part of AC54.
- `St14Tif.Ac56RepeatsAc48ThroughAc54`. Run the AC48 through AC54 chain twice, each time from an empty book, and stop at sequence `12`. The two runs produce the same events, the same sequences, the same query results, and the same resting book. Do not include the extra sequence-`13` add in this comparison.
- `St14Tif.InvalidTimeInForcePrecedesFokAndPostOnly`. On a fresh book, rest one sell at `100` for `10` as `GTC`. Then add a buy at `100` for `10` with time in force `4`. The only event is `Rejected` with `InvalidTimeInForce`. The reason is not `PostOnlyWouldCross` and not `FokInsufficientLiquidity`. The sell still rests. `find_order` of the rejected buy is empty. A later `GTC` add of that same buy id is accepted and fills the sell.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st14`

## Final Verification
- `cmake -S "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book" -B "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" -DCMAKE_BUILD_TYPE=Debug`
- `cmake --build "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build"`
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st14`
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R 'st1|st2|st3|st4|st5|st6|st7|st8|st9|st10|st11|st12|st13|st14'`

The build stays C++20. AddressSanitizer and UndefinedBehaviorSanitizer belong to story S5 and are not part of sub-task ST14. Do not create `build/` in the session worktree. This plan does not change an implementation file.

## Completion check
- [x] R1–R27 keep their implemented path. This update plans R28 and the AC48 through AC54 chain, including the literal AC54 sequences `11` and `12`.
- [x] `include/lob/types.hpp`, `src/order_book.cpp`, `CMakeLists.txt`, and the R28, AC48 through AC54, and AC56 text were read.
- [x] The invalid time in force used by the planned tests is the integer `4`. AC56 compares two runs of AC48 through AC54 and stops at sequence `12`.
- [x] No implementation file is changed by this plan.
