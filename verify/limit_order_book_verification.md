# Verification: ST3 Price-Time Matching

This run checks the approved S1 specification after ST3. ST1 and ST2 behavior was executed again with the match in place.

## R1 - Command result (Sub-Task: ST1)
Status: PASS

### Implementation
- `include/lob/event.hpp`
- `src/order_book.cpp`
- Each `add` takes one sequence, then increments it. A match keeps that sequence and appends events. The sequence is a field of `CommandResult`, not of `Accepted`, `Rejected`, or `Trade`.

### Evidence
- `./build/st1_rejects`: `ThreeRejectsUseSequencesOneTwoThree` passed. Three rejects returned sequences `1`, `2`, and `3`.
- `./build/st3_match`: `Ac5SweepAndAc11Accounting` passed. The four rests were sequences `1` through `4`, and the sweep was sequence `5` with three events.
- One-off program, compiled with `g++ -std=c++20 -I include` against `build/liblob.a`, running AC1 through AC6 on one book: sequences `1`, `2`, `3`, `4`, `5`, `6`. The sweep had `3` events. The quantity-`0` add had `1` event. After that add the best bid was `100`, the best ask was `105`, and bid `100` held `2` orders with total `40`.

### Acceptance Criteria
- AC10: PASS

## R2 - Reject a zero quantity (Sub-Task: ST1)
Status: PASS

### Implementation
- `src/order_book.cpp`
- Quantity `0` is the first check. It returns one `Rejected` / `InvalidQuantity` and does not match or insert the id.

### Evidence
- `ZeroQuantityIsInvalidQuantityAndDoesNotAcceptTheId` passed. The same id with quantity `0` twice stayed `InvalidQuantity`.
- `ZeroQuantityPrecedesThePriceCheck` passed. Quantity `0` and price `0` returned `InvalidQuantity`.
- `Ac6ZeroQuantityLeavesTheSweptBookUnchanged` passed. After AC5, a quantity-`0` add was sequence `6`, only `InvalidQuantity`, and the swept book was unchanged. Bid `100` was still `#1` remaining `10`, then `#2` remaining `30`. Price `102` was still absent.

### Acceptance Criteria
- AC6: PASS

## R3 - Reject a non-positive price (Sub-Task: ST1)
Status: PASS

### Implementation
- `src/order_book.cpp`
- After a non-zero quantity, price `<= 0` returns one `Rejected` / `InvalidPrice` and does not insert the id.

### Evidence
- `NonPositivePriceIsInvalidPrice` passed. Buy `#9` at price `0` for `10` returned only `InvalidPrice`. Sell `#8` at price `-1` for `10` returned only `InvalidPrice`.
- `RejectedIdIsNotAccepted` passed. A second price-`0` add of `#9` was still `InvalidPrice`.
- `RejectedIdCanRestLater` passed. After that reject, buy `#9` at `100` for `10` was `Accepted` and rested at `100`.

### Acceptance Criteria
- AC7: PASS
- AC8: PASS

## R4 - Reject an id that was already accepted (Sub-Task: ST1)
Status: PASS

### Implementation
- `src/order_book.cpp`
- The id is inserted when `Accepted` is emitted. A fill removes the order from its level and from the resting index. It does not remove the id. A later add returns `DuplicateOrderId` and does not change the book.

### Evidence
- `RestingIdIsRejectedAsDuplicate` passed. A second add of resting `#1` was `DuplicateOrderId`, and the level at `100` stayed `#1` with remaining `50`.
- `Ac9FilledIdStaysDuplicate` passed. After AC5, adding `#1` again was sequence `6` and only `DuplicateOrderId`. Adding `#5` again, which is not resting, was sequence `7` and only `DuplicateOrderId`. The swept book was unchanged both times, and `#5` was not resting at `99` or `110`.

### Acceptance Criteria
- AC8: PASS
- AC9: PASS

## R5 - Rest when the order does not cross (Sub-Task: ST2)
Status: PASS

### Implementation
- `src/order_book.cpp`
- A valid add emits `Accepted`, then matches. When no trade happens, the whole quantity rests at the tail of its price with filled quantity `0`.

### Evidence
- `Ac1ThroughAc4RestWithoutCrossing` passed.
  - Buy `#1` at `100` for `50` on an empty book: sequence `1`, only `Accepted(#1, Buy, 100, 50, GTC)`. `#1` rests with remaining `50` and filled `0`. There is no ask.
  - Buy `#2` at `100` for `30`: only `Accepted`, and the level is `#1` then `#2`.
  - Buy `#3` at `102` for `20`: the best bid is `102`, that level is only `#3`, and price `100` is unchanged.
  - Sell `#4` at `105` for `40`: one `Accepted` and no `Trade`. `#4` rests alone at `105`. The best bid is `102` and the best ask is `105`.
- `BuyBelowTheBestAskRestsAtItsPrice` passed. Buy `#6` at `104` for `15`, with the ask at `105`, was one `Accepted` and no `Trade`, and rests at `104`.

### Acceptance Criteria
- AC1: PASS
- AC2: PASS
- AC3: PASS
- AC4: PASS
- AC8: PASS

## R6 - Match by price, then time, at the maker price (Sub-Task: ST3)
Status: PASS

### Implementation
- `src/order_book.cpp`
- A buy matches asks at or below its price, lowest ask first. A sell matches bids at or above its price, highest bid first. The head of a level is first. Each `Trade` uses the maker price and follows `Accepted`.

### Evidence
- `Ac5SweepAndAc11Accounting` passed. Sell `#5` at `99` for `60` returned sequence `5` and exactly three events: `Accepted(#5, Sell, 99, 60, GTC)`, a trade of `20` against `#3` at `102` with maker remaining `0` and taker remaining `40`, then a trade of `40` against `#1` at `100` with maker remaining `10` and taker remaining `0`.
- `BuySweepsTwoAsksAtMakerPrices` passed. A buy at `101` for `20` against asks at `100` and `101` traded `10` at `100`, then `10` at `101`.
- `SellAtTheBestBidTradesAtThatPrice` passed. A sell at `100` for `4` against a bid at `100` for `10` traded `4` at `100`. The maker remaining was `6` and the taker remaining was `0`.
- `Ac10AndAc12RepeatTheSameSweep` passed. Two fresh books running AC1 through AC5 produced the same sequences, events, and resting book.

### Acceptance Criteria
- AC5: PASS
- AC12: PASS

## R7 - Remove filled orders and empty levels immediately (Sub-Task: ST3)
Status: PASS

### Implementation
- `src/order_book.cpp`
- The traded quantity is the smaller remaining quantity. A maker whose remaining quantity reaches `0` is removed from the level and the resting index before the next fill. An empty level is erased in that step. A partial maker stays at the head, with remaining decreased and filled increased by the trade.

### Evidence
- `Ac5SweepAndAc11Accounting` passed. After the sweep, price `102` had no level and `#3` was not resting. Bid `100` was `#1` with remaining `10` and filled `40`, then `#2` with remaining `30` and filled `0`. The stored total was `40` and the stored count was `2`.
- The first trade reported maker remaining `0` for `#3`. The next trade was against `#1` at `100`.
- `SellAtTheBestBidTradesAtThatPrice` passed. The partly filled bid stayed the only order at `100`, with remaining `6`, filled `4`, total `6`, and count `1`.

### Acceptance Criteria
- AC5: PASS
- AC11: PASS

## R8 - Rest only a GTC remainder (Sub-Task: ST3)
Status: PASS

### Implementation
- `src/order_book.cpp`
- After the trades, a taker with remaining quantity above `0` rests at its own price and no further event is added. A taker with remaining quantity `0` is not inserted. The result has no `Cancelled` event. The id stays accepted.

### Evidence
- `Ac5SweepAndAc11Accounting` passed. The sweep result had three events. `#5` was not resting at `99`, `100`, `102`, or `105`. `#4` still rested alone at `105` for `40`.
- `TakerRemainderRestsAtItsOwnPrice` passed. Sell `#2` at `99` for `25` against a bid of `10` at `100` returned two events: `Accepted` for `25`, then one trade of `10` at `100` with taker remaining `15`. `#2` rested alone at `99` with remaining `15` and filled `10`. The bid at `100` was gone.
- `Ac9FilledIdStaysDuplicate` passed. Fully filled `#5` was still `DuplicateOrderId` on a later add.

### Acceptance Criteria
- AC5: PASS
- AC11: PASS

## R9 - The book is consistent after every add (Sub-Task: ST2 and ST3)
Status: PASS

### Implementation
- `src/order_book.cpp`
- `best_bid` is the first bid price. `best_ask` is the first ask price. `level_at` returns the stored total, the stored count, and the FIFO orders with remaining, filled, and cancelled quantities.

### Evidence
- `Ac1ThroughAc4RestWithoutCrossing` passed. After AC4 the best bid `102` was below the best ask `105`, and each checked level's stored total matched the sum of its remaining quantities.
- `Ac5SweepAndAc11Accounting` passed. After the sweep the best bid was `100` and the best ask was `105`. `#1` filled `40` plus remaining `10` equals original `50`. `#2` filled `0` plus remaining `30` equals `30`. `#4` filled `0` plus remaining `40` equals `40`. Cancelled was `0` on those orders. `#3` and `#5` were not resting. `#3`'s trade quantity was `20` and its maker remaining was `0`. `#5`'s last trade left taker remaining `0` against the accepted quantity `60`.
- `BuySweepsTwoAsksAtMakerPrices` passed. Both asks were removed and the buy did not rest. Neither side had a best price.
- The one-off AC1 through AC6 run left the best bid at `100` and the best ask at `105` after the rejected add.

### Acceptance Criteria
- AC3: PASS
- AC4: PASS
- AC5: PASS
- AC11: PASS
- AC12: PASS

# Final Status
PASS

## Issues
- None. `./build/st1_rejects` passed 5 tests, `./build/st2_rest` passed 5 tests, and `./build/st3_match` passed 7 tests.
- AC1 through AC12 passed.
- S2, S3, S4, and S5 are outside this specification. They still need their own prototype before they are specified.

## Traceability
- R1 -> ST1 -> `plan/limit_order_book_plan.md` -> `src/order_book.cpp` -> reject, rest, and sweep sequences, plus AC1–AC6 sequences `1` through `6` -> AC10 PASS -> PASS
- R2 -> ST1 -> plan -> `src/order_book.cpp` -> zero-quantity tests and AC6 -> AC6 PASS -> PASS
- R3 -> ST1 -> plan -> `src/order_book.cpp` -> price tests and AC8 -> AC7 PASS, AC8 PASS -> PASS
- R4 -> ST1 -> plan -> accepted id kept after a fill -> resting `#1` and filled `#5` both `DuplicateOrderId` -> AC8 PASS, AC9 PASS -> PASS
- R5 -> ST2 -> plan -> rest after a match loop that does not trade -> `./build/st2_rest` 5 passed -> AC1–AC4 PASS, AC8 PASS -> PASS
- R6 -> ST3 -> plan -> `src/order_book.cpp` match -> AC5, the buy sweep, the sell at the best bid, and AC12 -> AC5 PASS, AC12 PASS -> PASS
- R7 -> ST3 -> plan -> filled maker and empty level removed -> AC5 book and the partial bid -> AC5 PASS, AC11 PASS -> PASS
- R8 -> ST3 -> plan -> remainder rest and full fill left out of the book -> AC5 and the remainder sell -> AC5 PASS, AC11 PASS -> PASS
- R9 -> ST2 and ST3 -> plan -> level totals, best prices, and quantity sums -> rest and sweep tests -> AC3 PASS, AC4 PASS, AC5 PASS, AC11 PASS, AC12 PASS -> PASS
