# Verification: E5-S1 Differential Fuzzer, E5-S2 ITCH Replay, and E5-S3 rdtscp Benchmarks

S1 `/verify` on 31 Dec 2026 stays `PASS`. S2 `/verify` on 31 Dec 2026 stays `PASS`. This file also records `/verify` E5-S3 on 31 Dec 2026. The specification stayed `APPROVED` and was not edited. Commands ran in the open project folder. E3-S1 R9 and AC7 stay `UNVERIFIED`. Epic 1 S5 stays `UNVERIFIED`.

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
- E3-S1 R9 and AC7 remain `UNVERIFIED` in `verify/limit_order_book_itch_verification.md`.
- Epic 1 S5 remains `UNVERIFIED` in `verify/limit_order_book_verification.md`.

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
- `verify/limit_order_book_itch_verification.md` final status stays `UNVERIFIED`. R9 and AC7 stay `UNVERIFIED`.
- `verify/limit_order_book_verification.md` final status stays `UNVERIFIED`.

### Acceptance Criteria
- AC35: PASS

# Final Status
PASS

## Issues
- None for R1–R35 and AC1–AC35. E3-S1 R9 and AC7 stay `UNVERIFIED`. Epic 1 S5 stays `UNVERIFIED`.

## Traceability
- R1–R12 -> ST1–ST2 -> S1 plan -> S1 suite -> AC1–AC12 -> PASS
- R13–R17 -> ST3 -> S2 plan -> replay library, CLI, and S2 suite -> AC13–AC17 -> PASS
- R18–R24 -> ST4 -> S2 plan -> missing-file, decoder, and build checks -> AC18–AC24 -> PASS
- R25–R29 -> ST5 -> S3 plan -> `bench` fence, samples, and percentiles -> AC25–AC29 -> PASS
- R30–R35 -> ST6 -> S3 plan -> command line, Debug measurement, and S3 boundary -> AC30–AC35 -> PASS
