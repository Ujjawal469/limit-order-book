# Epic: Limit Order Book and Matching Engine

## Epic ID / Topic
`limit_order_book`

## Problem Statement & Vision
Build a deterministic, single-instrument Level-3 limit order book and matching engine in ISO C++20. Incoming orders match resting orders by strict price-time priority and always trade at the maker's price. The engine is the obviously correct reference for any later, faster book. This epic stops at that reference. It does not include memory pools, wire protocols, advanced order types, or benchmarks.

## Target Actors & Consumers
- An in-process caller that submits `Add`, `Cancel`, and `Modify` and reads the returned events.
- The GoogleTest suite, which is the first caller and checks the book after every command.

## Goals & Success Criteria
- The same command sequence always produces the same events and the same final book. Matching uses no clock and no randomness.
- After every command, if both sides have orders, the best bid is strictly below the best ask.
- Trades print at the resting order's price. A buy at 105 against a resting ask at 100 trades at 100.
- Tests cover the cases named in `requirements.md` and pass clean under AddressSanitizer and UndefinedBehaviorSanitizer.
- The project compiles as C++20 with `-Wall -Wextra -Wpedantic -Wshadow -Werror`.
- `check_invariants()` returns `true` when the five invariant checks hold, and tests assert that result after each step.
- The current Debug build stays free of sanitizers. A separate build compiles the same tests with AddressSanitizer and UndefinedBehaviorSanitizer together.

## Scope
### In Scope
- One instrument, one thread, in memory. No networking and no OS-specific calls.
- Integer ticks only. `Price` is `int64_t` and must be `> 0`. `Quantity` is `uint64_t` and must be `> 0`. No `float` or `double`.
- Caller-supplied `OrderId` (`uint64_t`). An id that has been accepted cannot be used again for the life of the book.
- `GTC`, `IOC`, `FOK`, and `PostOnly`.
- `Add`, `Cancel`, and `Modify`, with FIFO priority kept only when quantity falls at the same price.
- Each command returns its sequence number and an ordered `std::vector` of events.
- Read-only queries: best bid, best ask, spread, L2 depth, order lookup, and resting and level counts.
- `check_invariants()` for tests. It returns `true` only when all five checks in `requirements.md` hold, and `false` otherwise.
- Quantity accounting is kept for every accepted id, including an order that has filled or been cancelled, so that check can cover every accepted order. `find_order` still returns empty when the id is not resting, and it still omits cancelled quantity.
- CMake layout `include/`, `src/`, `tests/`, using GoogleTest. `std::map`, `std::list`, and `std::unordered_map` are acceptable.
- A separate sanitizer build of the same tests, with AddressSanitizer and UndefinedBehaviorSanitizer together. The existing Debug build stays without sanitizers.

### Out of Scope
- `Market` orders.
- Custom allocators, price ladders, occupancy bitsets, and open-addressing hash tables.
- ITCH, OUCH, FIX, or any other market-data or order-entry parser. Networking, SPSC queues, and multithreading.
- Iceberg, stop, self-trade prevention, auctions, multiple instruments, and risk checks.
- Performance benchmarking, differential fuzzing, and historical replay.
- Those later phases exist only in the study notes. They are not stories of this epic.

## Key Constraints & Assumptions
- The product contract is `requirements.md` in this repository. The study notes were read as background and do not add behaviour.
- A command's `new_qty` is the new remaining quantity, not a venue-style cumulative share total.
- NASDAQ OUCH replace always takes a new timestamp. This engine does not copy that. A same-price quantity decrease keeps FIFO place, as `requirements.md` says.
- Prices and quantities never use floating point. ITCH's integer price fields are the precedent; this book does not parse ITCH.
- `Modify` with `new_qty == 0` is a rejection, not a cancel.
- Standard STL containers are the data model for this reference. Average O(1) cancel lookup is required. A tighter latency target is not.

## Story Index
- **S1:** GTC price-time matching
- **S2:** IOC, FOK, and PostOnly
- **S3:** Cancel and Modify
- **S4:** Queries, events, and rejections
- **S5:** Build and sanitizer tests
