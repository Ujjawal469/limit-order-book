# Implementation Plan: E5-S1 Differential Fuzzer, E5-S2 ITCH Replay, E5-S3 rdtscp Benchmarks, E5-S4 perf stat, and E5-S5 Tests

## Scope
- Specification: `specify/limit_order_book_fuzz_spec.md`
- Sub-Tasks: `specify/limit_order_book_fuzz_subtasks.md`
- Approved text: R1–R56 and AC1–AC56
- S1 plan stays. S2 covers R13–R24 and ST3–ST4. S3 covers R25–R35 and ST5–ST6. S4 covers R36–R45 and ST7–ST8. S5 covers R46–R56 and ST9–ST10.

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

## R13 - Replay book (Sub-Task: ST3)

### Files
- `src/itch_replay.cpp`
- `tests/e5_st2_replay.cpp`

### Changes
- Replay creates `PooledOrderBook::create(64, 128, 90, 110, Direct)`.
- S2 tests do not construct `OrderBook`.

### Tests
- AC13.

### Verification
- `./build/e5_st2_replay`.

## R14 - Existing decoder (Sub-Task: ST3)

### Files
- `include/lob/itch_replay.hpp`
- `src/itch_replay.cpp`

### Changes
- Synthetic replay calls `decode_buffer`.
- File replay calls `decode_file`.
- Do not change `src/itch_decoder.cpp`.

### Tests
- AC14 checks an `A` buy is applied as a `GTC` add.

### Verification
- `./build/e5_st2_replay`.

## R15 - Synthetic stream (Sub-Task: ST3)

### Files
- `src/itch_replay.cpp`

### Changes
- `MakeSyntheticStream(seed, symbol)` uses `uint64_t` and emits 32 messages.
- The stream includes `A`, `F`, `E`, `C`, `X`, `D`, and `U`.
- Prices stay inside `90` through `110`.
- The same seed produces the same bytes.

### Tests
- AC15.

### Verification
- `./build/e5_st2_replay`.

## R16 - Command line (Sub-Task: ST3)

### Files
- `src/replay_main.cpp`
- `CMakeLists.txt`

### Changes
- Add executable `replay`.
- Accept `--synthetic SEED`, `--file PATH`, and `--symbol`.
- Default symbol is `S`.

### Tests
- AC16 runs the `replay` binary.

### Verification
- `./build/replay --synthetic 1`.

## R17 - Applied replay (Sub-Task: ST3)

### Files
- `src/itch_replay.cpp`
- `src/replay_main.cpp`

### Changes
- After replay, report decoder results, `best_bid`, `best_ask`, and `find_order` for ids used by applied adds.

### Tests
- AC17 compares the harness report with a fresh decode of the same bytes.

### Verification
- `./build/e5_st2_replay` and `./build/replay --synthetic 1`.

## R18 - Missing file (Sub-Task: ST4)

### Files
- `src/itch_replay.cpp`
- `src/replay_main.cpp`
- `tests/e5_st2_replay.cpp`

### Changes
- A missing path reports `IoError`, applies nothing, and leaves the fresh book unchanged.

### Tests
- AC18.

### Verification
- `./build/replay --file` of a missing path, and the S2 suite.

## R19 - Existing decoder failures (Sub-Task: ST4)

### Files
- `tests/e5_st2_replay.cpp`

### Changes
- A truncated replay message returns `Truncated` and is not applied.
- A message for another symbol is skipped.

### Tests
- AC19.

### Verification
- `./build/e5_st2_replay`.

## R20 - S2 builds (Sub-Task: ST4)

### Files
- `CMakeLists.txt`
- `tests/e5_st2_replay.cpp`

### Changes
- Add executable `e5_st2_replay` and ctest `e5_st2`.
- Patch each `CMakeLists.txt` in place.
- Run Debug and sanitizer builds.

### Tests
- AC20.

### Verification
- Debug and sanitizer `e5_st2_replay` and ctest `e5_st2`.

## R21 - S1 stays (Sub-Task: ST4)

### Files
- `tests/e5_st1_fuzz.cpp`

### Changes
- Do not change the S1 test.

### Tests
- AC21 re-runs `./build/e5_st1_fuzz`.

### Verification
- `./build/e5_st1_fuzz`.

## R22 - OrderBook stays unchanged (Sub-Task: ST4)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`

### Changes
- Do not edit these files.

### Tests
- AC22.

### Verification
- `git diff` for the two `OrderBook` files is empty.

## R23 - S2 boundary (Sub-Task: ST4)

### Files
- `CMakeLists.txt`
- `src/replay_main.cpp`

### Changes
- Add no `rdtscp` target and no `perf` step.
- Do not start `ItchPipeline`.

### Tests
- AC23.

### Verification
- Read `CMakeLists.txt` and `src/replay_main.cpp`.

## R24 - Earlier unverified records (Sub-Task: ST4)

### Files
- `verify/limit_order_book_fuzz_verification.md`

### Changes
- The S2 verification record leaves E3-S1 R9, E3-S1 AC7, and Epic 1 S5 `UNVERIFIED`.

### Tests
- AC24.

### Verification
- Read the earlier verification files.

## Final Verification
- Open-folder Debug rebuild with `LOB_SANITIZE=OFF`.
- `./build/e5_st2_replay`
- `./build/replay --synthetic 1`
- `./build/e5_st1_fuzz`
- `ctest --test-dir build -R e5_st2`
- Sanitizer rebuild and the same S2 binary and ctest.
- `git diff` for `OrderBook` sources.

## R25 - Benchmark book (Sub-Task: ST5)

### Files
- `include/lob/rdtscp_bench.hpp`
- `src/rdtscp_bench.cpp`

### Changes
- The benchmark creates `PooledOrderBook::create(64, 128, 90, 110, Direct)`.
- It does not construct `OrderBook`.

### Tests
- AC25. Source inspection and the `bench` run.

### Verification
- Read `src/rdtscp_bench.cpp` and run `./build/bench`.

## R26 - Fence around each timed command (Sub-Task: ST5)

### Files
- `src/rdtscp_bench.cpp`

### Changes
- Each timed command starts with `lfence`, then `rdtscp`.
- The closing sample is `rdtscp`, then `lfence`.
- The sample is the closing timestamp minus the opening timestamp.

### Tests
- AC26.

### Verification
- Read the timed path in `src/rdtscp_bench.cpp`.
- Disassemble `./build/bench` and confirm `lfence` and `rdtscp` are present.

## R27 - Warmup and measured samples (Sub-Task: ST5)

### Files
- `src/rdtscp_bench.cpp`

### Changes
- Add, cancel, and modify are measured separately.
- Each operation discards 1,000 warmup samples and keeps 10,000 measured samples.

### Tests
- AC27.

### Verification
- Read the warmup and sample counts in `src/rdtscp_bench.cpp`.
- Run `./build/bench` and confirm it completes the report.

## R28 - Timed command shapes (Sub-Task: ST5)

### Files
- `src/rdtscp_bench.cpp`

### Changes
- A timed add is a `Gtc` buy of a fresh id, quantity `1`, at price `100`, followed by an untimed cancel.
- A cancel sample adds that shape untimed, then times the cancel.
- A modify sample adds quantity `2` at price `100` untimed, times a same-price modify to quantity `1`, and restores quantity `2` untimed.
- Before an add that would need a 129th accepted id, the harness creates a fresh book of the same shape. That create is not timed.

### Tests
- AC28.

### Verification
- Read the command shapes in `src/rdtscp_bench.cpp`.
- `bench` exits `1` if a timed command returns `CapacityExhausted` or `PriceOutsideWindow`.
- A successful `./build/bench` run is evidence those rejects did not occur.
- A probe applies the same shapes and prints the command results.

## R29 - Percentiles and no latency bound (Sub-Task: ST5)

### Files
- `src/rdtscp_bench.cpp`
- `src/bench_main.cpp`

### Changes
- Sort each operation's 10,000 samples ascending.
- p50 is sample 5,000, p99 is sample 9,900, and p99.9 is sample 9,990.
- Print one line each for add, cancel, and modify, with those cycle counts.
- Do not fail the run because of a cycle count.

### Tests
- AC29.

### Verification
- Run `./build/bench` and read the three lines.
- Recompute the nearest-rank indexes from the printed sample rule in source.

## R30 - bench command (Sub-Task: ST6)

### Files
- `src/bench_main.cpp`
- `CMakeLists.txt`

### Changes
- Add executable `bench`.
- `bench` with no extra argument prints the report and exits `0`.
- The warmup count and the sample count are fixed in the harness.

### Tests
- AC30.

### Verification
- `./build/bench` and record the exit code.

## R31 - Missing timer and unknown argument (Sub-Task: ST6)

### Files
- `src/bench_main.cpp`
- `src/rdtscp_bench.cpp`

### Changes
- If `rdtscp` cannot be used, `bench` prints that the timer is unavailable, prints no percentiles, and exits `1`.
- An unknown argument exits `1` and prints no percentile report.

### Tests
- AC31.

### Verification
- Run `./build/bench unexpected` and record the exit code and output.
- Record whether this host exposes `rdtscp`.
- If the timer is available, also execute the unavailable branch with a verification probe compiled from the same sources, and read that branch in `src/bench_main.cpp`.

## R32 - Debug measurement (Sub-Task: ST6)

### Files
- `CMakeLists.txt`

### Changes
- The recorded `bench` run uses the open-folder Debug build with `LOB_SANITIZE=OFF` and no `-fsanitize`.
- The sanitizer build is not the measurement run.

### Tests
- AC32.

### Verification
- Read the Debug compile flags for `bench`.
- Run `./build/bench`.

## R33 - OrderBook stays unchanged (Sub-Task: ST6)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`

### Changes
- S3 does not edit those files.

### Tests
- AC33.

### Verification
- `git diff` for the `OrderBook` sources.

## R34 - Earlier checks stay, and perf stat stays later (Sub-Task: ST6)

### Files
- `CMakeLists.txt`
- `tests/e5_st1_fuzz.cpp`
- `tests/e5_st2_replay.cpp`

### Changes
- S3 does not change the S1 or S2 tests.
- S3 adds no `perf stat` step.

### Tests
- AC34.

### Verification
- `./build/e5_st1_fuzz`
- `./build/e5_st2_replay`
- Read `CMakeLists.txt` and confirm there is no `perf` step.

## R35 - Earlier unverified records (Sub-Task: ST6)

### Files
- `verify/limit_order_book_fuzz_verification.md`

### Changes
- The S3 verification record leaves E3-S1 R9, E3-S1 AC7, and Epic 1 S5 `UNVERIFIED`.

### Tests
- AC35.

### Verification
- Read the earlier verification files.

## Final Verification
- Open-folder Debug rebuild with `LOB_SANITIZE=OFF`.
- `./build/bench`
- `./build/bench unexpected`
- `./build/e5_st1_fuzz`
- `./build/e5_st2_replay`
- `ctest --test-dir build -R 'e5_st1|e5_st2'`
- Debug compile flags for `bench`, with no `-fsanitize`.
- `git diff` for `OrderBook` sources.

## R36 - Counter book and command shapes (Sub-Task: ST7)

### Files
- `include/lob/perf_counters.hpp`
- `src/perf_counters.cpp`

### Changes
- Create `PooledOrderBook::create(64, 128, 90, 110, Direct)`.
- Use the S3 add, cancel, and modify shapes, including recreation before a 129th accepted id.
- Do not construct `OrderBook`.

### Tests
- AC36.

### Verification
- Read `src/perf_counters.cpp` and run `./build/counters`.

## R37 - perf events (Sub-Task: ST7)

### Files
- `src/perf_counters.cpp`

### Changes
- Request `perf stat` events `cycles`, `instructions`, `cache-misses`, and `branch-misses`.

### Tests
- AC37.

### Verification
- Read the event list in `src/perf_counters.cpp`.
- Run `perf stat` with those events and record whether counters are collected.

## R38 - Warmup and measured collection (Sub-Task: ST7)

### Files
- `src/perf_counters.cpp`

### Changes
- Each operation runs 1,000 warmup commands.
- The measured portion is 10,000 commands.
- Add, cancel, and modify run separately.

### Tests
- AC38.

### Verification
- Read the warmup and measured counts.
- Run `./build/counters`.

## R39 - counters command (Sub-Task: ST7)

### Files
- `src/counters_main.cpp`
- `CMakeLists.txt`

### Changes
- Add executable `counters`.
- When collection succeeds, print add, cancel, and modify with the four counter values and exit `0`.

### Tests
- AC39.

### Verification
- Run `./build/counters`.
- If collection does not succeed on this host, AC39 stays `UNVERIFIED`.

## R40 - Missing collection (Sub-Task: ST8)

### Files
- `src/counters_main.cpp`
- `src/perf_counters.cpp`

### Changes
- If counters cannot be collected, print that the counters could not be collected, print no invented values, and exit `0`.

### Tests
- AC40.

### Verification
- Run `./build/counters` on this host and record the output and exit code.
- Leave the perf collection check `UNVERIFIED` if counters are not collected.

## R41 - Unknown argument (Sub-Task: ST8)

### Files
- `src/counters_main.cpp`

### Changes
- An unknown argument exits `1` and prints no counter values.

### Tests
- AC41.

### Verification
- `./build/counters unexpected`.

## R42 - Debug collection (Sub-Task: ST8)

### Files
- `CMakeLists.txt`

### Changes
- The recorded `counters` run uses the Debug build with no `-fsanitize`.

### Tests
- AC42.

### Verification
- Read Debug flags for `counters` and run `./build/counters`.

## R43 - OrderBook stays unchanged (Sub-Task: ST8)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`

### Changes
- S4 does not edit those files.

### Tests
- AC43.

### Verification
- `git diff` for the `OrderBook` sources.

## R44 - Earlier checks stay (Sub-Task: ST8)

### Files
- `tests/e5_st1_fuzz.cpp`
- `tests/e5_st2_replay.cpp`
- `src/bench_main.cpp`

### Changes
- S4 does not change the S1 suite, the S2 suite, or the S3 percentile report.

### Tests
- AC44.

### Verification
- `./build/e5_st1_fuzz`
- `./build/e5_st2_replay`
- `./build/bench`

## R45 - Earlier unverified records (Sub-Task: ST8)

### Files
- `verify/limit_order_book_fuzz_verification.md`

### Changes
- Leave E3-S1 R9, E3-S1 AC7, and Epic 1 S5 `UNVERIFIED`.
- Do not mark a missing perf collection `PASS`.

### Tests
- AC45.

### Verification
- Read the earlier verification files and the S4 record.

## Final Verification
- Open-folder Debug rebuild with `LOB_SANITIZE=OFF`.
- `./build/counters`
- `./build/counters unexpected`
- `perf stat -e cycles,instructions,cache-misses,branch-misses -- true`
- `./build/bench`
- `./build/e5_st1_fuzz`
- `./build/e5_st2_replay`
- Debug compile flags for `counters`, with no `-fsanitize`.
- `git diff` for `OrderBook` sources.

## R46 - Existing suites stay (Sub-Task: ST9)

### Files
- `CMakeLists.txt`
- `tests/e5_st1_fuzz.cpp`
- `tests/e5_st2_replay.cpp`

### Changes
- Keep executables `e5_st1_fuzz` and `e5_st2_replay`.
- Keep ctest names `e5_st1` and `e5_st2`.
- Do not weaken the existing S1 or S2 assertions.

### Tests
- AC46.

### Verification
- `./build/e5_st1_fuzz`
- `./build/e5_st2_replay`
- `ctest --test-dir build -R 'e5_st1|e5_st2'`

## R47 - Combined suite (Sub-Task: ST9)

### Files
- `tests/e5_st5_suite.cpp`
- `CMakeLists.txt`

### Changes
- Add `tests/e5_st5_suite.cpp`, executable `e5_st5_suite`, and ctest `e5_st5`.
- The suite re-runs the S1 fuzzer checks: seeds `1` through `32`, 64 commands, sequence, events, and the named S1 queries.
- A forced disagreement prints the seed and the full command sequence, then fails that check.
- The suite re-runs the S2 replay checks: synthetic stream, caller-supplied file, and missing file, on `PooledOrderBook::create(64, 128, 90, 110, Direct)`.
- Do not change matching rules.

### Tests
- AC47 and AC48.

### Verification
- `./build/e5_st5_suite`

## R48 - Suite launches the harness (Sub-Task: ST9)

### Files
- `tests/e5_st5_suite.cpp`
- `CMakeLists.txt`

### Changes
- The suite launches `replay --synthetic 1`, `bench`, and `counters`.
- Compile the suite with the three executable paths, and quote each path because the open-folder path contains spaces.
- Accept `counters` exit `0` when it prints the four values, or when it prints that the counters could not be collected and prints no invented values.

### Tests
- AC49.

### Verification
- `./build/e5_st5_suite`

## R49 - Direct harness runs (Sub-Task: ST9)

### Files
- No new command source.

### Changes
- Run `replay`, `bench`, and `counters` directly.
- Add no new command-line program.

### Tests
- AC50.

### Verification
- `./build/replay --synthetic 1`
- `./build/bench`
- `./build/counters`

## R50 - GoogleTest builds (Sub-Task: ST10)

### Files
- `CMakeLists.txt`
- `tests/e5_st5_suite.cpp`

### Changes
- Apply the existing sanitizer flags to `e5_st5_suite`.
- Run the three GoogleTest programs on the Debug build and on the sanitizer build.

### Tests
- AC51.

### Verification
- Debug `./build/e5_st1_fuzz`, `./build/e5_st2_replay`, and `./build/e5_st5_suite`
- Sanitizer `./build-san/e5_st1_fuzz`, `./build-san/e5_st2_replay`, and `./build-san/e5_st5_suite`

## R51 - Measurement stays on Debug (Sub-Task: ST10)

### Files
- `CMakeLists.txt`

### Changes
- Record `bench` and `counters` from the Debug build.
- Do not use the sanitizer build as the measurement run or the collection run.

### Tests
- AC52.

### Verification
- Read Debug compile flags for `bench` and `counters`.
- Run `./build/bench` and `./build/counters`.

## R52 - Checks are not weakened (Sub-Task: ST10)

### Files
- `tests/e5_st5_suite.cpp`
- `verify/limit_order_book_fuzz_verification.md`

### Changes
- Keep the S1, S2, S3, and S4 checks at their approved strength.
- If counters cannot be collected, require the missing-collection print, no invented values, and exit `0`.
- Leave that perf check `UNVERIFIED`.

### Tests
- AC53.

### Verification
- `./build/counters`
- Read the S5 verification record.

## R53 - OrderBook stays unchanged (Sub-Task: ST10)

### Files
- `include/lob/order_book.hpp`
- `src/order_book.cpp`

### Changes
- Do not edit these files.

### Tests
- AC54.

### Verification
- `git diff` for the `OrderBook` sources.

## R54 - Earlier checks stay (Sub-Task: ST10)

### Files
- Existing S1, S2, S3, and S4 programs.

### Changes
- Do not change the S3 percentile report or the S4 missing-collection result.

### Tests
- AC55.

### Verification
- `./build/e5_st1_fuzz`
- `./build/e5_st2_replay`
- `./build/bench`
- `./build/counters`

## R55 - Earlier unverified records stay unverified (Sub-Task: ST10)

### Files
- `verify/limit_order_book_fuzz_verification.md`

### Changes
- Leave E3-S1 R9, E3-S1 AC7, and Epic 1 S5 `UNVERIFIED`.
- Do not mark S4 `PASS` while S4 verification is not `PASS`.

### Tests
- AC56.

### Verification
- Read the earlier verification files and the S5 record.

## R56 - S5 adds tests only (Sub-Task: ST10)

### Files
- `tests/e5_st5_suite.cpp`
- `CMakeLists.txt`

### Changes
- Add tests and the suite target only.
- Add no product command, reject reason, or matching rule.

### Tests
- AC56.

### Verification
- `git diff` for product sources other than the suite and CMake.

## Final Verification
- Open-folder Debug rebuild with `LOB_SANITIZE=OFF`.
- `./build/e5_st1_fuzz`
- `./build/e5_st2_replay`
- `./build/e5_st5_suite`
- `./build/replay --synthetic 1`
- `./build/bench`
- `./build/counters`
- Open-folder sanitizer rebuild with `LOB_SANITIZE=ON`.
- `./build-san/e5_st1_fuzz`
- `./build-san/e5_st2_replay`
- `./build-san/e5_st5_suite`
- Debug compile flags for `bench` and `counters`, with no `-fsanitize`.
- `git diff` for `OrderBook` sources.
