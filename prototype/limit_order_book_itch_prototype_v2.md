# Prototype v2: E3-S2 MoldUDP64 Sequence and Gaps

## Status
In review. Pull request: https://github.com/Ujjawal469/limit-order-book/pull/19. This version covers **Epic 3 S2 only**. It does not replace Epic 1 prototype v1 through v5, Epic 2 prototype v1 through v6, or Epic 3 prototype v1. Prototype v1 for E3-S1 is accepted at `e4ef413`. E3-S1 verification stays `UNVERIFIED`.

## Epic Reference
`pre-prototype/limit_order_book_itch_epic.md`

## Story Coverage
- **S1:** already covered by prototype v1. This version reuses `ItchDecoder`.
- **S2:** MoldUDP64 sequence, gaps, bad packets, file or buffer input, and live UDP multicast.
- **S3:** not in this version. The lock-free SPSC ring comes later.
- **S4:** not in this version. The two pinned threads come later.
- **S5:** not in this version. The GoogleTest suite comes later.

## Decisions Used
- **D4:** File or buffer input and live UDP multicast are both in this story.
- **D8:** Record a sequence gap and continue applying later messages.
- **D9:** Report a bad packet, do not apply it, and leave the book unchanged.
- **D18:** S1 still frames each ITCH message by its type byte. This story unwraps the MoldUDP64 packet first.
- **D24 [P7]:** A separate MoldUDP64 type unwraps packets and passes each ITCH message to the existing `ItchDecoder`. User choice.
- **D25 [P4]:** A packet starts with a 10-byte session, an 8-byte sequence, and a 2-byte message count, then that many length-prefixed messages. Integers are big-endian. User choice.
- **D26 [P7]:** The caller supplies the multicast group, the UDP port, and the local interface. User choice.
- **D27 [P6]:** Skip a duplicate sequence and skip an older sequence. Do not apply those messages again. User choice.
- **D28 [P6]:** After a recorded gap, apply a later message. If the order is missing, the existing book reject stays the book result. User choice.
- **D29 [P6]:** `Gap` is a recorded sequence gap. `BadPacket` is a truncated or undecodable packet. User choice.
- **D30 [P5]:** Live multicast uses POSIX UDP sockets: bind, join the multicast group, and receive datagrams. User choice.

## Diagrams
- [Architecture](mockup/limit_order_book_itch_arch_v2.svg) — P1, P5, P7
- [Packet flow](mockup/limit_order_book_itch_flow_v2.svg) — P2, P6
- [Sequence states](mockup/limit_order_book_itch_state_v2.svg) — P3
- [Packet layout](mockup/limit_order_book_itch_memory_v2.svg) — P4
- [Worked trace](mockup/limit_order_book_itch_trace_v2.svg) — P2, with the numbered steps below

## Gate Coverage

### P1 — Component boundaries
The caller talks to the MoldUDP64 receiver. The receiver owns the expected sequence. It reads a file or a buffer of packets, or it receives one UDP datagram. It passes each ITCH message to `ItchDecoder`. The decoder still owns the symbol and calls `PooledOrderBook`. `OrderBook` stays beside the pipeline and is not modified. The SPSC ring and the second thread stay in later stories.

### P2 — Critical path
The receiver reads one packet. It checks the header and the message count. If the sequence is the next expected sequence, it walks each length-prefixed ITCH message and gives that message to `ItchDecoder`. The decoder applies the S1 rules. After the packet, the expected sequence advances by the message count.

### P3 — State lifecycle
The receiver starts with no expected sequence. The first accepted packet sets the expected sequence to that packet's sequence plus its message count. A later packet is expected, a gap, a duplicate, an older sequence, or a bad packet. A gap is recorded, and the later messages are still applied. A duplicate or an older sequence is skipped. A bad packet leaves the book unchanged.

### P4 — Memory layout
Bytes 0 through 9 are the session. Bytes 10 through 17 are the sequence. Bytes 18 and 19 are the message count. Each message then has a 2-byte length and that many ITCH bytes. All of those integers are big-endian. The ITCH message itself keeps the S1 type-length framing.

### P5 — Concurrency
S2 is one caller thread. Live receive uses one POSIX UDP socket. There is no SPSC queue and no core pin. Each accepted ITCH message runs to completion on `PooledOrderBook` before the next message is read.

### P6 — Error paths
A truncated header, a truncated message length, or a message that runs past the packet is `BadPacket`. That packet is not applied, and the book is unchanged. A sequence greater than the expected sequence records `Gap` and then applies the later messages. A duplicate or an older sequence is skipped. After a gap, a later message whose order is missing still goes to the book, and the book keeps its existing reject.

### P7 — Interface
The receiver is constructed with an `ItchDecoder`. The caller passes a file path or a packet buffer, or supplies the multicast group, the UDP port, and the local interface. The receiver returns the gap and bad-packet results together with the decoder results for the messages it applied.

### P8 — Traceability
S2 is covered by the five diagrams and the trace. S1 stays on prototype v1. S3 through S5 are named as later versions. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The book is `PooledOrderBook::create(4, 5, 90, 110, Direct)`. The decoder is configured for symbol `S`. The first accepted packet may start at any sequence. This trace starts at sequence `1`.

1. Packet sequence `1`, count `1`, holds an `A` for symbol `S`, buy, order reference `1`, price `100`, shares `10`. The decoder applies a `GTC` add. The next expected sequence is `2`.
2. Packet sequence `3`, count `1`, holds an `A` for symbol `S`, sell, order reference `2`, price `101`, shares `8`. Sequence `2` is missing, so the receiver records `Gap` and still applies the sell. The next expected sequence is `4`.
3. Packet sequence `3` arrives again. The receiver skips it. The book is unchanged.
4. Packet sequence `1` arrives again. The receiver skips that older sequence. The book is unchanged.
5. A packet whose header is shorter than 20 bytes is `BadPacket`. The book is unchanged.
6. After the gap, a `D` for an order reference that never arrived is still given to the decoder. The book reject stays the book result.
7. A live datagram uses the same packet rules after the caller has supplied the group, the port, and the interface.

## Out of Scope for this version
- Changing `OrderBook` or `PooledOrderBook` matching rules.
- Changing the S1 ITCH mapping, symbol filter, or decoder reasons.
- The SPSC ring and core pinning.
- SBE and FIX.
- Historical ITCH replay and benchmarks.
