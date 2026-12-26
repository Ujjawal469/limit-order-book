# Prototype v1: E3-S1 ITCH Decoder

## Status
In review. Pull request: https://github.com/Ujjawal469/limit-order-book/pull/17. This version covers **Epic 3 S1 only**. It does not replace Epic 1 prototype v1 through v5, and it does not replace Epic 2 prototype v1 through v6.

## Epic Reference
`pre-prototype/limit_order_book_itch_epic.md`

## Story Coverage
- **S1:** ITCH decoder, command mapping, symbol filter, bad-message path, and the worked trace below.
- **S2:** not in this version. MoldUDP64 sequence and gaps, and live UDP multicast, come later.
- **S3:** not in this version. The lock-free SPSC ring comes later.
- **S4:** not in this version. The two pinned threads come later.
- **S5:** not in this version. The GoogleTest suite comes later.

## Decisions Used
- **D1:** Translate ITCH messages into the existing add, cancel, and modify commands and run the matcher.
- **D3:** Feed `PooledOrderBook`. `OrderBook` stays the unchanged oracle.
- **D4:** S1 reads a file or a buffer. Live UDP multicast stays in S2.
- **D9:** Report a bad message, do not apply it, and leave the book unchanged.
- **D14 [P2]:** `A` and `F` become add. `D` becomes cancel. `X` becomes modify of the remaining quantity down, or cancel if nothing remains. `U` becomes modify. `E` and `C` become modify of the remaining quantity down, or cancel if the order is fully executed. An add, or a crossing modify, then runs the matcher. User choice.
- **D15 [P7]:** Every translated add is `GTC`. User choice.
- **D16 [P6]:** The caller configures one symbol. A message for another symbol is skipped, is not applied, and is not a bad-message error. User choice.
- **D17 [P4]:** The ITCH integer price is the book tick. No scale conversion. User choice.
- **D18 [P2]:** Each message starts with its type byte. The decoder uses the type to know the message length. MoldUDP64 stays in S2. User choice.
- **D19 [P6]:** A type that is not `A`, `F`, `E`, `C`, `X`, `D`, or `U` is skipped. It is not applied, and it is not a bad-message error. User choice.
- **D20 [P6]:** After a bad message, decoding continues with later messages in the same buffer. User choice.
- **D21 [P7]:** A separate `ItchDecoder` holds a `PooledOrderBook` and accepts a file path or a byte buffer. User choice.
- **D22 [P4]:** The prototype names the fields each message must yield. Byte offsets are not locked here. `/specify` locks the offsets. User choice.
- **D23 [P6]:** A decode failure is a decoder result with its own reason. A book reject from a translated command still uses the existing book reasons. User choice.

## Diagrams
- [Architecture](mockup/limit_order_book_itch_arch_v1.svg) — P1, P5, P7
- [Decode flow](mockup/limit_order_book_itch_flow_v1.svg) — P2, P6
- [Message states](mockup/limit_order_book_itch_state_v1.svg) — P3
- [Field layout](mockup/limit_order_book_itch_memory_v1.svg) — P4
- [Worked trace](mockup/limit_order_book_itch_trace_v1.svg) — P2, with the numbered steps below

## Gate Coverage

### P1 — Component boundaries
The caller talks to `ItchDecoder`. The decoder owns the configured symbol and reads a file or a buffer. It holds the `PooledOrderBook` and calls that book's add, cancel, and modify. `OrderBook` stays beside the pipeline and is not modified. MoldUDP64, UDP multicast, the SPSC ring, and the second thread are later stories.

### P2 — Critical path
The decoder walks the buffer one message at a time. Each message starts with its type byte, and the type gives the length. A named message for the configured symbol yields its fields, becomes one add, cancel, or modify, and that command runs on `PooledOrderBook`. A translated add is `GTC`. The matcher runs under the existing book rules.

### P3 — State lifecycle
A message is unread, then either skipped, rejected as a decode failure, or translated into one book command. A skipped message and a decode failure leave the book unchanged. A translated command then follows the book's own accept, match, rest, cancel, or modify path. The decoder itself has no second book.

### P4 — Memory layout
S1 names the fields, not the byte offsets. An add yields type, order reference, side, shares, price, and symbol. A replace yields the original order reference, the new shares, and the new price. An execute or a partial cancel yields the order reference and the shares removed. A delete yields the order reference. The ITCH integer price is the book tick. Offsets stay for `/specify`.

### P5 — Concurrency
S1 is one caller thread. There is no socket, no SPSC queue, and no core pin. Each decoded command runs to completion on `PooledOrderBook` before the next message is read.

### P6 — Error paths
A truncated or otherwise undecodable message is a decoder result with its own reason. That message is not applied, and the book is unchanged. Decoding then continues. A message for another symbol, or a type outside the named set, is skipped and is not a decode failure. If the translated command is rejected by the book, the book keeps its existing reject reason and stays unchanged.

### P7 — Interface
`ItchDecoder` is constructed with a `PooledOrderBook` and one symbol. The caller passes a file path or a byte buffer. The decoder returns one result per message: skipped, a decode failure with a reason, or the book's command result. The reason names are not locked in this prototype. `/specify` names them.

### P8 — Traceability
S1 is covered by the five diagrams and the trace. S2 through S5 are named as later versions. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
The book is `PooledOrderBook::create(4, 5, 90, 110, Direct)`. The decoder is configured for symbol `S`. A translated command uses the book's next sequence. The first command is sequence `1`.

1. The buffer starts with an `A` for symbol `S`, buy, order reference `1`, price `100`, shares `10`. The decoder translates that to a `GTC` add. Sequence `1`. The buy rests.
2. An `A` for another symbol follows. The decoder skips it. The book is unchanged. No sequence is consumed.
3. A type that is not in the named set follows. The decoder skips it. The book is unchanged.
4. A truncated message follows. The decoder reports a decode failure. The book is unchanged. Decoding continues.
5. An `F` for symbol `S`, sell, order reference `2`, price `101`, shares `8` becomes a `GTC` add. Sequence `2`. The sell rests. The book stays uncrossed.
6. An `X` for order reference `1`, shares `4` becomes a modify of the remaining quantity down to `6` at the same price. Sequence `3`. The order keeps its place.
7. An `E` for order reference `1`, executed shares `6` leaves nothing remaining, so the decoder cancels `#1`. Sequence `4`.
8. A `U` for order reference `2`, new shares `8`, new price `100` becomes a modify. Sequence `5`. The new price crosses the book under the existing modify rules.
9. A `D` for a remaining resting order becomes cancel. The book's next sequence is used.
10. A translated add whose price is outside `90` through `110` is the book's `PriceOutsideWindow` reject. The book is unchanged.
11. A translated command that the book rejects keeps the book's existing reject reason. That reject is not a decode failure.

## Out of Scope for this version
- Changing `OrderBook` or `PooledOrderBook` matching rules.
- MoldUDP64, live UDP multicast, the SPSC ring, and core pinning.
- Byte offsets for the ITCH fields.
- Locking the decoder reason names.
- SBE and FIX.
- Historical ITCH replay and benchmarks.
