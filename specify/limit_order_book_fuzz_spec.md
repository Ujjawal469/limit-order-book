# Specification: E5-S1 Differential Fuzzer

## Status
APPROVED

On 31 Dec 2026 the user approved this text with the message "ok approve continue".

## Intent
S1 compares `PooledOrderBook` with the Epic 1 `OrderBook` oracle on add, cancel, and modify. A seeded generator produces 32 sequences of 64 commands. After each command, the sequence number, the events, and the chosen query results must match. A disagreement prints the seed and the full command sequence, then fails. `OrderBook` stays unchanged.

Accepted S1 design: `prototype/limit_order_book_fuzz_prototype_v1.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/33 at `a60f5c0`.

## Story Coverage
- **S1 (Differential fuzzer):** R1, R2, R3, R4, R5, R6, R7, R8, R9, R10, R11, R12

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

## Constraints
- ISO C++20, the existing CMake layout, and the existing warning flags.
- `Price` stays `int64_t`. `Quantity` stays `uint64_t`. `OrderId` stays `uint64_t`. The seed stays `uint64_t`.
- The comparison runs on one caller thread.
- `OrderBook` stays the unchanged oracle.

## Out of Scope
- ITCH replay, `rdtscp` benchmarks, and `perf stat`.
- A command-line harness.
- `Ring`.
- Epic 4 commands.
- Changing matching rules.
- A latency bound.

## Unresolved Ambiguities (if any)
- None. The generator's internal method of staying inside capacity and the window is an implementation choice, as long as R5 and AC5 hold.
