# Epic: Zero-Allocation Pools, Intrusive Book, and Flat Ladder

## Epic ID / Topic
`limit_order_book_pools`

## Problem Statement & Vision
Epic 1 is the correctness oracle: a single-instrument C++20 limit order book whose matching rules are already specified. Epic 2 adds a second book that keeps those same matching, event, and query results, and that stores resting orders without heap allocation on the command path. The second book uses pre-allocated slab or object pools, 32-bit intrusive FIFO lists, a flat price ladder with a two-level occupancy bitset, and an open-addressing backward-shift id table. The existing `OrderBook` stays in the repository and stays unchanged.

## Target Actors & Consumers
- An in-process caller that constructs the second book with capacity limits, then submits the same add, cancel, and modify commands and reads the same queries.
- The GoogleTest suite, which compares the second book with the existing `OrderBook` and checks that add, cancel, and modify do not allocate after construction.

## Goals & Success Criteria
- For a command that is inside the configured capacity and price window, the second book returns the same events, sequence, and query results as the existing `OrderBook`.
- After construction, add, cancel, and modify perform no heap allocation.
- A command that would exceed the resting-order pool, the id table, or the accepted-id table is rejected, and the book is unchanged.
- An add or modify whose price is outside the configured price window is rejected, and the book is unchanged.
- The ladder is either direct-indexed or a ring, chosen when the book is constructed. Best-price lookup uses a two-level occupancy bitset and `std::countl_zero` or `std::countr_zero`.
- Tests stay on GoogleTest. The existing Debug build and the sanitizer build both remain. This epic sets no latency or throughput target.

## Scope
### In Scope
- A second book type beside the existing `OrderBook`. The existing book is the oracle and is not rewritten.
- The same public methods and event fields as the current book, plus constructor limits and the new reject reasons.
- Constructor inputs: maximum resting orders, maximum accepted ids, the price window, and the ladder kind, direct-indexed or ring.
- Pre-allocated slab or object pools. 32-bit intrusive FIFO lists. An open-addressing backward-shift id table.
- The same matching rules, time-in-force values, cancel, modify, rejects, events, sequences, and queries as the current book, except for the new capacity and price-window rejects.
- Accepted-id accounting for every accepted id, including a filled or cancelled order, up to the constructed accepted-id limit. An accepted id is still not reusable.
- Zero-allocation checks for add, cancel, and modify after construction.
- GoogleTest comparison against the existing book for the current story cases, when the command stays inside capacity and the price window.
- The existing warning flags, C++20, CMake, and sanitizer builds.

### Out of Scope
- Changing the existing `OrderBook` implementation or its approved S1–S5 contract.
- `Market` orders.
- ITCH, OUCH, FIX, networking, SPSC queues, and multithreading. Those stay Epic 3.
- Iceberg, stop, self-trade prevention, auctions, multiple instruments, and risk checks. Those stay Epic 4.
- Differential fuzzing, market replay, `rdtscp` benchmarks, and `perf`. Those stay Epic 5.
- A latency or throughput target.
- Growing a pool or a ladder after construction.

## Key Constraints & Assumptions
- The product text for this epic is the Epic 2 row in `requirements.md`, plus the decisions recorded in `pre-prototype/limit_order_book_pools_pre_prototype.md`.
- Epic 1 remains the oracle. Epic 2 does not replace it.
- The book is still single-threaded, synchronous, and in memory.
- `Price` stays `int64_t` ticks. `Quantity` stays `uint64_t`. `OrderId` stays a caller-supplied `uint64_t`.
- Construction may allocate. The command path after construction may not.
- The new reject-reason names are not chosen yet. `/specify` records the names.
- The second book's type name is not chosen yet. `/prototype` records the name.

## Story Index
- **S1:** Pre-allocated order pools
- **S2:** 32-bit intrusive FIFO lists
- **S3:** Flat ladder and occupancy bitset
- **S4:** Open-addressing id table
- **S5:** Zero-allocation checks against the oracle
