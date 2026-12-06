# Limit Order Book

A deterministic, single-instrument **Level-3 (market-by-order) limit order book and matching engine**, specified for **ISO C++20**.

Incoming orders match resting orders by strict **price-time priority (FIFO)** and always trade at the **maker's price**. The engine is synchronous, single-threaded, and in-memory: no networking, threads, or OS-specific calls. Correctness and an obvious public API come first, so this book can later serve as a reference for faster implementations.

**Status:** requirements are written in [`requirements.md`](requirements.md). The C++ engine is not implemented yet.

## Behaviour

| Piece | Rule |
|---|---|
| Prices and quantities | Integer ticks only. `Price` is `int64_t` and must be `> 0`. `Quantity` is `uint64_t` and must be `> 0`. No `float` or `double`. |
| Priority | A buy matches asks at or below its limit, lowest ask first. A sell matches bids at or above its limit, highest bid first. Within a price, the oldest order is first. |
| Execution price | The resting order's price. A buy at 105 against an ask at 100 trades at 100. |
| Time in force | `GTC` rests any remainder. `IOC` cancels any remainder. `FOK` fills completely or not at all, and a failed FOK does not touch the book. `PostOnly` rests only if it would not take liquidity. |
| Commands | `Add`, `Cancel`, `Modify`. A same-price quantity decrease keeps FIFO place. A quantity increase or any price change loses place and can match immediately. |
| Events | `Accepted`, `Rejected`, `Trade`, `Cancelled`, `Modified`, in command order. Each command gets a monotonic sequence number. |
| Book | After every command the book is uncrossed: if both sides have orders, best bid is strictly below best ask. |

## Queries

Read-only views of the book:

- best bid and best ask (price, total quantity, order count)
- spread
- L2 depth for one side, best first
- lookup of a resting order by caller-supplied `OrderId`
- resting order count and bid/ask level counts

`check_invariants()` is part of the contract for tests: uncrossed book, positive remaining quantities, level totals that match their orders, quantity accounting (`filled + remaining + cancelled == initial`), and an `OrderId` index with no stale entries.

## Planned layout

```
include/     public headers
src/         matching engine
tests/       sanitizer-clean tests
```

Build with CMake and C++20. The intended warning bar is `-Wall -Wextra -Wpedantic -Wshadow -Werror`, and tests must pass under AddressSanitizer and UndefinedBehaviorSanitizer. The same command sequence must always produce the same events and the same final book.

## Out of scope

Custom allocators, specialised price ladders, market-data protocols, networking, multithreading, iceberg and stop orders, self-trade prevention, auctions, multiple instruments, risk checks, and performance benchmarking.

## Open points

These are still undecided. See [`requirements.md`](requirements.md) for the full list.

1. Whether to include a `Market` order type.
2. Whether `Modify` with `new_qty == 0` is a reject or a cancel.
3. Whether events are returned in a `std::vector` or delivered by callback.
4. Whether a closed `OrderId` can be reused.
5. Test framework: GoogleTest, Catch2, or plain asserts.

## Repository

| Path | What it is |
|---|---|
| [`requirements.md`](requirements.md) | Engine requirements, matching rules, events, and invariants |
| [`project_memory_context.md`](project_memory_context.md) | Running SDLC summary |
| `pre-prototype/`, `prototype/`, `specify/`, `plan/`, `implement/`, `verify/` | Stage instructions for the build process |
