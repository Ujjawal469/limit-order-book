# Specification: E5-S1 Differential Fuzzer and E5-S2 ITCH Replay

## Status
APPROVED

S1 stays the previously approved text. R1–R12 and AC1–AC12 are unchanged. S2 adds R13–R24 and AC13–AC24. On 31 Dec 2026 the user approved the S2 text with the message "ok approve continue". R1–R24 and AC1–AC24 are the approved text.

## Intent
S1 compares `PooledOrderBook` with the Epic 1 `OrderBook` oracle on add, cancel, and modify. A seeded generator produces 32 sequences of 64 commands. After each command, the sequence number, the events, and the chosen query results must match. A disagreement prints the seed and the full command sequence, then fails. `OrderBook` stays unchanged.

Accepted S1 design: `prototype/limit_order_book_fuzz_prototype_v1.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/33 at `a60f5c0`.

S2 intent: replay synthetic ITCH streams and a caller-supplied ITCH file through the existing decoder onto `PooledOrderBook`. A missing file is reported, applies nothing, and leaves the book unchanged.

Accepted S2 design: `prototype/limit_order_book_fuzz_prototype_v2.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/35 at `849610b`.

## Story Coverage
- **S1 (Differential fuzzer):** R1, R2, R3, R4, R5, R6, R7, R8, R9, R10, R11, R12
- **S2 (ITCH replay):** R13, R14, R15, R16, R17, R18, R19, R20, R21, R22, R23, R24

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
S1 does not mark E3-S1 R9, E3-S1 AC7, or Epic 1 S5 as `PASS`.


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
The S1 record does not change E3-S1 R9, E3-S1 AC7, or Epic 1 S5 to `PASS`.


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
The S2 record does not change E3-S1 R9, E3-S1 AC7, or Epic 1 S5 to `PASS`.

## Constraints
- ISO C++20, the existing CMake layout, and the existing warning flags.
- `Price` stays `int64_t`. `Quantity` stays `uint64_t`. `OrderId` stays `uint64_t`. The seed stays `uint64_t`.
- The comparison runs on one caller thread.
- `OrderBook` stays the unchanged oracle.

## Out of Scope
- `rdtscp` benchmarks and `perf stat`.
- `Ring`.
- Epic 4 commands.
- Changing matching rules.
- A latency bound.

## Unresolved Ambiguities (if any)
- None for S1. S2 `--symbol` default `S`, seed type `uint64_t`, and 32 synthetic messages are `[Domain Best-Practice Default]` from the accepted prototype.
