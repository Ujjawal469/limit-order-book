# Epic: Binary Market Data Protocol and Lock-Free SPSC Pipeline

## Epic ID / Topic
`limit_order_book_itch`

## Problem Statement & Vision
Epic 1 is the correctness oracle: a single-instrument C++20 limit order book whose matching rules are already specified. Epic 2 added `PooledOrderBook`, which keeps those matching results and does not allocate heap memory on the command path. Epic 3 adds the binary market-data path named in the Epic 3 row of `requirements.md`: a NASDAQ ITCH 5.0 decoder, MoldUDP64 sequence and gap tracking, lock-free SPSC ring buffers, and a core-pinned ingress-to-matcher pipeline. Decoded ITCH messages become the existing add, cancel, and modify commands, and the matcher runs on `PooledOrderBook`. `OrderBook` stays the unchanged oracle. Bytes come from a file or buffer, and from live UDP multicast.

## Target Actors & Consumers
- An in-process caller that supplies ITCH or MoldUDP64 bytes from a file or buffer, or receives live UDP multicast, and then reads the book.
- The ingress thread and the matcher thread, joined by one SPSC queue, each pinned to a caller-chosen core.
- The GoogleTest suite, which crafts binary messages, gap cases, and bad-message cases, and runs the existing sanitizer builds.

## Goals & Success Criteria
- A decoded ITCH message that can be translated is applied as an existing add, cancel, or modify on `PooledOrderBook`, and the matcher runs.
- A MoldUDP64 sequence gap is recorded, and later messages continue to be applied.
- A truncated, unknown, or otherwise undecodable MoldUDP64 packet or ITCH message is reported, is not applied, and leaves the book unchanged.
- Ingress and matcher run on two threads, joined by one lock-free SPSC ring that uses `acquire` and `release`. Each thread is pinned to a caller-chosen core.
- Tests stay on GoogleTest with crafted binary messages, gap cases, and the existing sanitizer builds. This epic sets no latency or throughput target. Historical ITCH replay stays in Epic 5.

## Scope
### In Scope
- A NASDAQ ITCH 5.0 binary decoder for the messages named in `requirements.md`: Add Order `A`/`F`, Order Executed `E`/`C`, Order Cancel `X`, Order Delete `D`, and Order Replace `U`.
- Translation of those messages into the existing add, cancel, and modify commands, then the matcher.
- `PooledOrderBook` as the book the pipeline feeds. `OrderBook` stays the unchanged oracle.
- File or buffer input, and live UDP multicast receive.
- MoldUDP64 sequence and gap tracking. A gap is recorded, and later messages continue.
- Lock-free SPSC ring buffers with `acquire` and `release`.
- Two threads: ingress and matcher, each pinned to a caller-chosen core.
- Bad-message handling: report the error, do not apply that message, and leave the book unchanged.
- GoogleTest, crafted binary messages, gap cases, and the existing Debug and sanitizer builds.

### Out of Scope
- Reconstructing the book from ITCH without running the matcher.
- SBE and FIX parsing. Those were not selected.
- Changing `OrderBook`, `PooledOrderBook` matching rules, or the approved Epic 1 and Epic 2 contracts.
- Iceberg, stop, self-trade prevention, auctions, multiple instruments, and risk checks. Those stay Epic 4.
- Differential fuzzing, historical ITCH replay, `rdtscp` benchmarks, and `perf`. Those stay Epic 5.
- A latency or throughput target.
- More than two threads.

## Key Constraints & Assumptions
- The product text for this epic is the Epic 3 row in `requirements.md`, the Epic 1 exclusions that name ITCH 5.0, UDP multicast, SPSC lock-free queues, and thread pinning as Epic 3, the ITCH message names in the sources section, and the decisions recorded in `pre-prototype/limit_order_book_itch_pre_prototype.md`.
- The external ITCH PDF was not read. Field layouts, price scale, and symbol filtering are not taken from that file.
- `Price` stays `int64_t` ticks. `Quantity` stays `uint64_t`. `OrderId` stays `uint64_t`.
- Epic 1 forbade networking, threads, and OS-specific calls. This epic's UDP multicast, two threads, and core pinning require those calls. The exact APIs are not chosen yet.
- The exact mapping from each ITCH message type onto add, cancel, or modify is not chosen yet. `/prototype` or `/specify` records it.
- Pull request 16 for the Epic 2 pools code merged to `main` at `91692fc`. This pre-prototype does not change that merge.
- Epic 1 verification is now `PASS`. Starting Epic 3 did not itself verify those leftover criteria.

## Story Index
- **S1:** ITCH decoder
- **S2:** MoldUDP64 sequence and gaps
- **S3:** Lock-free SPSC
- **S4:** Core-pinned pipeline
- **S5:** Tests
