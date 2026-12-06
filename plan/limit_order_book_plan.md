# Implementation Plan: S1 GTC, ST3 Match

## Scope
- Specification: `specify/limit_order_book_spec.md` (`APPROVED`)
- Sub-Tasks: `specify/limit_order_book_subtasks.md`
- This update plans **ST3 only**: R6, R7, R8, and the match half of R9.
- ST1 and ST2 are already implemented. R1–R5 stay in force. The three reject checks stay first, and a valid `GTC` that does not cross still returns one `Accepted` and rests the whole quantity.
- The gap is the crossing branch in `src/order_book.cpp`. It returns the sequence and an empty event list. ST3 replaces that branch with a match.
- AC5, AC11, and AC12 are the ST3 scenarios. AC6, the filled half of AC9, and AC10 can run once AC5's book exists. They stay the same criteria.
- No `IOC`, `FOK`, `PostOnly`, `Cancel`, `Modify`, or query API. Tests keep using `best_bid`, `best_ask`, and `level_at`.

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
- A valid add always emits `Accepted` first. The match step then runs. When the opposite side is empty, or the prices do not meet, the loop trades nothing and the whole remaining quantity rests at the tail, which is the current R5 result.
- ST2's tests stay the guard that this unification did not start trading a non-crossing order.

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
- A taker whose remaining quantity is `0` is not inserted and is not put in the resting index. Its filled quantity equals its original quantity. The result has no `Cancelled` event. The id remains accepted.
- A non-crossing add is the same rule with no trades: the whole original quantity rests, and the only event is `Accepted`.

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

## Final Verification
- `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug`
- `cmake --build build`
- `ctest --test-dir build --output-on-failure -R 'st1|st2|st3'`

The build stays C++20. AddressSanitizer and UndefinedBehaviorSanitizer belong to S5 and are not part of ST3.

## Completion check
- [x] R1–R5 keep their implemented path. R6, R7, R8, and the match half of R9 are planned.
- [x] `include/lob/order_book.hpp`, `src/order_book.cpp`, `tests/st1_rejects.cpp`, `tests/st2_rest.cpp`, and `CMakeLists.txt` were read.
- [x] No implementation file is changed by this plan.
