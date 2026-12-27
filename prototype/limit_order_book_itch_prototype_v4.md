# Prototype v4: E3-S4 Core-Pinned Pipeline

## Status
In review. Pull request 23 is https://github.com/Ujjawal469/limit-order-book/pull/23. This version covers **Epic 3 S4 only**. It does not replace Epic 1 prototype v1 through v5, Epic 2 prototype v1 through v6, or Epic 3 prototype v1 through v3. Prototype v3 for E3-S3 is accepted at `a32f61b`. E3-S1 verification stays `UNVERIFIED`.

## Epic Reference
`pre-prototype/limit_order_book_itch_epic.md`

## Story Coverage
- **S1:** already covered by prototype v1. This version reuses the ITCH mapping.
- **S2:** already covered by prototype v2. This version reuses MoldUDP64 sequence, gap, and packet rules.
- **S3:** already covered by prototype v3. This version reuses `SpscQueue`.
- **S4:** two pinned threads, one SPSC queue, ingress decode, and matcher apply.
- **S5:** not in this version. The GoogleTest suite comes later.

## Decisions Used
- **D4:** File or buffer input and live UDP multicast are both in the pipeline.
- **D7:** Two threads, ingress and matcher, joined by one SPSC queue. Each thread is pinned to a caller-chosen core.
- **D8:** Record a sequence gap and continue applying later messages.
- **D9:** Report a bad message, do not apply it, and leave the book unchanged.
- **D35 [P7]:** `[Domain Best-Practice Default]` The public type is `ItchPipeline`. The caller supplies the book, the symbol, the queue capacity, the ingress core, and the matcher core. The user left the type name open.
- **D36 [P5]:** `[Domain Best-Practice Default]` Core pinning uses `pthread_setaffinity_np`. S2 already chose POSIX sockets, and the pinning API was left open.
- **D37 [P2]:** `[Domain Best-Practice Default]` The ingress thread reads bytes, applies the MoldUDP64 sequence and gap rules, and translates a named ITCH message. It does not call `add`, `cancel`, or `modify`. The matcher thread is the only book writer.
- **D38 [P4]:** `[Domain Best-Practice Default]` `A` and `F` become add. `D` becomes cancel. `U` becomes modify. `E`, `C`, and `X` cross the queue as a reduce of the named shares. The matcher looks up the resting order and applies modify of the remaining quantity down, or cancel if nothing remains. That lookup stays on the matcher thread because only that thread owns the book.
- **D39 [P6]:** `[Domain Best-Practice Default]` `start` launches exactly two threads. `stop` ends input, lets the matcher drain the queue, and joins both threads. A capacity that is not a positive power of two, or a core that cannot be pinned, starts no pipeline.
- **D40 [P7]:** `[Domain Best-Practice Default]` The caller selects one input: a packet buffer, a packet file, or live UDP after `bind_multicast`. Live receive keeps the S2 group, port, and interface.

## Diagrams
- [Architecture](mockup/limit_order_book_itch_arch_v4.svg) — P1, P5, P7
- [Pipeline flow](mockup/limit_order_book_itch_flow_v4.svg) — P2, P6
- [Pipeline states](mockup/limit_order_book_itch_state_v4.svg) — P3
- [Thread and queue layout](mockup/limit_order_book_itch_memory_v4.svg) — P4
- [Worked trace](mockup/limit_order_book_itch_trace_v4.svg) — P2, with the numbered steps below

## Gate Coverage

### P1 — Component boundaries
`ItchPipeline` owns the two threads and the queue. The ingress thread owns receive, MoldUDP64 sequence tracking, and ITCH translation. The matcher thread owns `PooledOrderBook` writes. `SpscQueue` stays the handoff. `OrderBook` is not called. S1 and S2 caller-thread APIs stay available and unchanged in their own rules.

### P2 — Critical path
The caller starts the pipeline. Ingress reads one input, applies the packet rules, translates each named message, and offers the command. The matcher takes the command and applies it to `PooledOrderBook`. The caller stops the pipeline and then reads the book.

### P3 — State lifecycle
The pipeline is idle, then running, then stopping, then joined. Ingress is reading, translating, or waiting on a full queue. The matcher is waiting for a command, applying a command, or draining after stop. A joined pipeline starts no third thread.

### P4 — Memory layout
The queue keeps the S3 power-of-two ring. A slot carries one add, cancel, modify, or reduce. The book stays on the matcher side of the queue. Each thread has one caller-chosen core id.

### P5 — Concurrency
Exactly two threads run. Ingress is the only queue producer. The matcher is the only queue consumer. Publication uses `release`. Observation uses `acquire`. Ingress pins to the ingress core. The matcher pins to the matcher core. The caller thread does not apply pipeline commands.

### P6 — Error paths
A gap is recorded and later messages continue. A bad packet or a bad ITCH message is reported, is not offered as a book command, and leaves the book unchanged. A full queue makes ingress wait and drops nothing. A failed pin or a bad capacity starts no pipeline. `stop` does not leave a thread running.

### P7 — Interface
`ItchPipeline` is constructed with the book, the symbol, the capacity, and the two cores. The caller chooses buffer, file, or live UDP. `start` runs the two threads. `stop` joins them. The book can be read after `stop`. Gap and bad-message results stay observable.

### P8 — Traceability
S4 is covered by the five diagrams and the trace. S1, S2, and S3 stay on their own versions. S5 is named as the later version. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The book is `create(4, 5, 90, 110, Direct)`. The symbol is `S`. The queue capacity is `4`. The ingress core is `0`. The matcher core is `1`.

1. `start` pins the ingress thread to core `0` and the matcher thread to core `1`. Exactly two threads run.
2. A packet at sequence `1` carries `A` for buy `#1`, shares `10`, price `100`. After `stop`, `#1` rests with remaining `10`.
3. A later packet at sequence `3` records a gap and still applies its `A` for `#2`.
4. A short packet is `BadPacket` and leaves the book unchanged.
5. `stop` joins both threads. `OrderBook` is not called.

## Out of Scope for this version
- The S5 GoogleTest suite and the sanitizer re-run.
- More than two threads.
- Changing `OrderBook` or `PooledOrderBook` matching rules.
- A latency or throughput target.
- Historical ITCH replay.
- Marking E3-S1 verification `PASS`.
