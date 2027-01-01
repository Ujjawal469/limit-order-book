# Verification: E5-S1 Differential Fuzzer, E5-S2 ITCH Replay, E5-S3 rdtscp Benchmarks, E5-S4 perf stat, and E5-S5 Tests

S1 `/verify` on 31 Dec 2026 stays `PASS`. S2 `/verify` on 31 Dec 2026 stays `PASS`. S3 `/verify` on 31 Dec 2026 stays `PASS`. A later `/verify` E5-S4 on 31 Dec 2026 was `UNVERIFIED` because successful `perf stat` collection had not been observed. This file also records `/verify` E5-S5 on 1 Jan 2027. On 1 Jan 2027 the user discarded successful `perf stat` collection and later asked to update the stale records. The current status is below. Commands ran in the open project folder. Epic 1 and Epic 3 are now `PASS` in their own records. S4 and S5 stay. The discarded successful-collection ids are not marked `PASS`.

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
- At that run, `verify/limit_order_book_itch_verification.md` still recorded E3-S1 R9 and AC7 as `UNVERIFIED`.
- At that run, `verify/limit_order_book_verification.md` still recorded Epic 1 S5 as `UNVERIFIED`.

### Acceptance Criteria
- AC12: PASS

## R13 - Replay book (Sub-Task: ST3)
Status: PASS

### Implementation
- `MakeReplayBook` calls `PooledOrderBook::create(64, 128, 90, 110, Direct)`.
- `tests/e5_st2_replay.cpp` does not include `OrderBook`.

### Evidence
- `./build/e5_st2_replay` passed 5 tests.
- The S2 test source does not construct `OrderBook`.

### Acceptance Criteria
- AC13: PASS

## R14 - Existing decoder (Sub-Task: ST3)
Status: PASS

### Implementation
- `ReplaySynthetic` calls `decode_buffer`.
- `ReplayFile` calls `decode_file`.
- `src/itch_decoder.cpp` was not edited.

### Evidence
- `E5St2Replay.SyntheticReplayAppliesGtcAddAndQueries` passed. The first synthetic result is `Applied`, and the first event is `Accepted` with time in force `GTC` and order id `1`.
- `E5St2Replay.FileReplayAndMissingFile` passed and decoded 32 file results.

### Acceptance Criteria
- AC14: PASS

## R15 - Synthetic stream (Sub-Task: ST3)
Status: PASS

### Implementation
- `MakeSyntheticStream` emits 32 messages and includes `A`, `F`, `E`, `C`, `X`, `D`, and `U`.

### Evidence
- `E5St2Replay.SyntheticSeedIsStableAndNamed` passed. Seed `1` produced the same bytes twice, 32 messages, and those named types.

### Acceptance Criteria
- AC15: PASS

## R16 - Command line (Sub-Task: ST3)
Status: PASS

### Implementation
- Executable `replay` accepts `--synthetic`, `--file`, and `--symbol`. The default symbol is `S`.

### Evidence
- `E5St2Replay.CommandLineFlags` passed. It ran `replay --synthetic 1` and `replay --file` with no `--symbol`.
- The synthetic command printed `best_bid=` and `find_order` and exited 0.

### Acceptance Criteria
- AC16: PASS

## R17 - Applied replay (Sub-Task: ST3)
Status: PASS

### Implementation
- The replay report stores decoder results, `best_bid`, `best_ask`, and `find_order` for accepted ids.

### Evidence
- `E5St2Replay.SyntheticReplayAppliesGtcAddAndQueries` compared the report queries with a fresh decode of the same seed `1` bytes. The test passed.

### Acceptance Criteria
- AC17: PASS

## R18 - Missing file (Sub-Task: ST4)
Status: PASS

### Implementation
- A missing path returns the decoder `IoError` and does not apply a command.

### Evidence
- `E5St2Replay.FileReplayAndMissingFile` passed. The missing path returned `IoError`, `total_resting_orders` stayed `0`, and the next add returned sequence `1`.
- `./build/replay --file /tmp/e5_no_such_replay.itch` printed `IoError` and exited 1.

### Acceptance Criteria
- AC18: PASS

## R19 - Existing decoder failures (Sub-Task: ST4)
Status: PASS

### Implementation
- S2 uses the existing decoder failure and skip results.

### Evidence
- `E5St2Replay.TruncatedAndOtherSymbol` passed. A truncated trailing `A` returned `Truncated`. A message for symbol `T` decoded with symbol `S` returned `Skipped`, and the book stayed empty.

### Acceptance Criteria
- AC19: PASS

## R20 - S2 builds (Sub-Task: ST4)
Status: PASS

### Implementation
- `CMakeLists.txt` adds `e5_st2_replay`, ctest `e5_st2`, and executable `replay`.

### Evidence
- Debug flags: `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, with no `-fsanitize`.
- Debug `./build/e5_st2_replay` passed 5 tests. Debug ctest `e5_st2` passed 1 of 1.
- Sanitizer flags include `-fsanitize=address,undefined -fno-sanitize-recover=undefined`.
- Sanitizer `./build-san/e5_st2_replay` passed 5 tests. Sanitizer ctest `e5_st2` passed 1 of 1.
- The sanitizer output contained no sanitizer report.

### Acceptance Criteria
- AC20: PASS

## R21 - S1 stays (Sub-Task: ST4)
Status: PASS

### Implementation
- The S1 test was not changed for S2.

### Evidence
- `./build/e5_st1_fuzz` passed 2 tests. Debug ctest `e5_st1` passed.

### Acceptance Criteria
- AC21: PASS

## R22 - OrderBook stays unchanged (Sub-Task: ST4)
Status: PASS

### Implementation
- S2 did not edit `OrderBook` sources.

### Evidence
- `git diff -- include/lob/order_book.hpp src/order_book.cpp src/itch_decoder.cpp` produced no output.

### Acceptance Criteria
- AC22: PASS

## R23 - S2 boundary (Sub-Task: ST4)
Status: PASS

### Implementation
- Replay does not start `ItchPipeline`.

### Evidence
- `CMakeLists.txt`, `src/replay_main.cpp`, and `src/itch_replay.cpp` contain no `rdtscp`, no `perf`, and no `ItchPipeline`.

### Acceptance Criteria
- AC23: PASS

## R24 - Earlier unverified records (Sub-Task: ST4)
Status: PASS

### Implementation
- This record does not change earlier verification files.

### Evidence
- At that run, E3-S1 R9 and AC7 remained `UNVERIFIED` in `verify/limit_order_book_itch_verification.md`.
- At that run, Epic 1 S5 remained `UNVERIFIED` in `verify/limit_order_book_verification.md`.

### Acceptance Criteria
- AC24: PASS

## R25 - Benchmark book (Sub-Task: ST5)
Status: PASS

### Implementation
- `src/rdtscp_bench.cpp` creates `PooledOrderBook::create(64, 128, 90, 110, Direct)` and does not construct `OrderBook`.

### Evidence
- Open-folder Debug rebuild used `LOB_SANITIZE=OFF`, `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, and no `-fsanitize`.
- `./build/bench` printed the three operation lines and exited `0`.
- Source line `PooledOrderBook::create(64, 128, 90, 110, PooledOrderBook::LadderKind::Direct)` is the book constructor.

### Acceptance Criteria
- AC25: PASS

## R26 - Fence around each timed command (Sub-Task: ST5)
Status: PASS

### Implementation
- `StartSample` runs `_mm_lfence` and then `__rdtscp`.
- `EndSample` runs `__rdtscp` and then `_mm_lfence`.

### Evidence
- `objdump -d build/bench` showed `lfence`, then `rdtscp`, and later `rdtscp`, then `lfence`.
- The timed add, cancel, and modify calls sit between `StartSample` and `EndSample`.

### Acceptance Criteria
- AC26: PASS

## R27 - Warmup and measured samples (Sub-Task: ST5)
Status: PASS

### Implementation
- `kWarmup` is `1000` and `kSamples` is `10000`.
- Warmup cycles are discarded. Only the measured loop stores samples.

### Evidence
- Source inspection of those constants and both loops.
- `./build/bench` completed add, cancel, and modify and exited `0`.

### Acceptance Criteria
- AC27: PASS

## R28 - Timed command shapes (Sub-Task: ST5)
Status: PASS

### Implementation
- A timed add is a `Gtc` buy, quantity `1`, price `100`, followed by an untimed cancel.
- A cancel sample adds that shape untimed, then times the cancel.
- A modify sample times a same-price modify from quantity `2` to quantity `1`, then restores quantity `2`.
- The book is recreated when accepted ids reach `128`.

### Evidence
- Source inspection of those shapes and the accepted-id limit.
- A probe of the same shapes printed `SHAPE_OK`. Add, cancel, modify, and restore were not rejected.
- `bench` exits `1` if a timed command is rejected. The Debug run exited `0`.

### Acceptance Criteria
- AC28: PASS

## R29 - Percentiles and no latency bound (Sub-Task: ST5)
Status: PASS

### Implementation
- Samples are sorted ascending. p50, p99, and p99.9 are indexes `4999`, `9899`, and `9989`.

### Evidence
- `./build/bench` printed:
  - `add p50 1702 p99 4186 p99.9 8073`
  - `cancel p50 1219 p99 1403 p99.9 1863`
  - `modify p50 828 p99 1702 p99.9 2254`
- The process exited `0`. No cycle count failed the run.

### Acceptance Criteria
- AC29: PASS

## R30 - bench command (Sub-Task: ST6)
Status: PASS

### Implementation
- Executable `bench` takes no sample-count flags.

### Evidence
- `./build/bench` printed the three lines and exited `0`.

### Acceptance Criteria
- AC30: PASS

## R31 - Missing timer and unknown argument (Sub-Task: ST6)
Status: PASS

### Implementation
- `bench` exits `1` for an unknown argument.
- If `rdtscp` cannot be used, `bench` prints `rdtscp unavailable` and exits `1`.

### Evidence
- This host exposes `rdtscp` in `/proc/cpuinfo`.
- `./build/bench unexpected` printed `usage: bench`, printed no percentile line, and exited `1`.
- A verification probe compiled from the same `bench` sources with the timer forced unavailable printed `rdtscp unavailable`, printed no percentile line, and exited `1`.

### Acceptance Criteria
- AC31: PASS

## R32 - Debug measurement (Sub-Task: ST6)
Status: PASS

### Implementation
- The recorded measurement is the open-folder Debug `bench`.

### Evidence
- Debug `bench` flags were `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, with no `-fsanitize`.
- `./build/bench` was the recorded run.
- The sanitizer `bench` was built separately and was not the measurement run. Its flags included `-fsanitize=address,undefined -fno-sanitize-recover=undefined`.

### Acceptance Criteria
- AC32: PASS

## R33 - OrderBook stays unchanged (Sub-Task: ST6)
Status: PASS

### Implementation
- S3 did not edit `OrderBook` sources.

### Evidence
- `git diff -- include/lob/order_book.hpp src/order_book.cpp` was empty.

### Acceptance Criteria
- AC33: PASS

## R34 - Earlier checks stay, and perf stat stays later (Sub-Task: ST6)
Status: PASS

### Implementation
- S3 adds executable `bench` and no `perf stat` step.

### Evidence
- `./build/e5_st1_fuzz` passed 2 tests.
- `./build/e5_st2_replay` passed 5 tests.
- Debug `ctest --test-dir build -R 'e5_st1|e5_st2'` passed 2 of 2.
- `CMakeLists.txt`, `src/rdtscp_bench.cpp`, and `src/bench_main.cpp` contain no `perf` step.

### Acceptance Criteria
- AC34: PASS

## R35 - Earlier unverified records (Sub-Task: ST6)
Status: PASS

### Implementation
- The S3 record does not change the earlier unverified records.

### Evidence
- At that run, `verify/limit_order_book_itch_verification.md` final status was `UNVERIFIED`. R9 and AC7 were `UNVERIFIED`.
- At that run, `verify/limit_order_book_verification.md` final status was `UNVERIFIED`.

### Acceptance Criteria
- AC35: PASS

## R36 - Counter book and command shapes (Sub-Task: ST7)
Status: PASS

### Implementation
- `src/perf_counters.cpp` creates `PooledOrderBook::create(64, 128, 90, 110, Direct)` and uses the S3 add, cancel, and modify shapes.

### Evidence
- A later `/verify` E5-S4 on 31 Dec 2026 rebuilt the open-folder Debug targets and re-ran the checks. Sources matched the session worktree before that run.
- Source inspection shows `PooledOrderBook::create(64, 128, 90, 110, PooledOrderBook::LadderKind::Direct)` and the S3 add, cancel, and modify shapes.
- `./build/counters --measure add`, `--measure cancel`, and `--measure modify` each printed no counter values and exited `0`.
- The S4 sources do not construct `OrderBook`.

### Acceptance Criteria
- AC36: PASS

## R37 - perf events (Sub-Task: ST7)
Status: Discarded

### Implementation
- The harness requests `cycles`, `instructions`, `cache-misses`, and `branch-misses`.

### Evidence
- Source inspection shows `perf stat` is invoked with `cycles,instructions,cache-misses,branch-misses`.
- `perf stat -e cycles,instructions,cache-misses,branch-misses -- true` printed that perf was not found for kernel `5.15.167.4-microsoft` and exited `2`.
- No counter values were recorded.

### Acceptance Criteria
- AC37: PASS

## R38 - Warmup and measured collection (Sub-Task: ST7)
Status: Discarded

### Implementation
- `kWarmup` is `1000` and `kSamples` is `10000`.
- Add, cancel, and modify run separately.
- The collection path starts `perf stat` after warmup and before the measured loop.

### Evidence
- Source inspection shows those loops and that `perf stat` is started after the warmup loop.
- `./build/counters --measure add`, `--measure cancel`, and `--measure modify` each exited `0`. Those runs do not start `perf stat`.
- `./build/counters` printed `perf counters could not be collected` and exited `0`.
- `perf stat` cannot collect counters on this host, so this run did not observe `perf stat` covering the 10,000 measured commands.

### Acceptance Criteria
- AC38: Discarded

## R39 - counters command (Sub-Task: ST7)
Status: Discarded

### Implementation
- Executable `counters` prints the four counter values only when collection succeeds.

### Evidence
- `./build/counters` did not print cycles, instructions, cache misses, or branch misses, because collection failed.
- The successful-collection print path was not executed.

### Acceptance Criteria
- AC39: Discarded

## R40 - Missing collection (Sub-Task: ST8)
Status: PASS

### Implementation
- A failed collection prints that the counters could not be collected and exits `0`.

### Evidence
- Open-folder Debug rebuild used `LOB_SANITIZE=OFF`, `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, and no `-fsanitize`.
- `./build/counters` printed `perf counters could not be collected`, printed no counter values, and exited `0`.
- Standard error warned that perf was not found for kernel `5.15.167.4-microsoft`.

### Acceptance Criteria
- AC40: PASS

## R41 - Unknown argument (Sub-Task: ST8)
Status: PASS

### Implementation
- An unknown argument exits `1`.

### Evidence
- `./build/counters unexpected` printed `usage: counters` on standard error, printed no counter values, and exited `1`.

### Acceptance Criteria
- AC41: PASS

## R42 - Debug collection (Sub-Task: ST8)
Status: PASS

### Implementation
- The recorded collection run is the Debug `counters` binary.

### Evidence
- Debug `counters` flags were `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, with no `-fsanitize`.
- `./build/counters` was the recorded run.
- The sanitizer `counters` binary was not the collection run.

### Acceptance Criteria
- AC42: PASS

## R43 - OrderBook stays unchanged (Sub-Task: ST8)
Status: PASS

### Implementation
- S4 did not edit `OrderBook` sources.

### Evidence
- `git diff -- include/lob/order_book.hpp src/order_book.cpp` was empty.

### Acceptance Criteria
- AC43: PASS

## R44 - Earlier checks stay (Sub-Task: ST8)
Status: PASS

### Implementation
- S4 adds `counters` and does not change the S3 percentile report.

### Evidence
- `./build/e5_st1_fuzz` passed 2 tests.
- `./build/e5_st2_replay` passed 5 tests.
- Debug `ctest --test-dir build -R 'e5_st1|e5_st2'` passed 2 of 2.
- `./build/bench` printed `add p50 1495 p99 2070 p99.9 2668`, `cancel p50 1058 p99 1403 p99.9 1771`, and `modify p50 736 p99 1035 p99.9 1357`, and exited `0`.

### Acceptance Criteria
- AC44: PASS

## R45 - Earlier unverified records (Sub-Task: ST8)
Status: PASS

### Implementation
- The S4 record does not rewrite the earlier verification files. The missing-collection result was later recorded from the executed `counters` run.

### Evidence
- At that run, `verify/limit_order_book_itch_verification.md` final status was `UNVERIFIED`.
- At that run, `verify/limit_order_book_verification.md` final status was `UNVERIFIED`.
- At that run, R37, R38, R39, AC38, and AC39 were `UNVERIFIED` because counters were not collected. Those ids were later discarded and are not marked `PASS`.

### Acceptance Criteria
- AC45: PASS

## R46 - Existing suites stay (Sub-Task: ST9)
Status: PASS

### Implementation
- `e5_st1_fuzz` and `e5_st2_replay` stay. ctest names `e5_st1` and `e5_st2` stay.

### Evidence
- Open-folder Debug rebuild used `LOB_SANITIZE=OFF`, `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, and no `-fsanitize`.
- `./build/e5_st1_fuzz` passed 2 tests.
- `./build/e5_st2_replay` passed 5 tests.
- Debug `ctest --test-dir build -R 'e5_st1|e5_st2|e5_st5'` passed 3 of 3, including `e5_st1` and `e5_st2`.

### Acceptance Criteria
- AC46: PASS

## R47 - Combined suite (Sub-Task: ST9)
Status: PASS

### Implementation
- `tests/e5_st5_suite.cpp` is executable `e5_st5_suite`, ctest `e5_st5`.
- The suite re-runs seeds `1` through `32`, 64 commands, sequence, events, and the named S1 queries.
- A forced disagreement prints the seed and the command sequence.
- The suite replays a synthetic stream and a caller file, and a missing file reports `IoError` and leaves the book unchanged.

### Evidence
- `./build/e5_st5_suite` passed 4 tests: `FuzzerSeedsMatchOracleAndQueries`, `ForcedDisagreementPrintsSeedAndCommands`, `ReplaySyntheticFileAndMissingFile`, and `LaunchesReplayBenchAndCounters`.

### Acceptance Criteria
- AC47: PASS
- AC48: PASS

## R48 - Suite launches the harness (Sub-Task: ST9)
Status: PASS

### Implementation
- The suite launches `replay --synthetic 1`, `bench`, and `counters`.

### Evidence
- `E5St5Suite.LaunchesReplayBenchAndCounters` passed.
- That test requires `replay --synthetic 1` to exit `0`, `bench` to print add, cancel, and modify p50, p99, and p99.9, and `counters` to exit `0` with either the four counter values or the missing-collection print and no invented values.

### Acceptance Criteria
- AC49: PASS

## R49 - Direct harness runs (Sub-Task: ST9)
Status: PASS

### Implementation
- S5 adds the test executable `e5_st5_suite` and no new command-line program.

### Evidence
- `./build/replay --synthetic 1` exited `0` and printed `best_bid=96,1,1`.
- `./build/bench` printed `add p50 1518 p99 2346 p99.9 2806`, `cancel p50 1081 p99 1472 p99.9 2070`, and `modify p50 736 p99 828 p99.9 1173`, and exited `0`.
- `./build/counters` printed `perf counters could not be collected` and exited `0`.
- `CMakeLists.txt` adds `e5_st5_suite` and does not add another command program.

### Acceptance Criteria
- AC50: PASS

## R50 - GoogleTest builds (Sub-Task: ST10)
Status: PASS

### Implementation
- Debug and sanitizer builds both compile the three GoogleTest programs.

### Evidence
- Debug `./build/e5_st1_fuzz` passed 2 tests, `./build/e5_st2_replay` passed 5 tests, and `./build/e5_st5_suite` passed 4 tests.
- Sanitizer rebuild used `LOB_SANITIZE=ON` and `-fsanitize=address,undefined -fno-sanitize-recover=undefined`.
- Sanitizer `./build-san/e5_st1_fuzz` passed 2 tests, `./build-san/e5_st2_replay` passed 5 tests, and `./build-san/e5_st5_suite` passed 4 tests.
- Sanitizer ctest `e5_st1`, `e5_st2`, and `e5_st5` passed 3 of 3.
- The sanitizer suite rerun printed no AddressSanitizer or UndefinedBehaviorSanitizer report.

### Acceptance Criteria
- AC51: PASS

## R51 - Measurement stays on Debug (Sub-Task: ST10)
Status: PASS

### Implementation
- The recorded `bench` and `counters` runs are the Debug binaries.

### Evidence
- Debug `bench` and `counters` flags were `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`, with no `-fsanitize`.
- `./build/bench` and `./build/counters` were the recorded runs.
- The sanitizer build was not used as the measurement run or the collection run.

### Acceptance Criteria
- AC52: PASS

## R52 - Checks are not weakened (Sub-Task: ST10)
Status: PASS

### Implementation
- The S1 and S2 assertions stay. A missing collection still prints no invented values.

### Evidence
- `./build/e5_st1_fuzz` and `./build/e5_st5_suite` still compare sequence, events, and the named queries, and the forced disagreement still prints the seed and the command sequence.
- `./build/counters` printed `perf counters could not be collected`, printed no counter values, and exited `0`.
- `perf stat -e cycles,instructions,cache-misses,branch-misses -- true` exited `2`.
- The missing-collection result was observed. Successful `perf stat` collection is discarded and is not a required check.

### Acceptance Criteria
- AC53: PASS

## R53 - OrderBook stays unchanged (Sub-Task: ST10)
Status: PASS

### Implementation
- S5 did not edit `OrderBook` sources.

### Evidence
- `git diff -- include/lob/order_book.hpp src/order_book.cpp` was empty.

### Acceptance Criteria
- AC54: PASS

## R54 - Earlier checks stay (Sub-Task: ST10)
Status: PASS

### Implementation
- S5 adds the combined suite and does not change the S3 percentile report or the S4 missing-collection result.

### Evidence
- `./build/e5_st1_fuzz` passed 2 tests.
- `./build/e5_st2_replay` passed 5 tests.
- `./build/bench` printed the S3 percentile lines and exited `0`.
- `./build/counters` printed `perf counters could not be collected`, printed no invented values, and exited `0`.

### Acceptance Criteria
- AC55: PASS

## R55 - Earlier unverified records stay unverified (Sub-Task: ST10)
Status: PASS

### Implementation
- The S5 record does not rewrite the earlier verification files. Discarded successful-collection ids are not marked `PASS`.

### Evidence
- At that run, `verify/limit_order_book_itch_verification.md` final status was `UNVERIFIED`.
- At that run, `verify/limit_order_book_verification.md` final status was `UNVERIFIED`.
- At that run, R37, R38, R39, AC38, and AC39 were `UNVERIFIED`. Those ids were later discarded and are not marked `PASS`.

### Acceptance Criteria
- AC56: PASS

## R56 - S5 adds tests only (Sub-Task: ST10)
Status: PASS

### Implementation
- S5 adds `tests/e5_st5_suite.cpp` and the CMake suite target.

### Evidence
- `git diff -- include/lob/order_book.hpp src/order_book.cpp` was empty.
- No product command, reject reason, or matching rule was added.

### Acceptance Criteria
- AC56: PASS

# Final Status
PASS

## Issues
- The earlier `/verify` E5-S4 and `/verify` E5-S5 runs were `UNVERIFIED` because successful `perf stat` collection was not observed. Those earlier notes stay as history.
- On 1 Jan 2027 the user discarded successful `perf stat` collection. R37, R38, R39, AC38, and AC39 stay in place and are discarded. They are not marked `PASS`.
- The remaining required Epic 5 checks passed. R40 and AC40 passed because `counters` printed that collection failed, printed no invented values, and exited `0`. R46–R56 and AC46–AC56 passed. No executed check failed.
- On 1 Jan 2027 the user asked to update the stale records and said that if the discarded leftover does not matter, it should be dropped. Discarded successful-collection checks no longer hold this record `UNVERIFIED`.
- Epic 1 verification is now `PASS`. Epic 3 verification is now `PASS`. This Epic 5 record does not rewrite those files.
- S4 and S5 stay. S4 keeps `counters` and the missing-collection result. S5 keeps the combined suite.

## Traceability
- R1–R12 -> ST1–ST2 -> S1 plan -> S1 suite -> AC1–AC12 -> PASS
- R13–R17 -> ST3 -> S2 plan -> replay library, CLI, and S2 suite -> AC13–AC17 -> PASS
- R18–R24 -> ST4 -> S2 plan -> missing-file, decoder, and build checks -> AC18–AC24 -> PASS
- R25–R29 -> ST5 -> S3 plan -> `bench` fence, samples, and percentiles -> AC25–AC29 -> PASS
- R30–R35 -> ST6 -> S3 plan -> command line, Debug measurement, and S3 boundary -> AC30–AC35 -> PASS
- R36 -> ST7 -> S4 plan -> counter book and shapes -> AC36 -> PASS
- R37 -> ST7 -> S4 plan -> perf event request -> AC37 PASS, R37 Discarded
- R38 -> ST7 -> S4 plan -> warmup and measured collection -> AC38 Discarded
- R39 -> ST7 -> S4 plan -> successful counter report -> AC39 Discarded
- R40–R45 -> ST8 -> S4 plan -> missing collection, Debug run, and S4 boundary -> AC40–AC45 -> PASS
- R46–R49 -> ST9 -> S5 plan -> existing suites, combined suite, and harness runs -> AC46–AC50 -> PASS
- R50–R56 -> ST10 -> S5 plan -> both builds, Debug measurement, and S5 boundary -> AC51–AC56 -> PASS
