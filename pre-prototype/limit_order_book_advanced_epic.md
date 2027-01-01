# Epic: Advanced Order Types, Call Auctions, and Risk Controls

## Epic ID / Topic
`limit_order_book_advanced`

## Problem Statement & Vision
Epic 1 is the correctness oracle for price-time matching of `GTC`, `IOC`, `FOK`, and `PostOnly` orders. Epic 2 added `PooledOrderBook`. Epic 3 added the ITCH, MoldUDP64, SPSC, and core-pinned pipeline that feeds that book. Epic 4 adds the capabilities named in the Epic 4 row of `requirements.md`: iceberg or reserve orders, stop and stop-limit orders, self-trade prevention, opening and closing auction uncrossing, multi-instrument routing, and pre-trade risk limits. Those commands run on `PooledOrderBook`. `OrderBook` stays unchanged. Epic 4 commands stay synchronous on the caller thread.

## Target Actors & Consumers
- An in-process caller that submits iceberg, stop, stop-limit, auction, routing, and risk-limited commands to `PooledOrderBook`, or to one book per instrument through a router.
- The GoogleTest suite, which uses crafted cases and runs the existing Debug and sanitizer builds.

## Goals & Success Criteria
- An iceberg rests only its display quantity. When that display slice is fully filled, the next slice is replenished from the reserve and joins the tail of the price level.
- A stop or stop-limit waits off the book until a trade prints at or through the stop price. A stop-limit then enters as a limit order at its limit price. A stop then matches at any available price and does not rest.
- When an incoming order would trade with a resting order from the same participant, the resting order is cancelled and the incoming order continues.
- The caller starts an opening or closing auction and later asks for the uncross. The uncross price maximizes executable quantity. A tie uses the price closest to the reference price, then the higher price.
- Each instrument has its own book. A router sends each command to that instrument's book. Books do not match across instruments.
- A caller-set maximum order quantity, maximum notional, or price collar rejects a breaching order and leaves the book unchanged.
- Tests stay on GoogleTest with crafted cases and the existing Debug and sanitizer builds. This epic sets no latency or throughput target.

## Scope
### In Scope
- Iceberg or reserve orders on `PooledOrderBook`, with display replenishment at the tail.
- Stop and stop-limit orders, triggered by a trade at or through the stop price.
- Self-trade prevention that cancels the resting order of the same participant and lets the incoming order continue. Each such order carries a caller-supplied participant id.
- Opening and closing auction uncrossing at the price that maximizes executable quantity.
- Multi-instrument routing with one book per instrument.
- Pre-trade risk limits: maximum order quantity, maximum notional, and a price collar.
- New methods on `PooledOrderBook`, each returning the existing ordered event list. Exact method names wait for `/prototype`.
- Synchronous caller-thread commands. The Epic 3 pipeline keeps its current add, cancel, and modify commands.
- GoogleTest, crafted cases, and the existing Debug and sanitizer builds.

### Out of Scope
- Changing `OrderBook`. It stays the unchanged oracle for the existing add, cancel, and modify commands.
- Extending `OrderBook` so it can serve as an oracle for the new Epic 4 types.
- Carrying the new Epic 4 commands on the Epic 3 two-thread pipeline.
- Differential fuzzing, historical ITCH replay, `rdtscp` benchmarks, and `perf`. Those stay Epic 5.
- A latency or throughput target.
- Matching one instrument against another instrument.

## Key Constraints & Assumptions
- The product text for this epic is the Epic 4 row in `requirements.md`, the Epic 1 exclusions that name iceberg, stop, self-trade prevention, auctions, multiple instruments, and risk checks as later work, and the decisions recorded in `pre-prototype/limit_order_book_advanced_pre_prototype.md`.
- `Price` stays `int64_t` ticks. `Quantity` stays `uint64_t`. `OrderId` stays `uint64_t`.
- `OrderBook` has no iceberg, stop, auction, routing, or risk commands, so Epic 4 tests check the new rules directly.
- Epic 3 and Epic 1 were later verified separately and are now `PASS`. Starting Epic 4 did not itself change those records.
- The worktree `requirements.md` still holds the original 171-line contract. The Epic 4 row is in the open-folder `requirements.md` roadmap. This pre-prototype does not edit either copy.

## Story Index
- **S1:** Iceberg and reserve
- **S2:** Stop and stop-limit
- **S3:** Self-trade prevention
- **S4:** Opening and closing auction uncrossing
- **S5:** Multi-instrument routing
- **S6:** Pre-trade risk limits
- **S7:** Tests
