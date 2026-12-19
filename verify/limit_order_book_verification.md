# Verification: ST14 invalid time in force

This run is `/verify` ST14 on 19 Dec 2026. ST14 is implemented. The commands below ran in the open project folder after the sources there matched the session sources.

Commands on 19 Dec 2026, in the open project folder:

- `cmake -S` the open folder `-B` its `build` with `CMAKE_BUILD_TYPE=Debug`, then `cmake --build`. The build finished.
- `./build/st1_rejects` passed 5 tests: `ThreeRejectsUseSequencesOneTwoThree`, `ZeroQuantityIsInvalidQuantityAndDoesNotAcceptTheId`, `ZeroQuantityPrecedesThePriceCheck`, `NonPositivePriceIsInvalidPrice`, and `RejectedIdIsNotAccepted`.
- `./build/st2_rest` passed 5 tests: `Ac1ThroughAc4RestWithoutCrossing`, `ZeroQuantityAfterARestLeavesTheBookUnchanged`, `RejectedIdCanRestLater`, `RestingIdIsRejectedAsDuplicate`, and `BuyBelowTheBestAskRestsAtItsPrice`.
- `./build/st3_match` passed 7 tests: `Ac5SweepAndAc11Accounting`, `Ac6ZeroQuantityLeavesTheSweptBookUnchanged`, `Ac9FilledIdStaysDuplicate`, `Ac10AndAc12RepeatTheSameSweep`, `BuySweepsTwoAsksAtMakerPrices`, `SellAtTheBestBidTradesAtThatPrice`, and `TakerRemainderRestsAtItsOwnPrice`.
- `./build/st4_ioc` passed 7 tests: `Ac13PartialIocCancelsTheRemainder`, `Ac19CompleteFillEmitsNoCancelled`, `Ac20SweepTwoAsksThenCancel`, `Ac25IocSellCancelsTheRemainder`, `Ac18ZeroFillIocIsAcceptedThenCancelled`, `Ac26IocRejectsComeFirst`, and `Ac26CancelledIocIdStaysDuplicate`.
- `./build/st5_fok` passed 8 tests: `Ac14AndAc15ThenFilledIdStaysDuplicate`, `RejectedFokIdCanBeAddedLater`, `Ac21PartialMakerStaysAtTheHead`, `Ac22EmptyBookRejectsAndTheIdCanRestLater`, `SellAboveTheBestBidDoesNotCross`, `SellEqualToTheBestBidFillsAndDoesNotRest`, `QuantityAndPriceRejectsPrecedeTheSizeCheck`, and `RestingIdSubmittedAsFokDoesNotTrade`.
- `./build/st6_post_only` passed 7 tests: `Ac16AndAc17ThenRejectedIdCanBeAddedLater`, `Ac23JoinsTheTail`, `Ac24SellAtTheBestBidIsRejected`, `BuyBelowTheBestAskRests`, `SellAboveTheBestBidRests`, `QuantityAndPriceRejectsPrecedeTheCrossCheck`, and `RestingIdSubmittedAsPostOnlyDoesNotTrade`.
- `./build/st7_trace` passed 2 tests: `Ac28AndAc29RepeatTheEightAdds` and `Ac27FilledFokIdStaysDuplicate`.
- `./build/st8_cancel` passed 6 tests: `Ac30ThroughAc32CancelTailMiddleAndHead`, `Ac45CancelledIdStaysDuplicate`, `LastOrderRemovesTheLevel`, `CancelMiddleAskLeavesTheOthersInOrder`, `UnknownOnAnEmptyBook`, and `CancelFilledIdDoesNotChangeTheBook`.
- `./build/st9_modify` passed 3 tests: `Ac33ThroughAc36KeepPlaceThenMove`, `Ac41ZeroQuantityPrecedesThePriceCheck`, and `RejectsLeaveTheRestingOrderUnchanged`.
- `./build/st10_cross` passed 2 tests: `Ac44RepeatsTheChainAndFilledIdStaysDuplicate` and `Ac43RemainderRestsAtTheNewPrice`.
- `./build/st11_quotes` passed 2 tests: `Ac46ThenAc47` and `Ac48BothSides`.
- `./build/st12_depth` passed 1 test: `Ac46DepthThenAc48AndAc49`.
- `./build/st13_find` passed 4 tests: `Ac46AndAc47Find`, `Ac49FindOmitsCancelled`, `Ac54CancelledIdIsNotFound`, and `Ac55FilledIdIsNotFound`.
- `./build/st14_tif` passed 3 tests: `Ac48ThroughAc54`, `Ac56RepeatsAc48ThroughAc54`, and `InvalidTimeInForcePrecedesFokAndPostOnly`.
- `ctest --test-dir build --output-on-failure -R st14` passed 1 of 1.
- `ctest --test-dir build --output-on-failure -R 'st1|st2|st3|st4|st5|st6|st7|st8|st9|st10|st11|st12|st13|st14'` passed 14 of 14.

## R1 - Command result (Sub-Task: ST1)
Status: PASS

### Implementation
- `src/order_book.cpp`
- Each `add` takes one sequence before the checks. The sequence stays on the result.

### Evidence
- `./build/st1_rejects` passed 5 tests.
- `./build/st3_match` passed 7 tests, including `Ac10AndAc12RepeatTheSameSweep`.
- `Ac28AndAc29RepeatTheEightAdds` passed.

### Acceptance Criteria
- AC10: PASS
- AC28: PASS

## R2 - Reject a zero quantity (Sub-Task: ST1)
Status: PASS

### Implementation
- `src/order_book.cpp`
- Quantity `0` is the first add check.

### Evidence
- `./build/st1_rejects` passed 5 tests, including `ZeroQuantityIsInvalidQuantityAndDoesNotAcceptTheId` and `ZeroQuantityPrecedesThePriceCheck`.
- `./build/st3_match` passed 7 tests, including `Ac6ZeroQuantityLeavesTheSweptBookUnchanged`.
- `Ac48ThroughAc54` passed. Sequence `6` added buy `#5` at `100` for `0` with time in force `4`. The only event was `Rejected` with `InvalidQuantity`.

### Acceptance Criteria
- AC6: PASS
- AC50: PASS

## R3 - Reject a non-positive price (Sub-Task: ST1)
Status: PASS

### Implementation
- `src/order_book.cpp`
- A non-positive price is the second add check.

### Evidence
- `./build/st1_rejects` passed 5 tests, including `NonPositivePriceIsInvalidPrice`.
- `./build/st2_rest` passed 5 tests.
- `Ac48ThroughAc54` passed. Sequence `7` added buy `#5` at price `0` for `10` with time in force `4`. The only event was `Rejected` with `InvalidPrice`.

### Acceptance Criteria
- AC7: PASS
- AC8: PASS
- AC51: PASS

## R4 - Reject an id that was already accepted (Sub-Task: ST1)
Status: PASS

### Implementation
- `src/order_book.cpp`
- An accepted id stays accepted. A rejected id is not stored.

### Evidence
- `./build/st3_match` passed 7 tests, including `Ac9FilledIdStaysDuplicate`.
- `Ac27FilledFokIdStaysDuplicate` passed.
- `Ac26IocRejectsComeFirst` and `Ac26CancelledIocIdStaysDuplicate` passed inside `./build/st4_ioc`.
- `Ac45CancelledIdStaysDuplicate` passed.
- `Ac48ThroughAc54` passed. Sequence `8` added `#1` again with time in force `4`. The only event was `Rejected` with `DuplicateOrderId`. Sequence `12` added `#2` again as `GTC`. The only event was `Rejected` with `DuplicateOrderId`.
- After the AC48 through AC54 chain, a `GTC` add of `#5` was sequence `13` and only `Accepted`.

### Acceptance Criteria
- AC8: PASS
- AC9: PASS
- AC26: PASS
- AC27: PASS
- AC52: PASS
- AC54: PASS
- AC55: PASS

## R5 - Rest when the order does not cross (Sub-Task: ST2)
Status: PASS

### Implementation
- `src/order_book.cpp`
- A non-crossing GTC emits only `Accepted` and rests at the tail of its price.

### Evidence
- `./build/st2_rest` passed 5 tests, including `Ac1ThroughAc4RestWithoutCrossing` and `BuyBelowTheBestAskRestsAtItsPrice`.
- Those tests read the quote's price field. The expected prices are unchanged.

### Acceptance Criteria
- AC1: PASS
- AC2: PASS
- AC3: PASS
- AC4: PASS

## R6 - Match by price, then time, at the maker price (Sub-Task: ST3)
Status: PASS

### Implementation
- `src/order_book.cpp`
- `match` trades at the maker price, oldest order first inside a price.

### Evidence
- `./build/st3_match` passed 7 tests, including `Ac5SweepAndAc11Accounting` and `BuySweepsTwoAsksAtMakerPrices`.
- `./build/st4_ioc` passed 7 tests.
- `./build/st5_fok` passed 8 tests.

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
- A filled maker and an empty level are removed before the next fill.

### Evidence
- `Ac5SweepAndAc11Accounting` passed.
- `Ac13PartialIocCancelsTheRemainder`, `Ac20SweepTwoAsksThenCancel`, and `Ac21PartialMakerStaysAtTheHead` passed.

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
- A GTC remainder rests. A full fill does not rest and does not emit `Cancelled`.

### Evidence
- `./build/st3_match` passed 7 tests, including `Ac5SweepAndAc11Accounting` and `TakerRemainderRestsAtItsOwnPrice`.

### Acceptance Criteria
- AC5: PASS
- AC11: PASS

## R9 - The book is consistent after every add (Sub-Task: ST2 and ST3)
Status: PASS

### Implementation
- `src/order_book.cpp`
- Level totals and counts are maintained on rest and match. `best_bid` and `best_ask` return that stored total and count with the price.

### Evidence
- `./build/st2_rest` passed 5 tests.
- `./build/st3_match` passed 7 tests, including `Ac10AndAc12RepeatTheSameSweep`.
- The price comparisons in those tests passed against the quote's price field.

### Acceptance Criteria
- AC3: PASS
- AC4: PASS
- AC5: PASS
- AC11: PASS
- AC12: PASS

## R10 - An IOC matches and cancels any remainder (Sub-Task: ST4)
Status: PASS

### Implementation
- `src/order_book.cpp`
- A valid IOC is accepted, matches, does not rest, and cancels any remainder.

### Evidence
- `./build/st4_ioc` passed 7 tests: `Ac13PartialIocCancelsTheRemainder`, `Ac19CompleteFillEmitsNoCancelled`, `Ac20SweepTwoAsksThenCancel`, `Ac25IocSellCancelsTheRemainder`, `Ac18ZeroFillIocIsAcceptedThenCancelled`, `Ac26IocRejectsComeFirst`, and `Ac26CancelledIocIdStaysDuplicate`.

### Acceptance Criteria
- AC13: PASS
- AC18: PASS
- AC19: PASS
- AC20: PASS
- AC25: PASS

## R11 - A FOK fills completely or not at all (Sub-Task: ST5)
Status: PASS

### Implementation
- `src/order_book.cpp`
- A FOK that cannot fill completely is rejected and does not change the book. A FOK that can fill does so and does not rest.

### Evidence
- `./build/st5_fok` passed 8 tests, including `Ac14AndAc15ThenFilledIdStaysDuplicate`, `Ac21PartialMakerStaysAtTheHead`, and `Ac22EmptyBookRejectsAndTheIdCanRestLater`.

### Acceptance Criteria
- AC14: PASS
- AC15: PASS
- AC21: PASS
- AC22: PASS

## R12 - A PostOnly rests only when it would not trade (Sub-Task: ST6)
Status: PASS

### Implementation
- `src/order_book.cpp`
- A crossing PostOnly is rejected. A non-crossing PostOnly rests.

### Evidence
- `./build/st6_post_only` passed 7 tests, including `Ac16AndAc17ThenRejectedIdCanBeAddedLater`, `Ac23JoinsTheTail`, and `Ac24SellAtTheBestBidIsRejected`.

### Acceptance Criteria
- AC16: PASS
- AC17: PASS
- AC23: PASS
- AC24: PASS

## R13 - S2 adds use the same command result (Sub-Task: ST4 for IOC)
Status: PASS

### Implementation
- `src/order_book.cpp`
- One add returns one sequence. Quantity `0`, a non-positive price, and a duplicate id run before the invalid-time-in-force check, the FOK check, and the PostOnly check.

### Evidence
- `./build/st4_ioc`, `./build/st5_fok`, and `./build/st6_post_only` passed.
- `Ac28AndAc29RepeatTheEightAdds` passed.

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
- `src/order_book.cpp`
- An IOC id stays accepted. A filled FOK id stays accepted. A rejected FOK or PostOnly id does not.

### Evidence
- `./build/st7_trace` passed 2 tests: `Ac28AndAc29RepeatTheEightAdds` and `Ac27FilledFokIdStaysDuplicate`.

### Acceptance Criteria
- AC18: PASS
- AC19: PASS
- AC27: PASS
- AC29: PASS

## R15 - Cancel a resting order (Sub-Task: ST8)
Status: PASS

### Implementation
- `src/order_book.cpp`
- Cancel of a resting id emits one `Cancelled` for the remaining quantity and unlinks that order.

### Evidence
- `./build/st8_cancel` passed 6 tests, including `Ac30ThroughAc32CancelTailMiddleAndHead`, `LastOrderRemovesTheLevel`, and `CancelMiddleAskLeavesTheOthersInOrder`.
- `Ac48ThroughAc54` passed. Sequence `11` cancelled `#2`. The only event was `Cancelled(#2, 30)`.

### Acceptance Criteria
- AC30: PASS
- AC31: PASS
- AC32: PASS
- AC45: PASS
- AC54: PASS

## R16 - Reject a cancel of an id that is not resting (Sub-Task: ST8)
Status: PASS

### Implementation
- `src/order_book.cpp`
- Cancel of an id that is not resting is `UnknownOrderId`. The book is unchanged.

### Evidence
- `UnknownOnAnEmptyBook` and `CancelFilledIdDoesNotChangeTheBook` passed.
- `Ac44RepeatsTheChainAndFilledIdStaysDuplicate` passed. That chain includes the AC39 book and then cancel of `#4` and `#99`.

### Acceptance Criteria
- AC40: PASS

## R17 - Keep place when a modify does not increase the quantity (Sub-Task: ST9)
Status: PASS

### Implementation
- `src/order_book.cpp`
- The same price with a remaining quantity that does not grow emits one `Modified` and keeps FIFO place.

### Evidence
- `Ac33ThroughAc36KeepPlaceThenMove` passed.
- `Ac48ThroughAc54` passed. Sequence `5` modified `#1` to price `100` and quantity `40`. The only event was `Modified(#1, 100, 100, 50, 40, true)`.

### Acceptance Criteria
- AC33: PASS
- AC34: PASS
- AC49: PASS

## R18 - Lose place when a modify increases the quantity or changes the price (Sub-Task: ST10 for the crossing half)
Status: PASS

### Implementation
- `src/order_book.cpp`
- A larger quantity, or a new price, loses place. A crossing modify emits `Modified` and then one `Trade` per fill. A remainder rests at the new price. A full fill emits no `Cancelled`.

### Evidence
- `Ac33ThroughAc36KeepPlaceThenMove` passed.
- `Ac43RemainderRestsAtTheNewPrice` passed.
- `Ac44RepeatsTheChainAndFilledIdStaysDuplicate` passed. That chain includes the crossing modifies and the resting PostOnly that matches.

### Acceptance Criteria
- AC35: PASS
- AC36: PASS
- AC37: PASS
- AC38: PASS
- AC42: PASS
- AC43: PASS

## R19 - Reject a modify before it changes the book (Sub-Task: ST9)
Status: PASS

### Implementation
- `src/order_book.cpp`
- Modify checks are quantity `0`, then a non-positive price, then a missing resting id. Those rejects are `InvalidQuantity`, `InvalidPrice`, and `UnknownOrderId`.

### Evidence
- `Ac41ZeroQuantityPrecedesThePriceCheck` passed.
- `RejectsLeaveTheRestingOrderUnchanged` passed.
- `Ac44RepeatsTheChainAndFilledIdStaysDuplicate` passed. That chain includes the three modify rejects after the crossing book.

### Acceptance Criteria
- AC39: PASS
- AC41: PASS

## R20 - Cancel and Modify use the same command result (Sub-Task: ST9 for modify)
Status: PASS

### Implementation
- `src/order_book.cpp`
- `add`, `cancel`, and `modify` share one sequence counter. One command takes one sequence.

### Evidence
- `Ac33ThroughAc36KeepPlaceThenMove` passed.
- `Ac44RepeatsTheChainAndFilledIdStaysDuplicate` passed. The two runs produced the same trace.
- `Ac48ThroughAc54` passed. Modify `#1` was sequence `5`. Cancel `#2` was sequence `11`.

### Acceptance Criteria
- AC30: PASS
- AC33: PASS
- AC39: PASS
- AC44: PASS
- AC49: PASS
- AC54: PASS

## R21 - The book stays consistent after Cancel or Modify (Sub-Task: ST10)
Status: PASS

### Implementation
- `src/order_book.cpp`
- `modify` does not insert or erase an accepted id. A remainder rests on its own side. A filled id stays accepted.

### Evidence
- `Ac45CancelledIdStaysDuplicate` passed.
- `Ac43RemainderRestsAtTheNewPrice` passed.
- `Ac44RepeatsTheChainAndFilledIdStaysDuplicate` passed.

### Acceptance Criteria
- AC43: PASS
- AC44: PASS
- AC45: PASS

## R22 - A query does not change the book or the sequence (Sub-Task: ST11)
Status: PASS

### Implementation
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `best_bid`, `best_ask`, `spread`, `depth`, `find_order`, `total_resting_orders`, `bid_level_count`, and `ask_level_count` are const and do not increment the sequence.

### Evidence
- `Ac46ThenAc47` passed. On an empty book the six quote and count reads ran, and the next add, buy `#1` at `100` for `50` as `GTC`, was sequence `1` and only `Accepted`. After that book, a quantity-`0` add was sequence `2` and only `InvalidQuantity`. Bid `100` was still `#1` remaining `50`.
- `Ac48BothSides` passed. Four `GTC` adds were sequences `1` through `4`, each only `Accepted`. After the six reads, a quantity-`0` add was sequence `5` and only `InvalidQuantity`. Bid `102` was still `#3` remaining `20`. Bid `100` was still `#1` then `#2`. Ask `105` was still `#4` remaining `40`.
- `Ac46DepthThenAc48AndAc49` passed. Empty-book depth reads left the first add at sequence `1`. After the four adds, the depth reads left the modify at sequence `5`. Bid `102` was still `#3` remaining `20`. Bid `100` was still `#1` then `#2`. Ask `105` was still `#4` remaining `40`.
- `Ac46AndAc47Find` passed. On an empty book, `find_order` of `#1` was empty, and the next add was sequence `1` and only `Accepted`. After the find of `#1`, a quantity-`0` add was sequence `2` and only `InvalidQuantity`. `#1` was still resting at `100` for `50`.
- `Ac49FindOmitsCancelled` passed. After the find, `best_bid`, and depth reads, a quantity-`0` add was sequence `6` and only `InvalidQuantity`.
- `Ac48ThroughAc54` passed. After the AC48 reads, modify `#1` was sequence `5`. After the AC53 find and best-bid read, the valid add of `#8` was sequence `10`. After the AC54 find, the duplicate add of `#2` was sequence `12`.

### Acceptance Criteria
- AC46: PASS
- AC47: PASS
- AC48: PASS
- AC53: PASS
- AC54: PASS
- AC56: PASS

## R23 - Best bid and best ask (Sub-Task: ST11)
Status: PASS

### Implementation
- `src/order_book.cpp`
- An empty side returns empty. Otherwise the result is the first level's price, stored total, and stored count.

### Evidence
- `Ac46ThenAc47` passed. Both sides started empty. After buy `#1` at `100` for `50`, `best_bid` was price `100`, total `50`, count `1`, and `best_ask` was empty.
- `Ac48BothSides` passed. `best_bid` was price `102`, total `20`, count `1`. `best_ask` was price `105`, total `40`, count `1`.
- `Ac46DepthThenAc48AndAc49` passed. After the modify, `best_bid` stayed price `102`, total `20`, count `1`.
- `Ac46AndAc47Find` passed the find sentences of AC46 and AC47. `Ac49FindOmitsCancelled` passed the `best_bid` sentence of AC49.
- `Ac48ThroughAc54` passed. After the four adds, `best_bid` was price `102`, total `20`, count `1`, and `best_ask` was price `105`, total `40`, count `1`. After the modify, the quantity-`0` reject, and the invalid-time-in-force reject, `best_bid` stayed price `102`, total `20`, count `1`.

### Acceptance Criteria
- AC46: PASS
- AC47: PASS
- AC48: PASS
- AC49: PASS
- AC50: PASS
- AC53: PASS

## R24 - Spread (Sub-Task: ST11)
Status: PASS

### Implementation
- `src/order_book.cpp`
- `spread` is empty when either side is empty. Otherwise it is the best ask price minus the best bid price.

### Evidence
- `Ac46ThenAc47` passed. `spread` was empty on the empty book and empty with only the bid at `100`.
- `Ac48BothSides` passed. `spread` was `3`.
- `Ac48ThroughAc54` passed. After the four adds, `spread` was `3`. After sequence `12`, `spread` was `3`.

### Acceptance Criteria
- AC46: PASS
- AC47: PASS
- AC48: PASS
- AC54: PASS

## R25 - Depth (Sub-Task: ST12)
Status: PASS

### Implementation
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `depth` walks the requested side from the best price. Each level is a copied price, stored total, and stored count. A count of `0` returns no levels. A longer count returns only the levels that exist. `Quote` has price, total, and count, and no order id.

### Evidence
- `Ac46DepthThenAc48AndAc49` passed. On an empty book, `depth` of one bid level and `depth` of one ask level had no levels.
- After the four `GTC` adds, `depth` of two bid levels was price `102`, total `20`, count `1`, then price `100`, total `80`, count `2`. `depth` of zero bid levels had no levels. `depth` of five bid levels was those same two levels. `depth` of five ask levels was price `105`, total `40`, count `1`.
- After modify `#1` to price `100` and quantity `40`, sequence `5` was only `Modified(#1, 100, 100, 50, 40, true)`. `depth` of two bid levels was price `102`, total `20`, count `1`, then price `100`, total `70`, count `2`.
- `Ac49FindOmitsCancelled` passed the same modify and the same depth of two bids, and it also called `find_order`.
- `Ac48ThroughAc54` passed the same AC48 depth reads and the same AC49 depth of two bids.

### Acceptance Criteria
- AC46: PASS
- AC48: PASS
- AC49: PASS

## R26 - Find a resting order (Sub-Task: ST13)
Status: PASS

### Implementation
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `find_order` looks up `resting_index_` only. A resting id returns `OrderDetail`: side, price, initial, remaining, and filled. `initial` is the order's original quantity. The result has no cancelled field and no id. An id that is not resting returns empty.

### Evidence
- `Ac46AndAc47Find` passed. On an empty book, `find_order` of `#1` was empty. After buy `#1` at `100` for `50` as `GTC`, sequence `1`, `find_order` of `#1` was Buy, price `100`, initial `50`, remaining `50`, and filled `0`. A quantity-`0` add of id `9` was sequence `2` and only `InvalidQuantity`. `find_order` of id `9` was empty. `#1` still rested.
- `Ac49FindOmitsCancelled` passed. After modify `#1` to price `100` and quantity `40`, sequence `5` was only `Modified(#1, 100, 100, 50, 40, true)`. `find_order` of `#1` was Buy, price `100`, initial `50`, remaining `40`, and filled `0`. `level_at` still showed `#1` with original `50` and cancelled `10`. The find result has no cancelled field.
- `Ac48ThroughAc54` passed. After sequence `5`, `find_order` of `#1` was Buy, price `100`, initial `50`, remaining `40`, and filled `0`. After sequence `6` and sequence `7`, `find_order` of `#5` was empty. After sequence `8`, `find_order` of `#1` was still Buy, price `100`, initial `50`, remaining `40`, and filled `0`. After sequence `9`, `find_order` of `#8` was empty. After sequence `11` and sequence `12`, `find_order` of `#2` was empty.
- `Ac54CancelledIdIsNotFound` passed on a shorter book. Cancel `#2` was sequence `7` on that book. AC54's sequences `11` and `12` are the ST14 chain above.
- `Ac55FilledIdIsNotFound` passed. Buy `#1` at `100` for `10` as `GTC` was sequence `1`. Sell `#2` at `100` for `10` as `GTC` was sequence `2`, and the book was empty. `find_order` of `#1` and of `#2` were empty. Adding `#1` again was sequence `3` and only `DuplicateOrderId`. The book stayed empty.

### Acceptance Criteria
- AC46: PASS
- AC47: PASS
- AC49: PASS
- AC52: PASS
- AC53: PASS
- AC54: PASS
- AC55: PASS

## R27 - Resting and level counts (Sub-Task: ST11)
Status: PASS

### Implementation
- `src/order_book.cpp`
- `bid_level_count` and `ask_level_count` are the number of prices on that side. `total_resting_orders` is the sum of the stored level counts.

### Evidence
- `Ac46ThenAc47` passed. The empty book was resting `0`, bid levels `0`, ask levels `0`. After `#1` it was resting `1`, bid levels `1`, ask levels `0`.
- `Ac48BothSides` passed. Resting orders were `4`, bid levels `2`, and ask levels `1`.
- `Ac48ThroughAc54` passed. After the four adds, resting orders were `4`, bid levels `2`, and ask levels `1`. After sequence `12`, resting orders were `4`, bid levels `2`, and ask levels `1`.

### Acceptance Criteria
- AC46: PASS
- AC47: PASS
- AC48: PASS
- AC54: PASS

## R28 - Reject an invalid time in force (Sub-Task: ST14)
Status: PASS

### Implementation
- `include/lob/types.hpp`
- `src/order_book.cpp`
- `InvalidTimeInForce` is appended after `UnknownOrderId`. The six earlier reasons keep their order.
- On `add`, after quantity `0`, a non-positive price, and a duplicate id, and before the FOK size check and the PostOnly cross check, a time in force other than `Gtc`, `Ioc`, `Fok`, or `PostOnly` returns one `Rejected` with `InvalidTimeInForce`. The id is not inserted. `match` and `rest` are not called.
- `cancel` returns `UnknownOrderId` or `Cancelled`. `modify` returns `InvalidQuantity`, `InvalidPrice`, or `UnknownOrderId`. Neither command returns `InvalidTimeInForce`.

### Evidence
- `./build/st14_tif` passed 3 tests. `ctest -R st14` passed 1 of 1. The invalid time in force was the integer `4`.
- `Ac48ThroughAc54` passed. Sequence `6` was only `InvalidQuantity`, and the reason was not `InvalidTimeInForce`. Sequence `7` was only `InvalidPrice`. Sequence `8` was only `DuplicateOrderId`, and the reason was not `InvalidTimeInForce`. Sequence `9` added buy `#8` at `100` for `10` with time in force `4`. The only event was `Rejected` with `InvalidTimeInForce`. `find_order` of `#8` was empty. `best_bid` stayed price `102`, total `20`, count `1`. Sequence `10` added buy `#8` at `100` for `10` as `GTC`. The only event was `Accepted`. Bid `100` was `#1` remaining `40`, then `#2` remaining `30`, then `#8` remaining `10`. That level's total was `80` and its count was `3`.
- After that chain, a `GTC` add of `#5` was sequence `13` and only `Accepted`. `#5` had been rejected at sequence `6` and sequence `7`.
- `InvalidTimeInForcePrecedesFokAndPostOnly` passed. Sell `#1` rested at `100` for `10`. Buy `#2` at `100` for `10` with time in force `4` was sequence `2`. The only event was `Rejected` with `InvalidTimeInForce`. The reason was not `PostOnlyWouldCross` and not `FokInsufficientLiquidity`. The sell still rested. `find_order` of `#2` was empty. A later `GTC` add of `#2` was sequence `3`, with `Accepted` and one `Trade` of `10` at `100`. The book was then empty.
- `Ac56RepeatsAc48ThroughAc54` passed. Two runs of the chain, each from an empty book and stopped at sequence `12`, produced the same events, the same sequences, the same query results, and the same resting book.
- Cancel rejects in `./build/st8_cancel` and `Ac44RepeatsTheChainAndFilledIdStaysDuplicate` were `UnknownOrderId`. Modify rejects in `./build/st9_modify` and that same chain were `InvalidQuantity`, `InvalidPrice`, and `UnknownOrderId`.

### Acceptance Criteria
- AC50: PASS
- AC51: PASS
- AC52: PASS
- AC53: PASS
- AC54: PASS
- AC56: PASS

# Final Status
PASS

## Issues
- None.
- R1 through R28 passed. AC1 through AC56 passed.
- `./build/st14_tif` passed 3 tests. `ctest -R st14` passed 1 of 1. `ctest` st1 through st14 passed 14 of 14.
- S5 is not specified. Sanitizers were not part of this run.

## Traceability
- R1 -> ST1 -> plan -> `src/order_book.cpp` -> `./build/st1_rejects`, `./build/st3_match`, `./build/st7_trace` -> AC10 PASS, AC28 PASS -> PASS
- R2 -> ST1 -> plan -> quantity `0` first -> `./build/st1_rejects`, `./build/st3_match`, and `./build/st14_tif` -> AC6 PASS, AC50 PASS -> PASS
- R3 -> ST1 -> plan -> non-positive price second -> `./build/st1_rejects`, `./build/st2_rest`, and `./build/st14_tif` -> AC7 PASS, AC8 PASS, AC51 PASS -> PASS
- R4 -> ST1 -> plan -> accepted ids kept -> `./build/st3_match`, `./build/st4_ioc`, `./build/st7_trace`, `./build/st8_cancel`, and `./build/st14_tif` -> AC8 PASS, AC9 PASS, AC26 PASS, AC27 PASS, AC52 PASS, AC54 PASS, AC55 PASS -> PASS
- R5 -> ST2 -> plan -> GTC rest -> `./build/st2_rest` -> AC1 PASS, AC2 PASS, AC3 PASS, AC4 PASS -> PASS
- R6 -> ST3 -> plan -> `match` -> `./build/st3_match`, `./build/st4_ioc`, `./build/st5_fok` -> AC5 PASS, AC12 PASS, AC13 PASS, AC15 PASS, AC20 PASS, AC21 PASS, AC25 PASS -> PASS
- R7 -> ST3 -> plan -> empty levels removed -> sweep suites -> AC5 PASS, AC11 PASS, AC13 PASS, AC15 PASS, AC20 PASS, AC21 PASS -> PASS
- R8 -> ST3 -> plan -> GTC remainder only -> `./build/st3_match` -> AC5 PASS, AC11 PASS -> PASS
- R9 -> ST2 and ST3 -> plan -> level totals and the quote price -> `./build/st2_rest` and `./build/st3_match` -> AC3 PASS, AC4 PASS, AC5 PASS, AC11 PASS, AC12 PASS -> PASS
- R10 -> ST4 -> plan -> IOC branch -> `./build/st4_ioc` -> AC13 PASS, AC18 PASS, AC19 PASS, AC20 PASS, AC25 PASS -> PASS
- R11 -> ST5 -> plan -> FOK size check -> `./build/st5_fok` -> AC14 PASS, AC15 PASS, AC21 PASS, AC22 PASS -> PASS
- R12 -> ST6 -> plan -> PostOnly cross check -> `./build/st6_post_only` -> AC16 PASS, AC17 PASS, AC23 PASS, AC24 PASS -> PASS
- R13 -> ST4, ST5, and ST6 -> plan -> one sequence per add -> `./build/st7_trace` -> AC13 PASS, AC14 PASS, AC17 PASS, AC22 PASS, AC26 PASS, AC28 PASS, AC29 PASS -> PASS
- R14 -> ST7 -> plan -> `./build/st7_trace` 2 passed -> AC18 PASS, AC19 PASS, AC27 PASS, AC29 PASS -> PASS
- R15 -> ST8 -> plan -> `./build/st8_cancel` and the ST14 chain -> AC30 PASS, AC31 PASS, AC32 PASS, AC45 PASS, AC54 PASS -> PASS
- R16 -> ST8 -> plan -> `./build/st8_cancel` and the AC44 chain -> AC40 PASS -> PASS
- R17 -> ST9 -> plan -> `./build/st9_modify` and the ST14 chain -> AC33 PASS, AC34 PASS, AC49 PASS -> PASS
- R18 -> ST9 and ST10 -> plan -> `./build/st9_modify` and `./build/st10_cross` -> AC35 PASS, AC36 PASS, AC37 PASS, AC38 PASS, AC42 PASS, AC43 PASS -> PASS
- R19 -> ST9 -> plan -> `./build/st9_modify` and the AC44 chain -> AC39 PASS, AC41 PASS -> PASS
- R20 -> ST9 and ST10 -> plan -> `./build/st9_modify`, `./build/st10_cross`, and `./build/st14_tif` -> AC30 PASS, AC33 PASS, AC39 PASS, AC44 PASS, AC49 PASS, AC54 PASS -> PASS
- R21 -> ST10 -> plan -> `./build/st10_cross` 2 passed -> AC43 PASS, AC44 PASS, AC45 PASS -> PASS
- R22 -> ST11, ST12, ST13, and ST14 -> plan -> eight const reads -> `./build/st11_quotes`, `./build/st12_depth`, `./build/st13_find`, and `./build/st14_tif` -> AC46 PASS, AC47 PASS, AC48 PASS, AC53 PASS, AC54 PASS, AC56 PASS -> PASS
- R23 -> ST11 -> plan -> quote from the first level -> `Ac46ThenAc47`, `Ac48BothSides`, `Ac49FindOmitsCancelled`, and `Ac48ThroughAc54` -> AC46 PASS, AC47 PASS, AC48 PASS, AC49 PASS, AC50 PASS, AC53 PASS -> PASS
- R24 -> ST11 -> plan -> ask price minus bid price -> `./build/st11_quotes` and `./build/st14_tif` -> AC46 PASS, AC47 PASS, AC48 PASS, AC54 PASS -> PASS
- R25 -> ST12 -> plan -> `depth` from the best price -> `Ac46DepthThenAc48AndAc49`, `Ac49FindOmitsCancelled`, and `Ac48ThroughAc54` -> AC46 PASS, AC48 PASS, AC49 PASS -> PASS
- R26 -> ST13 -> plan -> `find_order` from the resting index -> `./build/st13_find` and `./build/st14_tif` -> AC46 PASS, AC47 PASS, AC49 PASS, AC52 PASS, AC53 PASS, AC54 PASS, AC55 PASS -> PASS
- R27 -> ST11 -> plan -> stored counts -> `./build/st11_quotes` and `./build/st14_tif` -> AC46 PASS, AC47 PASS, AC48 PASS, AC54 PASS -> PASS
- R28 -> ST14 -> plan -> invalid time in force after the three add checks -> `./build/st14_tif` 3 passed -> AC50 PASS, AC51 PASS, AC52 PASS, AC53 PASS, AC54 PASS, AC56 PASS -> PASS
