# Limit Order Book

A deterministic **Level-3 (market-by-order) limit order book and matching engine**, written in **ISO C++20**.

Incoming orders match resting orders by **price-time priority (FIFO)** and trade at the **maker's price**. Prices and quantities are integers. Each command returns a sequence number and an ordered list of events.

**Status:** the engine is implemented. The source layout and the command-line programs are described in [`src/README.md`](src/README.md).

## What is in the engine

| Piece | What it does |
|---|---|
| `OrderBook` | Reference matching engine: add, cancel, modify, queries, and `check_invariants()`. |
| `PooledOrderBook` | Pooled book with a price window, a `Direct` or `Ring` ladder, and an id table. Also iceberg orders, stops, self-trade prevention, auctions, and risk limits. |
| `InstrumentRouter` | One pooled book per instrument id. |
| ITCH path | Decoder, MoldUDP64 receiver, SPSC queue, and a core-pinned pipeline. |
| Replay and measurement | `replay`, `bench`, and `counters`. |

Matching rules that stay in force:

- A buy matches asks at or below its limit, lowest ask first. A sell matches bids at or above its limit, highest bid first. Within a price, the oldest order is first.
- A trade uses the resting order's price.
- `GTC` rests any remainder. `IOC` cancels any remainder. `FOK` fills completely or not at all. `PostOnly` rests only if it would not take liquidity.
- A same-price quantity decrease keeps FIFO place. A quantity increase or any price change loses place and can match immediately.
- `Modify` with `new_qty == 0` is a reject. An accepted `OrderId` is never reused.
- After every command the book is uncrossed: if both sides have orders, best bid is strictly below best ask.

## Layout

```
include/lob/   public headers
src/           engine, feed, replay, and measurement sources
tests/         GoogleTest cases
```

Build and test from the repository root:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DLOB_SANITIZE=OFF
cmake --build build
ctest --test-dir build --output-on-failure
```

The sanitizer build is `build-san/` with `-DLOB_SANITIZE=ON`. Both builds use `-Wall -Wextra -Wpedantic -Wshadow -Werror`. The suite has 49 ctest cases.

## Repository

| Path | What it is |
|---|---|
| [`src/README.md`](src/README.md) | Source files, command-line programs, and the build |
| [`requirements.md`](requirements.md) | Original engine requirements |
| [`project_memory_context.md`](project_memory_context.md) | Running SDLC summary |
| `specify/`, `plan/`, `verify/` | Approved specifications, plans, and verification records |
| `pre-prototype/`, `prototype/`, `implement/` | Stage instructions and accepted prototypes |
