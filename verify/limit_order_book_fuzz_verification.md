# Verification: E5-S1 Differential Fuzzer

This run is `/verify` E5-S1 on 31 Dec 2026. The specification stayed `APPROVED` and was not edited. Commands ran in the open project folder. E3-S1 R9 and AC7 stay `UNVERIFIED`. Epic 1 S5 stays `UNVERIFIED`.

## R1 - Books under comparison (Sub-Task: ST1)
Status: PASS

### Implementation
- `tests/e5_st1_fuzz.cpp` creates `PooledOrderBook::create(64, 128, 90, 110, Direct)` and a fresh `OrderBook` for each seed.

### Evidence
- Open-folder Debug rebuild used `LOB_SANITIZE=OFF`, `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, and no `-fsanitize`.
- `./build/e5_st1_fuzz` passed 2 tests, including `E5St1Fuzz.SeedsMatchOracleAndQueries`.
- That test fails if the first command of a seed does not return sequence `1` on both books.

### Acceptance Criteria
- AC1: PASS

## R2 - Seeds and sequence length (Sub-Task: ST1)
Status: PASS

### Implementation
- Seeds `1` through `32` each generate 64 commands with `std::mt19937_64`.

### Evidence
- `E5St1Fuzz.SeedsMatchOracleAndQueries` regenerates seed `7` and requires the two command sequences to be equal.
- The same test runs seeds `1` through `32` and requires 64 commands for each seed.
- `./build/e5_st1_fuzz` passed.

### Acceptance Criteria
- AC2: PASS

## R3 - Compared commands (Sub-Task: ST1)
Status: PASS

### Implementation
- Generated commands are add, cancel, or modify. The test applies each command to both books. No Epic 4 method is called.

### Evidence
- The passing suite asserts that every generated command is add, cancel, or modify.

### Acceptance Criteria
- AC3: PASS

## R4 - Shared rejects (Sub-Task: ST1)
Status: PASS

### Implementation
- The generator emits quantity `0`, a non-positive price, and an unknown cancel or modify id. Seed `1` starts with quantity `0`, seed `2` starts with price `0`, and seed `3` starts with cancel of id `1000`.

### Evidence
- The passing suite requires both books to return `InvalidQuantity` for a generated quantity `0`, `InvalidPrice` for a generated non-positive price, and `UnknownOrderId` for a generated unknown id.

### Acceptance Criteria
- AC4: PASS

## R5 - Capacity and window stay out of the generated sequence (Sub-Task: ST1)
Status: PASS

### Implementation
- A positive generated price is inside `90` through `110`.

### Evidence
- The passing suite asserts that no generated positive price is outside `90` through `110`.
- The passing suite asserts that neither book returns `CapacityExhausted` or `PriceOutsideWindow`.

### Acceptance Criteria
- AC5: PASS

## R6 - Sequence and events (Sub-Task: ST2)
Status: PASS

### Implementation
- After each command, the suite compares sequence numbers and every event field in order.

### Evidence
- `./build/e5_st1_fuzz` passed `E5St1Fuzz.SeedsMatchOracleAndQueries` across all 32 seeds.
- `./build-san/e5_st1_fuzz` passed the same test.

### Acceptance Criteria
- AC6: PASS

## R7 - Queries (Sub-Task: ST2)
Status: PASS

### Implementation
- After each command, the suite compares the named queries, `depth` with `max_levels` `21`, and `find_order` for each used id.

### Evidence
- The same passing Debug and sanitizer runs execute that query comparison after every command.

### Acceptance Criteria
- AC7: PASS

## R8 - Disagreement (Sub-Task: ST2)
Status: PASS

### Implementation
- A mismatch prints the seed and the full command sequence, then returns failure.
- The seed loop stops on the first failure.

### Evidence
- `E5St1Fuzz.ForcedDisagreementPrintsSeedAndCommands` alters one compared sequence number.
- That test passed on Debug and on the sanitizer build. It requires the printed text to contain `seed=1`, the first command, and the last command, and it requires the run to report a mismatch.

### Acceptance Criteria
- AC8: PASS

## R9 - OrderBook stays unchanged (Sub-Task: ST2)
Status: PASS

### Implementation
- S1 did not edit `include/lob/order_book.hpp` or `src/order_book.cpp`.

### Evidence
- `git diff -- include/lob/order_book.hpp src/order_book.cpp` produced no output.

### Acceptance Criteria
- AC9: PASS

## R10 - GoogleTest and both builds (Sub-Task: ST2)
Status: PASS

### Implementation
- `CMakeLists.txt` adds executable `e5_st1_fuzz` and ctest `e5_st1`.

### Evidence
- Debug `./build/e5_st1_fuzz` passed 2 tests. Debug `ctest -R e5_st1` passed 1 of 1.
- Sanitizer rebuild used `LOB_SANITIZE=ON` and `-fsanitize=address,undefined -fno-sanitize-recover=undefined`.
- Sanitizer `./build-san/e5_st1_fuzz` passed 2 tests. Sanitizer `ctest -R e5_st1` passed 1 of 1.
- The sanitizer output contained no AddressSanitizer or runtime-error report.

### Acceptance Criteria
- AC10: PASS

## R11 - S1 boundary (Sub-Task: ST2)
Status: PASS

### Implementation
- S1 adds only the `e5_st1_fuzz` target.

### Evidence
- `CMakeLists.txt` contains `e5_st1_fuzz` and contains no replay executable, no `rdtscp` target, and no `perf` step.

### Acceptance Criteria
- AC11: PASS

## R12 - Earlier unverified records (Sub-Task: ST2)
Status: PASS

### Implementation
- This record does not change earlier verification files.

### Evidence
- `verify/limit_order_book_itch_verification.md` still records E3-S1 R9 and AC7 as `UNVERIFIED`.
- `verify/limit_order_book_verification.md` still records Epic 1 S5 as `UNVERIFIED`.

### Acceptance Criteria
- AC12: PASS

# Final Status
PASS

## Issues
- None. E3-S1 R9 and AC7 stay `UNVERIFIED`. Epic 1 S5 stays `UNVERIFIED`.

## Traceability
- R1 -> ST1 -> plan -> `tests/e5_st1_fuzz.cpp` -> Debug and sanitizer suite -> AC1 -> PASS
- R2 -> ST1 -> plan -> seeded generator -> AC2 -> PASS
- R3 -> ST1 -> plan -> add, cancel, modify only -> AC3 -> PASS
- R4 -> ST1 -> plan -> shared rejects -> AC4 -> PASS
- R5 -> ST1 -> plan -> window and capacity checks -> AC5 -> PASS
- R6 -> ST2 -> plan -> event comparison -> AC6 -> PASS
- R7 -> ST2 -> plan -> query comparison -> AC7 -> PASS
- R8 -> ST2 -> plan -> forced disagreement test -> AC8 -> PASS
- R9 -> ST2 -> plan -> empty OrderBook diff -> AC9 -> PASS
- R10 -> ST2 -> plan -> Debug and sanitizer builds -> AC10 -> PASS
- R11 -> ST2 -> plan -> CMake boundary -> AC11 -> PASS
- R12 -> ST2 -> plan -> earlier records unchanged -> AC12 -> PASS
