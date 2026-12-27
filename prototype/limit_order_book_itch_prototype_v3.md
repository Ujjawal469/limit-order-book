# Prototype v3: E3-S3 Lock-Free SPSC

## Status
In review as pull request 20: https://github.com/Ujjawal469/limit-order-book/pull/20. This version covers **Epic 3 S3 only**. It does not replace Epic 1 prototype v1 through v5, Epic 2 prototype v1 through v6, or Epic 3 prototype v1 or v2. Prototype v2 for E3-S2 is accepted at `0f8b047`. E3-S1 verification stays `UNVERIFIED`.

## Epic Reference
`pre-prototype/limit_order_book_itch_epic.md`

## Story Coverage
- **S1:** already covered by prototype v1.
- **S2:** covered by prototype v2, still in review.
- **S3:** lock-free single-producer single-consumer ring, `acquire` and `release`, capacity, and the full-queue wait.
- **S4:** not in this version. The two pinned threads come later.
- **S5:** not in this version. The GoogleTest suite comes later.

## Decisions Used
- **D7:** One SPSC queue. The ring uses `acquire` and `release`. This epic sets no latency target.
- **D31 [P4]:** The caller chooses a capacity, and it must be a power of two. User choice.
- **D32 [P6]:** The producer waits until the consumer frees a slot. No message is dropped. User choice.
- **D33 [P7]:** One slot carries one translated add, cancel, or modify command for the matcher. User choice.
- **D34 [P7]:** `[Domain Best-Practice Default]` The public type is `SpscQueue`. The user chose the capacity, the full-queue wait, and the slot payload, and left the type name open.

## Diagrams
- [Architecture](mockup/limit_order_book_itch_arch_v3.svg) — P1, P5, P7
- [Handoff flow](mockup/limit_order_book_itch_flow_v3.svg) — P2, P6
- [Slot states](mockup/limit_order_book_itch_state_v3.svg) — P3
- [Ring layout](mockup/limit_order_book_itch_memory_v3.svg) — P4
- [Worked trace](mockup/limit_order_book_itch_trace_v3.svg) — P2, with the numbered steps below

## Gate Coverage

### P1 — Component boundaries
`SpscQueue` owns the ring. The producer is the only writer. The consumer is the only reader. S3 does not start the ingress thread or the matcher thread. Those threads stay in S4. The queue does not decode ITCH and does not call `PooledOrderBook`.

### P2 — Critical path
The producer writes one translated command into the next free slot and publishes that slot with `release`. The consumer reads the published slot with `acquire`, takes the command, and frees the slot. The matcher application of that command stays in S4.

### P3 — State lifecycle
A slot is free, then written, then published, then read, then free again. The queue is empty when the consumer has caught the producer. The queue is full when the producer would overwrite an unread slot. A full queue makes the producer wait. It does not drop the command.

### P4 — Memory layout
The ring has a caller-chosen power-of-two capacity. Each slot holds one translated command: add, cancel, or modify, with the fields that command needs. The producer index and the consumer index are separate. The index wraps with the power-of-two mask.

### P5 — Concurrency
Only the producer writes a slot and advances the producer index. Only the consumer reads a slot and advances the consumer index. Publication uses `release`. Observation uses `acquire`. S3 can be tested with one producer and one consumer. Core pinning stays in S4.

### P6 — Error paths
A capacity that is zero or not a power of two creates no queue. A full queue does not drop a command and does not overwrite an unread slot. The producer waits until a slot is free. There is no latency target for that wait.

### P7 — Interface
`SpscQueue` is constructed with the capacity. The producer offers one translated command. The consumer takes one translated command. The queue reports whether it is empty or full. It does not return a dropped-message result, because a full queue waits.

### P8 — Traceability
S3 is covered by the five diagrams and the trace. S1 and S2 stay on their own versions. S4 and S5 are named as later versions. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The queue capacity is `4`.

1. The consumer finds the queue empty and takes nothing.
2. The producer writes an add for buy `#1` at `100` for `10`. The consumer takes that add.
3. The producer writes a cancel of `#1`. The consumer takes that cancel.
4. The producer writes four commands and fills the queue. A fifth write waits.
5. The consumer takes one command. The waiting write then completes.
6. A capacity of `3` creates no queue, because `3` is not a power of two.

## Out of Scope for this version
- Starting the ingress thread or the matcher thread.
- Core pinning.
- MoldUDP64 receive and ITCH decode inside the queue.
- Changing `OrderBook` or `PooledOrderBook`.
- A latency or throughput target.
- Dropping a command when the queue is full.
