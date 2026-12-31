# Implementation Plan: E5-S1 Differential Fuzzer

## Scope
- Specification: `specify/limit_order_book_fuzz_spec.md`
- Sub-Tasks: `specify/limit_order_book_fuzz_subtasks.md`
- Approved text: R1–R12 and AC1–AC12
- Story: S1 only

## R1 - Books under comparison (Sub-Task: ST1)

### Files
- `tests/e5_st1_fuzz.cpp`

### Changes
- Each sequence calls `PooledOrderBook::create(64, 128, 90, 110, Direct)` and constructs a fresh `OrderBook`.
- The first compared command of a sequence is checked for sequence `1` on both books.

### Tests
- `tests/e5_st1_fuzz.cpp` covers AC1.

### Verification
- Build and run `./build/e5_st1_fuzz`.

## R2 - Seeds and sequence length (Sub-Task: ST1)

### Files
- `tests/e5_st1_fuzz.cpp`

### Changes
- Generate commands with `std::mt19937_64` seeded by a `uint64_t`.
- Run seeds `1` through `32`, each with 64 commands.
- Generate one seed twice and compare the two command sequences.

### Tests
- AC2.

### Verification
- `./build/e5_st1_fuzz`.

## R3 - Compared commands (Sub-Task: ST1)

### Files
- `tests/e5_st1_fuzz.cpp`

### Changes
- Each generated command is add, cancel, or modify.
- Apply the same command to both books.
- Do not call Epic 4 methods.

### Tests
- AC3 inspects every generated command kind.

### Verification
- `./build/e5_st1_fuzz`.

## R4 - Shared rejects (Sub-Task: ST1)

### Files
- `tests/e5_st1_fuzz.cpp`

### Changes
- The generator can emit quantity `0`, a non-positive price, a duplicate id, time-in-force value `4`, `FOK`, `PostOnly`, and an unknown cancel or modify id.
- Across seeds `1` through `32`, the suite observes quantity `0`, a non-positive price, and an unknown id, and checks that both books return the same reject.

### Tests
- AC4.

### Verification
- `./build/e5_st1_fuzz`.

## R5 - Capacity and window stay out of the generated sequence (Sub-Task: ST1)

### Files
- `tests/e5_st1_fuzz.cpp`

### Changes
- A positive generated price is inside `90` through `110`.
- A non-positive price is allowed only as the shared `InvalidPrice` case.
- With 64 commands from an empty book, resting count cannot pass 64 and accepted ids cannot pass 128. The suite still asserts that no result is `CapacityExhausted` or `PriceOutsideWindow`.

### Tests
- AC5.

### Verification
- `./build/e5_st1_fuzz`.

## R6 - Sequence and events (Sub-Task: ST2)

### Files
- `tests/e5_st1_fuzz.cpp`

### Changes
- After each command, compare sequence numbers and every event field in order.

### Tests
- AC6.

### Verification
- `./build/e5_st1_fuzz`.

## R7 - Queries (Sub-Task: ST2)

### Files
- `tests/e5_st1_fuzz.cpp`

### Changes
- After each command, compare `best_bid`, `best_ask`, `spread`, `total_resting_orders`, `bid_level_count`, `ask_level_count`, both `depth` sides with `max_levels` `21`, and `find_order` for each used id.

### Tests
- AC7.

### Verification
- `./build/e5_st1_fuzz`.

## R8 - Disagreement (Sub-Task: ST2)

### Files
- `tests/e5_st1_fuzz.cpp`

### Changes
- On a mismatch, print the seed and the full command sequence, then fail.
- Stop before a later seed.
- AC8 uses a test double that alters one compared sequence number and checks the printed seed and commands.

### Tests
- AC8.

### Verification
- `./build/e5_st1_fuzz`.

## R9 - OrderBook stays unchanged (Sub-Task: ST2)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`

### Changes
- Do not edit these files.

### Tests
- AC9 is a source diff against the pre-S1 copies.

### Verification
- `git diff` for the two `OrderBook` files is empty.

## R10 - GoogleTest and both builds (Sub-Task: ST2)

### Files
- `tests/e5_st1_fuzz.cpp`
- `CMakeLists.txt`

### Changes
- Add executable `e5_st1_fuzz` and ctest `e5_st1`.
- Patch each `CMakeLists.txt` in place.
- Run the suite on the open-folder Debug build and the sanitizer build.

### Tests
- AC10.

### Verification
- Debug `./build/e5_st1_fuzz` and `ctest -R e5_st1`.
- Sanitizer `./build-san/e5_st1_fuzz` and `ctest --test-dir build-san -R e5_st1`.

## R11 - S1 boundary (Sub-Task: ST2)

### Files
- `CMakeLists.txt`

### Changes
- Add no replay executable, no `rdtscp` target, and no `perf` step.

### Tests
- AC11 inspects `CMakeLists.txt`.

### Verification
- Read `CMakeLists.txt` after the S1 target is added.

## R12 - Earlier unverified records (Sub-Task: ST2)

### Files
- `verify/limit_order_book_fuzz_verification.md`

### Changes
- The S1 verification record leaves E3-S1 R9, E3-S1 AC7, and Epic 1 S5 `UNVERIFIED`.

### Tests
- AC12.

### Verification
- Read the S1 verification record and the earlier verification files.

## Final Verification
- Open-folder Debug rebuild with `LOB_SANITIZE=OFF` and no `-fsanitize`.
- `./build/e5_st1_fuzz`
- `ctest --test-dir build -R e5_st1`
- Open-folder sanitizer rebuild with `LOB_SANITIZE=ON`.
- `./build-san/e5_st1_fuzz`
- `ctest --test-dir build-san -R e5_st1`
- `git diff` for `include/lob/order_book.hpp` and `src/order_book.cpp`
