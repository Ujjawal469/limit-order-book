# Verification: ST7 trace

This run checks the approved specification after ST7. ST1 through ST6 were executed again. `tests/st7_trace.cpp` now holds the eight-add chain. The engine was not changed.

Commands on 6 Dec 2026:

- `./build/st1_rejects` passed 5 tests.
- `./build/st2_rest` passed 5 tests.
- `./build/st3_match` passed 7 tests.
- `./build/st4_ioc` passed 7 tests.
- `./build/st5_fok` passed 8 tests.
- `./build/st6_post_only` passed 7 tests.
- `./build/st7_trace` passed 2 tests: `Ac28AndAc29RepeatTheEightAdds` and `Ac27FilledFokIdStaysDuplicate`.
- `ctest --test-dir build --output-on-failure -R 'st1|st2|st3|st4|st5|st6|st7'` passed 7 of 7.
- A one-off program, compiled with `g++ -std=c++20 -I include` against `build/liblob.a`, printed the books below. It is not part of the repository.

## R1 - Command result (Sub-Task: ST1)
Status: PASS

### Implementation
- `src/order_book.cpp`
- Each `add` takes one sequence before the checks. IOC, FOK, and PostOnly keep that one sequence for every event they return.

### Evidence
- `./build/st1_rejects` passed 5 tests.
- The one-off eight adds returned sequences `1` through `8`. The IOC at sequence `3` held 3 events. The FOK fill at sequence `5` held 2 events. The PostOnly reject at sequence `7` held 1 event. The IOC at sequence `8` held 2 events.

### Acceptance Criteria
- AC10: PASS
- AC28: PASS

## R2 - Reject a zero quantity (Sub-Task: ST1)
Status: PASS

### Implementation
- `src/order_book.cpp`
- Quantity `0` is the first check for GTC, IOC, FOK, and PostOnly.

### Evidence
- `./build/st1_rejects` passed 5 tests.
- `./build/st3_match` passed 7 tests.
- The one-off IOC buy `#1` at `100` for `0` was sequence `1` and only `InvalidQuantity`. A later GTC of `#1` was `Accepted`.
- `./build/st6_post_only` passed the PostOnly quantity-`0` case as `InvalidQuantity`.

### Acceptance Criteria
- AC6: PASS

## R3 - Reject a non-positive price (Sub-Task: ST1)
Status: PASS

### Implementation
- `src/order_book.cpp`
- A non-positive price is the second check.

### Evidence
- `./build/st1_rejects` passed 5 tests.
- `./build/st2_rest` passed 5 tests.
- The one-off IOC buy `#2` at price `0` for `10` was sequence `2` and only `InvalidPrice`.

### Acceptance Criteria
- AC7: PASS
- AC8: PASS

## R4 - Reject an id that was already accepted (Sub-Task: ST1)
Status: PASS

### Implementation
- `src/order_book.cpp`
- The duplicate check stays before the FOK size check and the PostOnly cross check. An accepted id is kept after a fill and after an IOC cancel. A rejected id is not inserted.

### Evidence
- `./build/st3_match` passed 7 tests.
- After the one-off AC15 book, which was empty, adding `#5` again as `FOK` was sequence `6` and only `DuplicateOrderId`. The book stayed empty.
- After the one-off AC18 book, adding `#8` again as `IOC` was sequence `9` and only `DuplicateOrderId`. Ask `110` stayed `#6` remaining `15`.
- Adding rejected `#4` later was `Accepted`. Adding rejected `#7` later was `Accepted`. Ask `110` was still `#6` remaining `15`.

### Acceptance Criteria
- AC8: PASS
- AC9: PASS
- AC26: PASS
- AC27: PASS

## R5 - Rest when the order does not cross (Sub-Task: ST2)
Status: PASS

### Implementation
- `src/order_book.cpp`
- A non-crossing GTC rests at the tail. A non-crossing PostOnly uses that same rest.

### Evidence
- `./build/st2_rest` passed 5 tests.
- The one-off AC23 PostOnly buy joined bid `100` behind `#1`. The level was `#1` remaining `10`, then `#2` remaining `5`, total `15`.
- A PostOnly buy at `100` against an ask at `105` was only `Accepted`. The best bid was `100` and the best ask was `105`.

### Acceptance Criteria
- AC1: PASS
- AC2: PASS
- AC3: PASS
- AC4: PASS
- AC8: PASS
- AC23: PASS

## R6 - Match by price, then time, at the maker price (Sub-Task: ST3)
Status: PASS

### Implementation
- `src/order_book.cpp`
- `match` is unchanged. IOC and a successful FOK use it. The trade price is the maker price.

### Evidence
- `./build/st3_match` passed 7 tests.
- The one-off IOC `#3` traded `20` at `100`. The FOK `#5` traded `40` at `105`.
- `./build/st4_ioc` passed 7 tests. `./build/st5_fok` passed 8 tests.

### Acceptance Criteria
- AC5: PASS
- AC12: PASS
- AC13: PASS
- AC15: PASS
- AC20: PASS
- AC21: PASS
- AC25: PASS

## R7 - Remove filled orders and empty levels immediately (Sub-Task: ST3)
Status: PASS

### Implementation
- `src/order_book.cpp`
- A filled maker and an empty level are removed before the next fill. A partial maker stays at the head.

### Evidence
- `./build/st3_match` passed 7 tests.
- `./build/st5_fok` passed 8 tests, including the partial maker left at the head.
- After the one-off FOK `#5`, the next add rested on an empty book. Sell `110` was the only level at the end of the eight adds, so the earlier ask levels were gone.

### Acceptance Criteria
- AC5: PASS
- AC11: PASS
- AC13: PASS
- AC15: PASS
- AC20: PASS
- AC21: PASS

## R8 - Rest only a GTC remainder (Sub-Task: ST3)
Status: PASS

### Implementation
- `src/order_book.cpp`
- A GTC remainder rests and emits no `Cancelled`. A full GTC fill does not rest. IOC and FOK do not use this rest for a taker remainder.

### Evidence
- `./build/st3_match` passed 7 tests.
- The one-off full FOK had 2 events and no `Cancelled`. The full chain left no bid.

### Acceptance Criteria
- AC5: PASS
- AC11: PASS

## R9 - The book is consistent after every add (Sub-Task: ST2 and ST3)
Status: PASS

### Implementation
- `src/order_book.cpp`
- The best bid is the highest resting bid. The best ask is the lowest resting ask. Level totals follow the resting orders.

### Evidence
- `./build/st2_rest` passed 5 tests.
- `./build/st3_match` passed 7 tests.
- After the eight adds, the best bid was none and the best ask was `110`. Sell `110` was count `1`, total `15`, `#6` remaining `15`, filled `0`, cancelled `0`. Buy `100` was empty.

### Acceptance Criteria
- AC3: PASS
- AC4: PASS
- AC5: PASS
- AC11: PASS
- AC12: PASS

## R10 - An IOC matches and cancels any remainder (Sub-Task: ST4)
Status: PASS

### Implementation
- `include/lob/event.hpp`
- `src/order_book.cpp`
- A valid IOC emits `Accepted`, matches, and does not rest. A remainder ends with `Cancelled`. A complete fill has no `Cancelled`.

### Evidence
- `./build/st4_ioc` passed 7 tests.
- The one-off buy `#3` at `100` for `50` as `IOC` was sequence `3` with `Accepted`, a trade of `20` at `100` with taker remaining `30`, and `Cancelled` quantity `30`.
- The one-off buy `#8` at `100` for `12` as `IOC`, after the PostOnly ask at `110`, was sequence `8` with `Accepted` and `Cancelled` quantity `12`. There was no trade. Buy `100` was empty. `#6` still rested at `110` for `15`.

### Acceptance Criteria
- AC13: PASS
- AC18: PASS
- AC19: PASS
- AC20: PASS
- AC25: PASS

## R11 - A FOK fills completely or not at all (Sub-Task: ST5)
Status: PASS

### Implementation
- `include/lob/types.hpp`
- `src/order_book.cpp`
- A short crossing sum returns `FokInsufficientLiquidity` and does not insert the id. A sufficient sum fills the whole order, does not rest, and emits no `Cancelled`.

### Evidence
- `./build/st5_fok` passed 8 tests.
- The one-off buy `#4` at `105` for `50` as `FOK` was sequence `4` and only `FokInsufficientLiquidity`.
- Buy `#5` at `105` for `40` as `FOK` was sequence `5` with `Accepted` and one trade of `40` at `105`, both remainings `0`. There was no `Cancelled`.

### Acceptance Criteria
- AC14: PASS
- AC15: PASS
- AC21: PASS
- AC22: PASS

## R12 - A PostOnly rests only when it would not trade (Sub-Task: ST6)
Status: PASS

### Implementation
- `include/lob/types.hpp`
- `src/order_book.cpp`
- After the three rejects, a buy crosses when an ask exists and the buy price is greater than or equal to the best ask. A sell crosses when a bid exists and the sell price is less than or equal to the best bid. A cross returns `PostOnlyWouldCross` and does not insert the id. Otherwise the order is accepted and rested at the tail.

### Evidence
- `./build/st6_post_only` passed 7 tests.
- The one-off sell `#6` at `110` for `15` as `PostOnly`, on the empty book after AC15, was sequence `6` and only `Accepted`. It rested alone at `110` with remaining `15`, filled `0`, and cancelled `0`.
- Buy `#7` at `110` for `10` as `PostOnly` was sequence `7` and only `PostOnlyWouldCross`. `#6` stayed remaining `15` and filled `0`.
- AC23: PostOnly buy `#2` at `100` for `5` was one `Accepted` and joined behind GTC `#1`.
- AC24: PostOnly sell `#2` at `100` for `10` against a bid at `100` was only `PostOnlyWouldCross`. The bid stayed remaining `10`.
- A PostOnly buy at `100` against an ask at `105` was only `Accepted`, with best bid `100` and best ask `105`. A PostOnly sell at `105` against a bid at `100` was only `Accepted`, with the same two best prices.

### Acceptance Criteria
- AC16: PASS
- AC17: PASS
- AC23: PASS
- AC24: PASS

## R13 - S2 adds use the same command result (Sub-Task: ST4, ST5, and ST6)
Status: PASS

### Implementation
- `src/order_book.cpp`
- One add consumes one sequence. Quantity `0`, a non-positive price, and a duplicate id stay ahead of `FokInsufficientLiquidity` and `PostOnlyWouldCross`.

### Evidence
- The eight adds were sequences `1` through `8`, with no repeated or skipped number.
- The IOC quantity-`0` add was `InvalidQuantity`. The IOC price-`0` add was `InvalidPrice`. The duplicate of `#8` was `DuplicateOrderId`, not a second cancel.
- Running the eight adds twice produced the same event text and the same resting book.

### Acceptance Criteria
- AC13: PASS
- AC14: PASS
- AC17: PASS
- AC22: PASS
- AC26: PASS
- AC28: PASS
- AC29: PASS

## R14 - The book stays consistent after an S2 add (Sub-Task: ST7)
Status: PASS

### Implementation
- `tests/st7_trace.cpp`
- No engine change. The IOC, FOK, and PostOnly branches leave a rejected id unstored, leave an IOC and a FOK unrested, and keep an accepted IOC id after `Cancelled`.

### Evidence
- `Ac28AndAc29RepeatTheEightAdds` passed. It runs AC13 through AC18 on two fresh books. Each add's sequence is `1` through `8`. Add 3 is `Accepted`, a trade of `20` at `100`, and `Cancelled` for `30`. Add 4 is only `FokInsufficientLiquidity`. Add 5 is `Accepted` and a trade of `40` at `105`, with no `Cancelled`. Add 6 is only `Accepted` for PostOnly `#6`. Add 7 is only `PostOnlyWouldCross`. Add 8 is `Accepted` and `Cancelled` for `12`, with no trade. The two fingerprints match. The only resting order is `#6` at `110` with remaining `15`, filled `0`, and cancelled `0`. There is no bid.
- On that book, adding `#8` again is sequence `9` and only `DuplicateOrderId`. Adding `#4` is `Accepted`. Adding `#7` is `Accepted`. `#6` still has remaining `15`.
- `Ac27FilledFokIdStaysDuplicate` passed. After the first five adds the book is empty. Adding `#5` again is sequence `6` and only `DuplicateOrderId`, and the book stays empty.
- The one-off printout from the ST6 run showed the same eight-add events. This run's repository test is the evidence that those checks still hold.

### Acceptance Criteria
- AC18: PASS
- AC19: PASS
- AC27: PASS
- AC29: PASS

# Final Status
PASS

## Issues
- None. R1 through R14 passed. AC1 through AC29 passed.
- `./build/st1_rejects` passed 5 tests, `./build/st2_rest` passed 5, `./build/st3_match` passed 7, `./build/st4_ioc` passed 7, `./build/st5_fok` passed 8, `./build/st6_post_only` passed 7, and `./build/st7_trace` passed 2.
- S3, S4, and S5 are outside this specification. They still need their own prototype before they are specified.

## Traceability
- R1 -> ST1 -> `plan/limit_order_book_plan.md` -> `src/order_book.cpp` -> sequences `1` through `8` -> AC10 PASS, AC28 PASS -> PASS
- R2 -> ST1 -> plan -> quantity `0` first -> GTC suite and the IOC quantity-`0` add -> AC6 PASS -> PASS
- R3 -> ST1 -> plan -> non-positive price second -> GTC suite and the IOC price-`0` add -> AC7 PASS, AC8 PASS -> PASS
- R4 -> ST1 -> plan -> accepted ids kept, rejected ids not stored -> `#5`, `#8`, `#4`, and `#7` -> AC8 PASS, AC9 PASS, AC26 PASS, AC27 PASS -> PASS
- R5 -> ST2 -> plan -> GTC rest and PostOnly tail -> `./build/st2_rest` and AC23 -> AC1–AC4 PASS, AC8 PASS, AC23 PASS -> PASS
- R6 -> ST3 -> plan -> `match` -> GTC, IOC, and FOK trades -> AC5 PASS, AC12 PASS, AC13 PASS, AC15 PASS, AC20 PASS, AC21 PASS, AC25 PASS -> PASS
- R7 -> ST3 -> plan -> empty levels removed -> sweep suites and the chain ending with only `#6` -> AC5 PASS, AC11 PASS, AC13 PASS, AC15 PASS, AC20 PASS, AC21 PASS -> PASS
- R8 -> ST3 -> plan -> GTC remainder only -> `./build/st3_match` -> AC5 PASS, AC11 PASS -> PASS
- R9 -> ST2 and ST3 -> plan -> best prices and level totals -> rest, sweep, and the final ask `110` -> AC3 PASS, AC4 PASS, AC5 PASS, AC11 PASS, AC12 PASS -> PASS
- R10 -> ST4 -> plan -> IOC branch -> `./build/st4_ioc` and adds `3` and `8` -> AC13 PASS, AC18 PASS, AC19 PASS, AC20 PASS, AC25 PASS -> PASS
- R11 -> ST5 -> plan -> FOK size check -> `./build/st5_fok` and adds `4` and `5` -> AC14 PASS, AC15 PASS, AC21 PASS, AC22 PASS -> PASS
- R12 -> ST6 -> plan -> PostOnly cross check -> `./build/st6_post_only` and adds `6` and `7` -> AC16 PASS, AC17 PASS, AC23 PASS, AC24 PASS -> PASS
- R13 -> ST4, ST5, and ST6 -> plan -> one sequence per add -> sequences `1` through `8` and the second identical run -> AC13 PASS, AC14 PASS, AC17 PASS, AC22 PASS, AC26 PASS, AC28 PASS, AC29 PASS -> PASS
- R14 -> ST7 -> plan -> `./build/st7_trace` 2 passed -> AC18 PASS, AC19 PASS, AC27 PASS, AC29 PASS -> PASS
