# Implementation Plan: S5 Debug build and the sanitizer build, ST17

## Scope
- Specification: `specify/limit_order_book_spec.md` (`APPROVED`)
- Sub-Tasks: `specify/limit_order_book_subtasks.md`
- This update plans **ST17 only**. It is not implemented by this plan.
- ST17 covers R34 and R35. The linked checks are AC65 and AC66.
- R1 through R33 are already implemented. Their sections below stay that path.
- `/verify` ST15 on 19 Dec 2026 is `UNVERIFIED`. `/verify` ST16 on 19 Dec 2026 is `UNVERIFIED`. Planning ST17 does not re-verify those runs and does not treat them as `PASS`.
- ST17 is a build change. The Debug build stays in `build/` in the open project folder, C++20, with `-Wall -Wextra -Wpedantic -Wshadow -Werror`, and without AddressSanitizer or UndefinedBehaviorSanitizer.
- A separate build in `build-san/`, beside `build/`, compiles the same library and the same tests with AddressSanitizer and UndefinedBehaviorSanitizer together, and with the same warning flags.
- `CMakeLists.txt` currently has no sanitizer option. Add `LOB_SANITIZE`, off by default, so a normal Debug configure of `build/` stays without sanitizers. Configure `build-san/` with `-DLOB_SANITIZE=ON`. Do not enable sanitizers in `build/`.
- Keep the existing tests. Do not add a public query for a filled or cancelled order. Do not weaken `check_invariants()` or a test to obtain a clean sanitizer run. If the sanitizer run reports a real bug, fix the bug and leave the five checks as they are.
- AC66 compares the AC57 through AC62 commands on both builds. The existing `Ac57ThroughAc62` test already asserts the events, the sequences, the resting accounting that `find_order` and `level_at` can read, and the `check_invariants()` results. Both builds run that same test. Do not add a public read of a closed order's ledger quantities.
- Compile and run in the open project folder, `/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book`. That folder already has `build/`. Do not create `build/` or `build-san/` in the session worktree. This plan does not create `build-san/`.

## R1 - Command result (Sub-Task: ST1)

### Files
- `src/order_book.cpp`
- `tests/st3_match.cpp`

### Changes
- Already implemented. One command still takes one sequence before any reject, match, cancel, or modify. The sequence stays on the result.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing sequence tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R 'st1|st2|st3'`
## R2 - Reject a zero quantity (Sub-Task: ST1)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. Quantity `0` is still `InvalidQuantity` before the price check, and the id is not accepted.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST1 reject tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st1`
## R3 - Reject a non-positive price (Sub-Task: ST1)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. A non-positive price is still `InvalidPrice`, and the id is not accepted.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST1 reject tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st1`
## R4 - Reject an id that was already accepted (Sub-Task: ST1)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. An accepted id is still `DuplicateOrderId`, including after the order has filled or been cancelled. The membership test reads the ledger. The reject result stays the same.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing duplicate-id tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R 'st1|st3|st13|st14'`
## R5 - Rest when the order does not cross (Sub-Task: ST2)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. A valid GTC that does not cross still rests at the tail with the original remaining quantity.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST2 rest tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st2`
## R6 - Match by price, then time, at the maker price (Sub-Task: ST3)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. Matching stays price-time at the maker price, with one `Trade` per fill.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST3 match tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st3`
## R7 - Remove filled orders and empty levels immediately (Sub-Task: ST3)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. A filled maker and an empty level still leave the book immediately. That order's accounting stays in the ledger after it leaves.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST3 match tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st3`
## R8 - Rest only a GTC remainder (Sub-Task: ST3)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. A GTC remainder still rests. A full fill still does not rest and still emits no `Cancelled`.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST3 match tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st3`
## R9 - The book is consistent after every add (Sub-Task: ST2 and ST3)

### Files
- `src/order_book.cpp`
- `tests/st2_rest.cpp`
- `tests/st3_match.cpp`

### Changes
- Already implemented. Level totals and counts still match the resting orders after an add.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST2 and ST3 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R 'st2|st3'`
## R10 - An IOC matches and cancels any remainder (Sub-Task: ST4)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. An IOC still matches and cancels any remainder. That cancelled remainder is recorded on the ledger.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST4 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st4`
## R11 - A FOK fills completely or not at all (Sub-Task: ST5)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. A FOK still fills completely or rejects without changing the book. A rejected FOK id is not entered in the ledger.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST5 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st5`
## R12 - A PostOnly rests only when it would not trade (Sub-Task: ST6)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. A crossing PostOnly is still rejected and not accepted. A non-crossing PostOnly still rests.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST6 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st6`
## R13 - S2 adds use the same command result (Sub-Task: ST4)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. IOC, FOK, and PostOnly adds still use the same sequence and event list.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing S2 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R 'st4|st5|st6|st7'`
## R14 - The book stays consistent after an S2 add (Sub-Task: ST7)

### Files
- `tests/st7_trace.cpp`

### Changes
- Already implemented. The S2 trace still produces the same events and the same book.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST7 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st7`
## R15 - Cancel a resting order (Sub-Task: ST8)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. Cancel still removes a resting order and emits `Cancelled` for the remaining quantity. Remaining `0` and the cancelled quantity are written into the ledger before the order leaves the level.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST8 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st8`
## R16 - Reject a cancel of an id that is not resting (Sub-Task: ST8)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. Cancel of an id that is not resting is still `UnknownOrderId`, and the book is unchanged.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST8 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st8`
## R17 - Keep place when a modify does not increase the quantity (Sub-Task: ST9)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. A same-price modify that does not grow the remaining quantity still keeps place. The ledger is updated when that modify decreases the quantity.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST9 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st9`
## R18 - Lose place when a modify increases the quantity or changes the price (Sub-Task: ST10)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. A larger quantity or a new price still loses place. A crossing modify still matches. The ledger is updated for the new initial, remaining, filled, and cancelled quantities.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST9 and ST10 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R 'st9|st10'`
## R19 - Reject a modify before it changes the book (Sub-Task: ST9)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. Modify checks stay `new_qty == 0`, then `new_price <= 0`, then a missing resting id.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST9 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st9`
## R20 - Cancel and Modify use the same command result (Sub-Task: ST9)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. Cancel and modify still take the shared sequence.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST8 and ST9 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R 'st8|st9'`
## R21 - The book stays consistent after Cancel or Modify (Sub-Task: ST10)

### Files
- `tests/st10_cross.cpp`

### Changes
- Already implemented. The S3 trace still produces the same events and the same book.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST10 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st10`
## R22 - A query does not change the book or the sequence (Sub-Task: ST11)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. Queries still take no sequence and do not change the book. `check_invariants()` follows that same rule and is planned under R29.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST11 through ST14 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R 'st11|st12|st13|st14'`
## R23 - Best bid and best ask (Sub-Task: ST11)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. `best_bid` and `best_ask` still return price, total, and count, or empty.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST11 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st11`
## R24 - Spread (Sub-Task: ST11)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. `spread` is still the ask price minus the bid price, or empty.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST11 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st11`
## R25 - Depth (Sub-Task: ST12)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. `depth` still returns levels best first, with no order ids.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST12 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st12`
## R26 - Find a resting order (Sub-Task: ST13)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. `find_order` still reads `resting_index_` only and still omits cancelled quantity. `find_order` does not read the ledger.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST13 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st13`
## R27 - Resting and level counts (Sub-Task: ST11)

### Files
- `src/order_book.cpp`

### Changes
- Already implemented. The three counts still match the resting book.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST11 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st11`
## R28 - Reject an invalid time in force (Sub-Task: ST14)

### Files
- `include/lob/types.hpp`
- `src/order_book.cpp`
- `tests/st14_tif.cpp`

### Changes
- Already implemented. An out-of-range time in force is still `InvalidTimeInForce` after the three earlier add checks. The id is not stored, so it is not entered in the ledger.
- ST17 does not change this path. The same tests run in the Debug build and in the sanitizer build.

### Tests
- Existing ST14 tests stay.

### Verification
- `ctest --test-dir build --output-on-failure -R st14`
## R29 - Invariant check result (Sub-Task: ST15)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `tests/st15_invariants.cpp`

### Changes
- Already implemented. `check_invariants()` is a public const method. It returns `true` only when every check in R30 holds, and `false` otherwise. It takes no sequence, emits no event, and changes neither the book, the accounting, nor the next sequence. A `false` result does not repair the book.
- ST17 does not change this method. Both builds run the tests that call it after every command and assert `true`.

### Tests
- `St15Invariants.Ac57ThroughAc62` stays. On an empty book, the check returns `true` twice, and the next add is still sequence `1`.
- The AC63 repeat stays. That repeat also calls the check and compares the results.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st15`

## R30 - The five invariant checks (Sub-Task: ST15)

### Files
- `src/order_book.cpp`
- `tests/st15_invariants.cpp`

### Changes
- Already implemented. The check verifies an uncrossed book, positive resting quantities and level totals, level totals and counts that match the orders, filled plus remaining plus cancelled equal to initial for every accepted id, and a resting index that matches the resting orders.
- ST17 does not change these checks. A failed check fails the test. The checks are not weakened.

### Tests
- The ST15 test still asserts the check is `true` on the empty book and after each command of AC57 through AC62.
- The existing story tests assert the same `true` result after every command. Both builds run those tests.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R 'st1|st2|st3|st4|st5|st6|st7|st8|st9|st10|st11|st12|st13|st14|st15'`

## R31 - Accounting for every accepted id (Sub-Task: ST15)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `tests/st15_invariants.cpp`

### Changes
- Already implemented. The ledger keeps initial, remaining, filled, and cancelled for every accepted id, including a filled or cancelled order. A rejected id is not entered. `find_order` still reads the resting index only and still omits cancelled quantity.
- ST17 does not change the ledger. ST17 does not add a public query for a closed order.

### Tests
- `St15Invariants.Ac57ThroughAc62` stays. Resting quantities are read with `find_order` and `level_at`. A closed order is observed by `find_order` returning empty and the check returning `true`.
- The AC63 repeat compares those same `find_order` results on both runs.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R st15`

## R32 - The check runs after every command (Sub-Task: ST16)

### Files
- `tests/st1_rejects.cpp`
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
- `tests/st12_depth.cpp`
- `tests/st13_find.cpp`
- `tests/st14_tif.cpp`
- `tests/st15_invariants.cpp`

### Changes
- Already implemented. Every `add`, `cancel`, and `modify` in those tests is followed by `check_invariants()`, and the test asserts `true`. A rejected command still gets that call.
- ST17 does not change those tests. The sanitizer build compiles and runs the same tests.

### Tests
- Existing ST1 through ST15 tests stay.

### Verification
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R 'st1|st2|st3|st4|st5|st6|st7|st8|st9|st10|st11|st12|st13|st14|st15'`

## R33 - Required cases and the same result twice (Sub-Task: ST16)

### Files
- `tests/st15_invariants.cpp`
- `tests/st1_rejects.cpp` through `tests/st14_tif.cpp`

### Changes
- Already implemented. The suite covers the cases named in R33. `Ac63RepeatsAc57ThroughAc62` runs AC57 through AC62 twice and compares the events, the sequences, the `find_order` results, and the `check_invariants()` results.
- ST17 does not add a new case. The sanitizer build runs the same suite. Matching still uses no clock and no random source.

### Tests
- Existing ST1 through ST15 tests stay, including `Ac57ThroughAc62` and `Ac63RepeatsAc57ThroughAc62`.

### Verification
- `./build/st15_invariants` in the open project folder
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R 'st1|st2|st3|st4|st5|st6|st7|st8|st9|st10|st11|st12|st13|st14|st15'`

## R34 - Debug build (Sub-Task: ST17)

### Files
- `CMakeLists.txt`

### Changes
- Keep the project on ISO C++20, CMake, and the directories `include/`, `src/`, and `tests/`.
- Keep `-Wall -Wextra -Wpedantic -Wshadow -Werror` on `lob` and on every test target.
- The Debug build stays in `build/` in the open project folder. A normal configure of that directory does not enable AddressSanitizer or UndefinedBehaviorSanitizer.
- If ST17 adds a sanitizer option for R35, that option defaults to off. Reconfiguring `build/` without turning the option on must leave the Debug flag files free of `-fsanitize`.
- Do not create a second `build/` in the session worktree.

### Tests
- The existing suite stays. The Debug build compiles `lob` and `st1_rejects` through `st15_invariants`.
- After the Debug build, the tests in `build/` pass.

### Verification
- `cmake -S "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book" -B "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" -DCMAKE_BUILD_TYPE=Debug`
- `cmake --build "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build"`
- Read the Debug `flags.make` files for `lob` and `st15_invariants`. They contain `-std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror` and no `-fsanitize`.
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R 'st1|st2|st3|st4|st5|st6|st7|st8|st9|st10|st11|st12|st13|st14|st15'`

## R35 - Sanitizer build (Sub-Task: ST17)

### Files
- `CMakeLists.txt`

### Changes
- Add the CMake option `LOB_SANITIZE`, off by default, that enables AddressSanitizer and UndefinedBehaviorSanitizer together.
- When `LOB_SANITIZE` is on, compile and link `lob` and the test executables with `-fsanitize=address,undefined`, and keep `-Wall -Wextra -Wpedantic -Wshadow -Werror`. A sanitizer report fails the run. Do not recover from an UndefinedBehaviorSanitizer report and then treat the run as clean.
- Configure a separate directory `build-san/` in the open project folder, beside `build/`, with `-DLOB_SANITIZE=ON` and `CMAKE_BUILD_TYPE=Debug`. Do not point that configure at `build/`.
- `build-san/` compiles the same library and the same tests as the Debug build: `st1_rejects` through `st15_invariants`.
- Run that suite. The run is clean when every test passes and the sanitizers report nothing.
- AC66 uses `Ac57ThroughAc62` on both builds. The Debug run and the sanitizer run produce the same events, the same sequences, the same resting accounting that the test already reads, and the same `check_invariants()` results. Do not add a public query for a filled or cancelled order.
- Do not create `build-san/` in the session worktree. Do not enable sanitizers in the open folder `build/`.

### Tests
- No new test target. `tests/st15_invariants.cpp` stays the `st15` target in both builds.
- `./build-san/st15_invariants` runs `Ac57ThroughAc62` and `Ac63RepeatsAc57ThroughAc62`.
- The other sanitizer binaries run the same tests as the Debug binaries.

### Verification
- `cmake -S "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book" -B "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build-san" -DCMAKE_BUILD_TYPE=Debug -DLOB_SANITIZE=ON`
- `cmake --build "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build-san"`
- Read the `build-san` `flags.make` files for `lob` and `st15_invariants`. They contain the warning flags and `-fsanitize=address,undefined`.
- `./build-san/st1_rejects` through `./build-san/st15_invariants` in the open project folder
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build-san" --output-on-failure -R 'st1|st2|st3|st4|st5|st6|st7|st8|st9|st10|st11|st12|st13|st14|st15'`
- `./build/st15_invariants` and `./build-san/st15_invariants` both pass `Ac57ThroughAc62`

## Final Verification
- `cmake -S "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book" -B "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" -DCMAKE_BUILD_TYPE=Debug`
- `cmake --build "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build"`
- `./build/st1_rejects`, `./build/st2_rest`, `./build/st3_match`, `./build/st4_ioc`, `./build/st5_fok`, `./build/st6_post_only`, `./build/st7_trace`, `./build/st8_cancel`, `./build/st9_modify`, `./build/st10_cross`, `./build/st11_quotes`, `./build/st12_depth`, `./build/st13_find`, `./build/st14_tif`, and `./build/st15_invariants` in that open project folder
- `ctest --test-dir "/mnt/e/self Projects (Mamba)/Project_6_resume_job_position/projects/limit-order-book/build" --output-on-failure -R 'st1|st2|st3|st4|st5|st6|st7|st8|st9|st10|st11|st12|st13|st14|st15'`
- Configure and build `build-san/` with AddressSanitizer and UndefinedBehaviorSanitizer together
- `./build-san/st1_rejects` through `./build-san/st15_invariants`, and `ctest` of `st1` through `st15` in `build-san/`
- Confirm the Debug `build/` flag files contain no `-fsanitize`, and the `build-san/` flag files contain `-fsanitize=address,undefined`

The Debug build stays C++20 and without sanitizers. The sanitizer build is `build-san/` beside it. Do not create `build/` or `build-san/` in the session worktree. This plan does not change an implementation file. `/verify` ST15 and `/verify` ST16 on 19 Dec 2026 stay `UNVERIFIED`.

## Completion check
- [x] R1–R35 each have a path. This update plans R34 and R35 for ST17.
- [x] The approved spec, the ST17 sub-task, prototype v5, `CMakeLists.txt`, and the existing tests were read.
- [x] The Debug build stays in `build/` without sanitizers. The sanitizer build is a separate `build-san/` with both sanitizers and the same tests.
- [x] No implementation file is changed by this plan.
