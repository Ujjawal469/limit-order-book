# Specification: E5-S1 Differential Fuzzer, E5-S2 ITCH Replay, E5-S3 rdtscp Benchmarks, E5-S4 perf stat, and E5-S5 Tests

## Status
APPROVED

On 1 Jan 2027 the user asked to discard the unimportant leftover checks and edit their stories. Successful `perf stat` collection is discarded. R37, R38, R39, AC38, and AC39 stay in place and are discarded. They are not renumbered and they are not marked `PASS`. The other requirement text stays. On 1 Jan 2027 the user approved this edited specification with the message "ok approve that". The previously approved text was R1–R56 and AC1–AC56. On 1 Jan 2027 the user asked to update the stale records. Missing collection is the required `counters` result on this host. Discarded successful-collection ids are not required and are not marked `PASS`.

## Intent
S1 compares `PooledOrderBook` with the Epic 1 `OrderBook` oracle on add, cancel, and modify. A seeded generator produces 32 sequences of 64 commands. After each command, the sequence number, the events, and the chosen query results must match. A disagreement prints the seed and the full command sequence, then fails. `OrderBook` stays unchanged.

Accepted S1 design: `prototype/limit_order_book_fuzz_prototype_v1.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/33 at `a60f5c0`.

S2 intent: replay synthetic ITCH streams and a caller-supplied ITCH file through the existing decoder onto `PooledOrderBook`. A missing file is reported, applies nothing, and leaves the book unchanged.

Accepted S2 design: `prototype/limit_order_book_fuzz_prototype_v2.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/35 at `849610b`.

S3 intent: measure `PooledOrderBook` add, cancel, and modify with `rdtscp` and report p50, p99, and p99.9. This epic sets no pass or fail latency bound.

Accepted S3 design: `prototype/limit_order_book_fuzz_prototype_v3.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/37 at `c7dbb01`.

S4 intent: run `counters` on `PooledOrderBook` add, cancel, and modify. If `perf` counters cannot be collected, the command prints that they could not be collected, prints no invented values, and exits `0`. Successful `perf stat` collection is discarded.

Accepted S4 design: `prototype/limit_order_book_fuzz_prototype_v4.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/39 at `a5e2fba`.

S5 intent: GoogleTest covers the differential fuzzer and the ITCH replay checks. The Debug build and the sanitizer build both run those tests. The command-line harness runs replay, the `rdtscp` measurement, and `counters`. Successful `perf stat` collection is discarded. A check is not weakened to obtain a pass.

Accepted S5 design: `prototype/limit_order_book_fuzz_prototype_v5.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/40 at `393208f`.

## Story Coverage
- **S1 (Differential fuzzer):** R1, R2, R3, R4, R5, R6, R7, R8, R9, R10, R11, R12
- **S2 (ITCH replay):** R13, R14, R15, R16, R17, R18, R19, R20, R21, R22, R23, R24
- **S3 (rdtscp benchmarks):** R25, R26, R27, R28, R29, R30, R31, R32, R33, R34, R35
- **S4 (perf stat):** R36, R37, R38, R39, R40, R41, R42, R43, R44, R45
- **S5 (Tests):** R46, R47, R48, R49, R50, R51, R52, R53, R54, R55, R56

## Requirements

### R1 - Books under comparison
Each sequence creates `PooledOrderBook::create(64, 128, 90, 110, Direct)` and a fresh `OrderBook`. Both books start empty. The first command of each sequence is sequence `1` on both books.

### R2 - Seeds and sequence length
The seed type is `uint64_t`. The run uses seeds `1` through `32`. Each seed produces one sequence of 64 commands. The same seed produces the same command sequence.

### R3 - Compared commands
Each generated command is an add, a cancel, or a modify. The same command is applied to both books before the comparison. Epic 4 commands are not generated.

### R4 - Shared rejects
The generator may produce valid commands and the shared Epic 1 rejects: quantity `0`, a non-positive price, a duplicate id, an invalid time in force, insufficient `FOK` liquidity, a crossing `PostOnly`, and a cancel or modify of an unknown id. Those rejects are compared on both books.

### R5 - Capacity and window stay out of the generated sequence
A valid add or modify price is inside `90` through `110`. The generator does not produce a positive price outside that window. The generator does not produce a command that would return `CapacityExhausted` on `PooledOrderBook`.

### R6 - Sequence and events
After each command, both books return the same sequence number and the same event list, including event order and event fields.

### R7 - Queries
After each command, these query results match: `best_bid`, `best_ask`, `spread`, `total_resting_orders`, `bid_level_count`, `ask_level_count`, `depth` for both sides with `max_levels` `21`, and `find_order` for each order id that the sequence has used.

### R8 - Disagreement
If any compared result differs, the run prints the seed and the full command sequence of that seed, then fails. The run does not continue to a later seed after a failure.

### R9 - OrderBook stays unchanged
S1 does not modify `OrderBook` sources.

### R10 - GoogleTest and both builds
S1 is a GoogleTest suite. The Debug build and the existing sanitizer build both run that suite. A sanitizer report fails the sanitizer run.

### R11 - S1 boundary
S1 adds no command-line harness, no ITCH replay, no `rdtscp` measurement, and no `perf stat` collection.

### R12 - Earlier unverified records
S1 does not rewrite the Epic 3 or Epic 1 verification records. Those records were later verified separately and are now `PASS`.


### R13 - Replay book
S2 replay uses `PooledOrderBook::create(64, 128, 90, 110, Direct)`. The replay does not compare the book with `OrderBook`.

### R14 - Existing decoder
Synthetic bytes are passed to `ItchDecoder::decode_buffer`. A caller-supplied path is passed to `ItchDecoder::decode_file`. The existing ITCH mapping, symbol filter, skip rules, and decoder reasons stay unchanged.

### R15 - Synthetic stream
A synthetic seed is `uint64_t`. The same seed produces the same stream. One seed emits 32 messages. The stream contains the named messages `A`/`F`, `E`/`C`, `X`, `D`, and `U` for the configured symbol. Synthetic prices stay inside `90` through `110`.

### R16 - Command line
The replay harness accepts `replay --synthetic SEED` and `replay --file PATH`. `[Domain Best-Practice Default]` `--symbol` selects the decoder symbol, and the default symbol is `S`.

### R17 - Applied replay
An applied named message updates `PooledOrderBook` through the existing decoder. After a finished replay, the harness reports decoder results and the book queries `best_bid`, `best_ask`, and `find_order` for each order id used by an applied add.

### R18 - Missing file
A missing caller-supplied file reports `IoError`, applies nothing, and leaves a fresh book unchanged.

### R19 - Existing decoder failures
A truncated message, an unknown type, or an invalid side keeps the existing decoder failure, is not applied, and leaves the book unchanged by that message. A message for another symbol keeps the existing skip.

### R20 - S2 builds
GoogleTest covers synthetic replay, file replay, and the missing-file case. The Debug build and the existing sanitizer build both run those tests. A sanitizer report fails the sanitizer run.

### R21 - S1 stays
S2 does not change the S1 fuzzer results.

### R22 - OrderBook stays unchanged
S2 does not modify `OrderBook` sources.

### R23 - S2 boundary
S2 adds no `rdtscp` measurement and no `perf stat` collection. S2 does not use the Epic 3 pipeline.

### R24 - Earlier unverified records
S2 does not mark E3-S1 R9, E3-S1 AC7, or Epic 1 S5 as `PASS`.

### R25 - Benchmark book
The benchmark creates `PooledOrderBook::create(64, 128, 90, 110, Direct)`. `OrderBook` is not constructed for the measurement.

### R26 - Fence around each timed command
Each timed command starts with `lfence`, then `rdtscp`. `[Domain Best-Practice Default]` The closing sample is `rdtscp`, then `lfence`. The sample is the closing timestamp minus the opening timestamp, in timestamp-counter cycles.

### R27 - Warmup and measured samples
Add, cancel, and modify are measured separately. Each operation runs 1,000 warmup commands. Those warmup samples are discarded. Each operation then keeps 10,000 measured samples.

### R28 - Timed command shapes
`[Domain Best-Practice Default]` A timed add is a `GTC` buy of a fresh id, quantity `1`, at price `100`. An untimed cancel then removes that resting order. A cancel sample adds that same shape without timing, then times the cancel. A modify sample adds quantity `2` at price `100` without timing, times a same-price modify to quantity `1`, and restores quantity `2` with an untimed modify. An accepted id is never reused. When the next add would need a 129th accepted id, the harness creates a fresh book of the same shape. That create is not timed and is not a sample. Timed prices stay inside `90` through `110`.

### R29 - Percentiles and no latency bound
`[Domain Best-Practice Default]` The 10,000 samples of one operation are sorted ascending. Nearest rank is used: p50 is sample 5,000, p99 is sample 9,900, and p99.9 is sample 9,990. The report prints those three cycle counts for add, for cancel, and for modify. No cycle count fails the run.

### R30 - bench command
The harness command is `bench`. The warmup count and the sample count are fixed. A completed report exits `0`.

### R31 - Missing timer and unknown argument
`[Domain Best-Practice Default]` If `rdtscp` cannot be used, `bench` prints that the timer is unavailable, prints no invented percentiles, and exits `1`. An unknown argument exits `1` and prints no percentile report.

### R32 - Debug measurement
The recorded measurement runs on the Debug build and on one caller thread. The sanitizer build is not the measurement run.

### R33 - OrderBook stays unchanged
S3 does not change `include/lob/order_book.hpp` or `src/order_book.cpp`.

### R34 - Earlier checks stay, and perf stat stays later
After S3, the S1 suite and the S2 suite still pass. S3 adds no `perf stat` step.

### R35 - Earlier unverified records stay unverified
The S3 record does not rewrite the Epic 3 or Epic 1 verification records. Those records were later verified separately and are now `PASS`.

### R36 - Counter book and command shapes
`[Domain Best-Practice Default]` The counter run creates `PooledOrderBook::create(64, 128, 90, 110, Direct)` and uses the S3 add, cancel, and modify shapes, including book recreation before a 129th accepted id. `OrderBook` is not constructed.

### R37 - perf events
Discarded. Successful `perf stat` recording of `cycles`, `instructions`, `cache-misses`, and `branch-misses` is no longer a required check. This id is not renumbered and is not marked `PASS`.

### R38 - Warmup and measured collection
Discarded. Observing `perf stat` across the 1,000 warmup commands and the 10,000 measured commands is no longer a required check. This id is not renumbered and is not marked `PASS`.

### R39 - counters command
Discarded. The successful-collection report of cycles, instructions, cache misses, and branch misses is no longer a required check. The command name `counters` stays. This id is not renumbered and is not marked `PASS`.

### R40 - Missing collection
`[Domain Best-Practice Default]` If the counters cannot be collected, `counters` prints that the counters could not be collected, prints no invented values, and exits `0`.

### R41 - Unknown argument
`[Domain Best-Practice Default]` `counters` with an unknown argument exits `1` and prints no counter values.

### R42 - Debug collection
The recorded collection runs on the Debug build and on one caller thread. The sanitizer build is not the collection run.

### R43 - OrderBook stays unchanged
S4 does not change `include/lob/order_book.hpp` or `src/order_book.cpp`.

### R44 - Earlier checks stay
After S4, the S1 suite, the S2 suite, and `bench` still run. S4 does not change the S3 percentile report.

### R45 - Earlier unverified records stay unverified
The S4 record does not rewrite the Epic 3 or Epic 1 verification records. Those records were later verified separately and are now `PASS`. A missing `perf` collection is recorded from the executed `counters` result.

### R46 - Existing suites stay
S5 keeps `e5_st1_fuzz` and `e5_st2_replay`. ctest names `e5_st1` and `e5_st2` stay.

### R47 - Combined suite
S5 adds one combined suite that re-runs the S1 fuzzer checks and the S2 replay checks. `[Domain Best-Practice Default]` The suite is `tests/e5_st5_suite.cpp`, executable `e5_st5_suite`, and ctest `e5_st5`.

### R48 - Suite launches the harness
The combined suite launches `replay`, `bench`, and `counters`. `[Domain Best-Practice Default]` The replay launch is `replay --synthetic 1`.

### R49 - Direct harness runs
`replay`, `bench`, and `counters` are also run directly. S5 adds no new command.

### R50 - GoogleTest builds
The Debug build and the existing sanitizer build both run the S5 GoogleTest checks. A sanitizer report fails the sanitizer run.

### R51 - Measurement stays on Debug
The recorded `bench` run and the recorded `counters` run stay on the Debug build. The sanitizer build is not the measurement run and is not the collection run.

### R52 - Checks are not weakened
S5 does not weaken a fuzzer, replay, benchmark, or counter check to obtain a pass. If `perf` counters cannot be collected, `counters` prints that the counters could not be collected, prints no invented values, and exits `0`.

### R53 - OrderBook stays unchanged
S5 does not change `include/lob/order_book.hpp` or `src/order_book.cpp`.

### R54 - Earlier checks stay
After S5, the S1 suite and the S2 suite still run. S5 does not change the S3 percentile report or the S4 missing-collection result.

### R55 - Earlier unverified records stay unverified
The S5 record does not rewrite the Epic 3 or Epic 1 verification records. Those records were later verified separately and are now `PASS`. Discarded successful-collection ids are not marked `PASS`.

### R56 - S5 adds tests only
S5 adds no product command, no reject reason, and no matching rule.

## Acceptance Criteria

### AC1 - Fresh books start at sequence 1
Requirements: R1
`PooledOrderBook::create(64, 128, 90, 110, Direct)` returns a book. A fresh `OrderBook` is created. The first compared command returns sequence `1` on both books.

### AC2 - Thirty-two seeds of sixty-four commands
Requirements: R2
The suite runs seeds `1` through `32`. Each seed applies 64 commands. Re-running one seed produces the same command sequence.

### AC3 - Only add, cancel, and modify are generated
Requirements: R3
Every generated command is an add, a cancel, or a modify. No iceberg, stop, auction, routing, or risk command is generated.

### AC4 - Shared rejects match
Requirements: R4, R6
A generated quantity `0` returns `InvalidQuantity` on both books. A generated non-positive price returns `InvalidPrice` on both books. A generated unknown cancel or modify id returns `UnknownOrderId` on both books. The sequence numbers match.

### AC5 - Window and capacity rejects are not generated
Requirements: R5
No generated command uses a positive price outside `90` through `110`. No generated command returns `PriceOutsideWindow` or `CapacityExhausted`.

### AC6 - Events match after each command
Requirements: R6
After every command of every seed, the two event lists are equal in length, order, and fields.

### AC7 - Queries match after each command
Requirements: R7
After every command of every seed, the named queries match, including `depth` with `max_levels` `21` and `find_order` for each used id.

### AC8 - A forced disagreement prints the seed and the commands
Requirements: R8
A test double that makes one compared result differ causes the run to print that seed and the full command sequence, and the test fails.

### AC9 - OrderBook sources are unchanged
Requirements: R9
`include/lob/order_book.hpp` and `src/order_book.cpp` are unchanged by S1.

### AC10 - Debug and sanitizer builds run the S1 suite
Requirements: R10
The Debug build runs the S1 GoogleTest suite and it passes. The sanitizer build runs the same suite, it passes, and it prints no sanitizer report.

### AC11 - S1 adds no later-story harness
Requirements: R11
S1 adds no replay command, no `rdtscp` benchmark target, and no `perf stat` step.

### AC12 - Earlier unverified records stay unverified
Requirements: R12
The S1 record does not rewrite the Epic 3 or Epic 1 verification records. Those records were later verified separately and are now `PASS`.


### AC13 - Replay book is the S1 shape
Requirements: R13
S2 creates `PooledOrderBook::create(64, 128, 90, 110, Direct)`. The S2 tests do not construct `OrderBook`.

### AC14 - Decoder entry points
Requirements: R14
A synthetic replay calls `decode_buffer`. A file replay calls `decode_file`. An `A` buy for the configured symbol is applied as a `GTC` add.

### AC15 - Same seed, same 32 messages
Requirements: R15
Seed `1` produces 32 messages. A second generation of seed `1` produces the same bytes. The stream includes `A` or `F`, `E` or `C`, `X`, `D`, and `U`.

### AC16 - Command line flags
Requirements: R16
`replay --synthetic 1` runs the synthetic replay. `replay --file PATH` runs the file replay. With no `--symbol`, the decoder symbol is `S`.

### AC17 - Queries after replay
Requirements: R17
After synthetic seed `1`, the reported `best_bid`, `best_ask`, and `find_order` results match the book after the same bytes are decoded in the test.

### AC18 - Missing file leaves the book unchanged
Requirements: R18
`replay --file` of a path that does not exist reports `IoError`. A fresh book's `total_resting_orders` stays `0`, and the next book sequence stays unused.

### AC19 - Existing failure and skip stay
Requirements: R19
A truncated message in a replay returns `Truncated` and does not apply that message. A message for another symbol is skipped.

### AC20 - Debug and sanitizer replay tests
Requirements: R20
The Debug build runs the S2 GoogleTest suite and it passes. The sanitizer build runs the same suite, it passes, and it prints no sanitizer report.

### AC21 - S1 suite still passes
Requirements: R21
`./build/e5_st1_fuzz` still passes after S2.

### AC22 - OrderBook sources stay unchanged
Requirements: R22
`include/lob/order_book.hpp` and `src/order_book.cpp` are unchanged by S2.

### AC23 - No benchmark in S2
Requirements: R23
S2 adds no `rdtscp` target and no `perf stat` step. The replay does not start `ItchPipeline`.

### AC24 - Earlier unverified records stay unverified
Requirements: R24
The S2 record does not rewrite the Epic 3 or Epic 1 verification records. Those records were later verified separately and are now `PASS`.

### AC25 - Benchmark book is the S1 shape
Requirements: R25
`bench` creates `PooledOrderBook::create(64, 128, 90, 110, Direct)`. The S3 measurement does not construct `OrderBook`.

### AC26 - Each sample uses the fence
Requirements: R26
A timed command is preceded by `lfence` and `rdtscp`, and followed by `rdtscp` and `lfence`. The recorded sample is the difference of those two timestamps, in cycles.

### AC27 - Warmup is discarded and 10000 samples are kept
Requirements: R27
Each of add, cancel, and modify runs 1,000 warmup commands and then 10,000 measured samples. The warmup samples are not part of the percentile set.

### AC28 - Timed shapes stay inside the book bounds
Requirements: R28
A timed add uses a fresh id, quantity `1`, and price `100`, and does not return `CapacityExhausted` or `PriceOutsideWindow`. A timed cancel removes a resting order that was added without timing. A timed modify changes remaining quantity from `2` to `1` at price `100`. A create used to stay within 128 accepted ids is not counted as a sample.

### AC29 - Separate percentile lines and no bound
Requirements: R29
`bench` prints add, cancel, and modify separately. Each line contains p50, p99, and p99.9 in cycles. For 10,000 sorted samples, those values are samples 5,000, 9,900, and 9,990. The process does not fail because of the cycle counts.

### AC30 - bench exits zero after the report
Requirements: R30
`bench` with no extra argument prints the three operation lines and exits `0`.

### AC31 - Missing timer or unknown argument fails
Requirements: R31
If the timer cannot be used, `bench` prints that the timer is unavailable, prints no invented percentiles, and exits `1`. `bench` with an unknown argument exits `1` and prints no percentile report.

### AC32 - Measurement is the Debug build
Requirements: R32
The recorded `bench` run uses the Debug build. That build has no `-fsanitize` flag. The sanitizer build is not used as the measurement run.

### AC33 - OrderBook sources stay unchanged
Requirements: R33
`include/lob/order_book.hpp` and `src/order_book.cpp` are unchanged by S3.

### AC34 - S1 and S2 still pass, and S3 adds no perf step
Requirements: R34
`./build/e5_st1_fuzz` and `./build/e5_st2_replay` still pass after S3. S3 adds no `perf stat` step.

### AC35 - Earlier unverified records stay unverified
Requirements: R35
The S3 record does not rewrite the Epic 3 or Epic 1 verification records. Those records were later verified separately and are now `PASS`.

### AC36 - Counter book is the S3 shape
Requirements: R36
`counters` creates `PooledOrderBook::create(64, 128, 90, 110, Direct)` and uses the S3 add, cancel, and modify shapes. The S4 run does not construct `OrderBook`.

### AC37 - Four perf events
Requirements: R37
The collection requests `cycles`, `instructions`, `cache-misses`, and `branch-misses`.

### AC38 - Warmup then 10000 measured commands
Requirements: R38
Discarded. This acceptance criterion is no longer required. It is not renumbered and is not marked `PASS`.

### AC39 - Successful collection prints four values
Requirements: R39
Discarded. This acceptance criterion is no longer required. It is not renumbered and is not marked `PASS`.

### AC40 - Missing collection invents nothing
Requirements: R40
When collection fails, `counters` prints that the counters could not be collected, prints no invented counter values, and exits `0`.

### AC41 - Unknown argument prints no counters
Requirements: R41
`counters` with an unknown argument exits `1` and prints no counter values.

### AC42 - Collection is the Debug build
Requirements: R42
The recorded `counters` run uses the Debug build. That build has no `-fsanitize` flag. The sanitizer build is not used as the collection run.

### AC43 - OrderBook sources stay unchanged
Requirements: R43
`include/lob/order_book.hpp` and `src/order_book.cpp` are unchanged by S4.

### AC44 - S1, S2, and bench still run
Requirements: R44
`./build/e5_st1_fuzz` and `./build/e5_st2_replay` still pass after S4. `./build/bench` still prints the S3 percentile lines and exits `0`.

### AC45 - Earlier unverified records stay unverified
Requirements: R45
The S4 record does not rewrite the Epic 3 or Epic 1 verification records. Those records were later verified separately and are now `PASS`. A missing collection is recorded from the executed `counters` result.

### AC46 - Existing suites still run
Requirements: R46
`./build/e5_st1_fuzz` and `./build/e5_st2_replay` still pass. ctest `e5_st1` and `e5_st2` still pass.

### AC47 - Combined suite re-runs the fuzzer checks
Requirements: R47
`./build/e5_st5_suite` runs seeds `1` through `32`. Each seed applies 64 commands. After each command, the sequence number, the events, and the named S1 queries match between `PooledOrderBook` and `OrderBook`. A disagreement prints the seed and the full command sequence, then fails.

### AC48 - Combined suite re-runs the replay checks
Requirements: R47
`./build/e5_st5_suite` replays a synthetic stream and a caller-supplied file through the existing decoder onto `PooledOrderBook::create(64, 128, 90, 110, Direct)`. A missing file reports `IoError`, applies nothing, and leaves the book unchanged.

### AC49 - Suite launches replay, bench, and counters
Requirements: R48
`./build/e5_st5_suite` launches `replay --synthetic 1`, `bench`, and `counters`. `replay --synthetic 1` exits `0`. `bench` prints add, cancel, and modify p50, p99, and p99.9 and exits `0`. `counters` either prints the four counter values for each operation and exits `0`, or prints that the counters could not be collected, prints no invented values, and exits `0`.

### AC50 - Direct harness runs and no new command
Requirements: R49
`replay`, `bench`, and `counters` are run directly. S5 adds no new command-line program.

### AC51 - Debug and sanitizer GoogleTest runs
Requirements: R50
The Debug build runs `e5_st1_fuzz`, `e5_st2_replay`, and `e5_st5_suite`. The sanitizer build runs the same three programs. A sanitizer report fails the sanitizer run.

### AC52 - Measurement and collection stay on Debug
Requirements: R51
The recorded `bench` run and the recorded `counters` run use the Debug build. That build has no `-fsanitize` flag. The sanitizer build is not used as the measurement run or the collection run.

### AC53 - Missing collection is not a pass
Requirements: R52
If `perf` counters cannot be collected, the S5 run shows `counters` printing that the counters could not be collected, printing no invented counter values, and exiting `0`.

### AC54 - OrderBook sources stay unchanged
Requirements: R53
`include/lob/order_book.hpp` and `src/order_book.cpp` are unchanged by S5.

### AC55 - Earlier checks stay
Requirements: R54
After S5, `./build/e5_st1_fuzz` and `./build/e5_st2_replay` still pass. `./build/bench` still prints the S3 percentile lines and exits `0`. A missing `counters` collection still prints no invented values and exits `0`.

### AC56 - Earlier unverified records stay unverified
Requirements: R55, R56
The S5 record does not rewrite the Epic 3 or Epic 1 verification records. Those records were later verified separately and are now `PASS`. Discarded successful-collection ids are not marked `PASS`. S5 adds no product command, no reject reason, and no matching rule.

## Constraints
- ISO C++20, the existing CMake layout, and the existing warning flags.
- `Price` stays `int64_t`. `Quantity` stays `uint64_t`. `OrderId` stays `uint64_t`. The seed stays `uint64_t`.
- The comparison runs on one caller thread.
- The `rdtscp` measurement runs on one caller thread.
- The `perf stat` collection runs on one caller thread.
- `OrderBook` stays the unchanged oracle.

## Out of Scope
- Invented `perf` counter values.
- Successful `perf stat` collection. R37, R38, R39, AC38, and AC39 are discarded.
- `Ring`.
- Epic 4 commands.
- Changing matching rules.
- A latency bound.
- A new command-line program for S5.
- Weakening a check to obtain a pass.
- Marking S4 `PASS` while its verification is not `PASS`.

## Unresolved Ambiguities (if any)
- None for S1 or S2. S2 `--symbol` default `S`, seed type `uint64_t`, and 32 synthetic messages are `[Domain Best-Practice Default]` from the accepted prototype. S3 timed command shapes, book recreation before a 129th accepted id, nearest-rank percentiles in cycles, the closing fence, and the missing-timer exit are `[Domain Best-Practice Default]` from the accepted prototype. S4 event names, the `counters` command, the S3 command shapes, and the missing-collection result are `[Domain Best-Practice Default]` from the accepted prototype. S5 suite names and the suite launch `replay --synthetic 1` are `[Domain Best-Practice Default]` from the accepted prototype.
