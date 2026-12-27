# Specification: E3-S1 ITCH Decoder, E3-S2 MoldUDP64 Sequence and Gaps, and E3-S3 Lock-Free SPSC

## Status
APPROVED

The user approved this specification. The approval message was "ok approv". R1–R40 and AC1–AC43 are the approved text. R1–R28 and AC1–AC31 stay the previously approved text. Requirement text was not changed when the status moved from `DRAFT` to `APPROVED`.

## Intent
Decode the ITCH messages named for Epic 3 S1 and apply each translated command to `PooledOrderBook`. The caller supplies a file path or a byte buffer and one symbol. A named message for that symbol becomes one existing add, cancel, or modify. The matcher runs under the existing book rules. A message for another symbol, or a standard ITCH type outside the named set, is skipped. A truncated message, an unknown type byte, or an invalid side is a decoder failure, is not applied, and leaves the book unchanged. Decoding then continues where the next boundary is known. `OrderBook` stays the unchanged oracle.

Accepted design: `prototype/limit_order_book_itch_prototype_v1.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/17 at `e4ef413`.

The user asked this specify run to lock the open S1 choices without a further question. Those locks are marked `[Domain Best-Practice Default]` where the accepted prototype left the choice open.

Accepted S2 design: `prototype/limit_order_book_itch_prototype_v2.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/19 at `0f8b047`.

Accepted S3 design: `prototype/limit_order_book_itch_prototype_v3.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/20 at `a32f61b`.

S3 intent: a lock-free single-producer single-consumer ring hands one translated add, cancel, or modify from the producer to the consumer. The caller chooses a power-of-two capacity. A full queue makes the producer wait and drops nothing. Publication uses `release`. Observation uses `acquire`. S3 does not start the ingress thread or the matcher thread, does not pin a core, and does not apply the command to the book.

## Story Coverage
- **S1 (ITCH decoder):** R1, R2, R3, R4, R5, R6, R7, R8, R9, R10, R11, R12, R13, R14, R15, R16
- **S2 (MoldUDP64 sequence and gaps):** R17, R18, R19, R20, R21, R22, R23, R24, R25, R26, R27, R28
- **S3 (Lock-free SPSC):** R29, R30, R31, R32, R33, R34, R35, R36, R37, R38, R39, R40

## Requirements

### R1 - ItchDecoder owns one symbol and one book
`ItchDecoder` is constructed with a caller-owned `PooledOrderBook` and one symbol. The decoder does not create a second book. `OrderBook` is not modified. S1 is one caller thread. There is no socket, no SPSC queue, and no core pin.

### R2 - File path or byte buffer
The caller passes a file path or a byte buffer. A file is read as bytes and then decoded as a buffer. A missing or unreadable file returns one decoder failure with reason `IoError` and does not change the book. An empty buffer returns no message results and does not change the book.

### R3 - Type byte gives the message length
Each message starts with its type byte. The decoder uses the type to know the message length. Integer fields are big-endian. MoldUDP64 framing stays out of S1.

The locked lengths are:

| Type | Length |
|---|---|
| `S` | 12 |
| `R` | 39 |
| `H` | 25 |
| `Y` | 20 |
| `L` | 26 |
| `V` | 35 |
| `W` | 12 |
| `K` | 28 |
| `J` | 35 |
| `h` | 21 |
| `A` | 36 |
| `F` | 40 |
| `E` | 31 |
| `C` | 36 |
| `X` | 23 |
| `D` | 19 |
| `U` | 35 |
| `P` | 44 |
| `Q` | 40 |
| `B` | 19 |
| `I` | 50 |
| `N` | 20 |

`[Domain Best-Practice Default]` These lengths are the S1 layout locked by this specification so a skipped standard type can be advanced. The external ITCH PDF was not read in this stage.

### R4 - Named message fields
An `A` or `F` message yields order reference at offset 11, side at offset 19, shares at offset 20, stock at offset 24, and price at offset 32. `F` also carries a 4-byte attribution at offset 36, which the command does not use.
An `E` message yields order reference at offset 11 and executed shares at offset 19.
A `C` message yields order reference at offset 11, executed shares at offset 19, and execution price at offset 32. The execution price is not applied as a book price.
An `X` message yields order reference at offset 11 and cancelled shares at offset 19.
A `D` message yields order reference at offset 11.
A `U` message yields the original order reference at offset 11, the new order reference at offset 19, the new shares at offset 27, and the new price at offset 31.
Stock is 8 bytes. Side is one byte. Shares and price are 4-byte unsigned integers. An order reference is an 8-byte unsigned integer and becomes the book `OrderId`.

### R5 - Symbol filter
The configured symbol matches the stock field after trailing spaces are ignored. `[Domain Best-Practice Default]` A named message whose stock does not match is skipped, is not applied, consumes no book sequence, and is not a decoder failure.

### R6 - Skip a standard type outside the named set
A standard type in R3 that is not `A`, `F`, `E`, `C`, `X`, `D`, or `U` is skipped, is not applied, consumes no book sequence, and is not a decoder failure.

### R7 - Command mapping
`A` and `F` become add. The add is `GTC`. Side `B` is `Buy`. Side `S` is `Sell`. The ITCH integer price is the book tick. No scale conversion is applied.
`D` becomes cancel of that order reference.
`X` becomes modify of the remaining quantity down by the cancelled shares, or cancel if nothing remains.
`E` and `C` become modify of the remaining quantity down by the executed shares, or cancel if the order is fully executed.
`U` becomes modify of the original order reference to the new shares and the new price. `[Domain Best-Practice Default]` The book id stays the original order reference. The new order reference is decoded and does not replace the book id. Later messages address the original id.
If the shares removed are greater than or equal to the current remaining quantity, the translated command is cancel.
An add, or a crossing modify, then runs the matcher under the existing `PooledOrderBook` rules.

### R8 - One result per message
The decoder returns one result per message, in buffer order. A skipped message has status `Skipped`. A decoder failure has status `Failed` and one reason: `Truncated`, `UnknownType`, `InvalidSide`, or `IoError`. An applied message has status `Applied` and the book's `CommandResult`. A skip and a decoder failure consume no book sequence.

### R9 - Truncated, unknown type, and invalid side
If the remaining bytes are fewer than the type length, the result is `Failed` with `Truncated`. The message is not applied, and the book is unchanged. Decoding then stops for that buffer, because the next message boundary is unknown.
`[Domain Best-Practice Default]` A type byte that is not in the R3 table is `Failed` with `UnknownType`, because its length is unknown. The book is unchanged. Decoding then stops for that buffer.
A named add whose side is not `B` or `S` is `Failed` with `InvalidSide`. The book is unchanged. Decoding continues with the next message.
After `Truncated` or `UnknownType`, later bytes in the same buffer are not decoded. After any other decoder failure, decoding continues.

### R10 - Continue after a bad message
After a decoder failure other than `Truncated` and `UnknownType`, decoding continues with later messages in the same buffer. A later valid message is still applied.

### R11 - Book rejects keep the book reason
If a translated command is rejected by `PooledOrderBook`, the result is `Applied` and keeps the book's existing reject reason and sequence. That reject is not a decoder failure. The book stays unchanged by that reject. A zero share count or a non-positive price is left to the book checks.

### R12 - Sequence follows the book
A translated command uses the book's next sequence. The first translated command on a book whose next sequence is `1` returns sequence `1`. A skip or a decoder failure does not consume a sequence.

### R13 - Existing book rules stay
Translated commands use the existing `PooledOrderBook` add, cancel, and modify rules, including matching, `PriceOutsideWindow`, `CapacityExhausted`, and the other existing reject reasons. S1 does not change those rules. `OrderBook` is not modified.

### R14 - Worked trace book
The S1 trace uses `PooledOrderBook::create(4, 5, 90, 110, Direct)` and symbol `S`. The observable steps are AC14.

### R15 - OrderBook stays the oracle and is not fed
S1 does not send decoded commands to `OrderBook`. `OrderBook` sources stay unchanged.

### R16 - No later Epic 3 behavior
S1 does not parse MoldUDP64, receive UDP multicast, use an SPSC queue, pin a core, or start a second thread.

## Acceptance Criteria

### AC1 - Construction and empty input
Requirements: R1, R2
An `ItchDecoder` constructed with a `PooledOrderBook` and symbol `S` decodes an empty buffer to an empty result list. `total_resting_orders()` stays `0`. The next book command, if issued directly, still returns sequence `1`.

### AC2 - Missing file
Requirements: R2, R8
A path that does not name a readable file returns one result with status `Failed` and reason `IoError`. The book is unchanged.

### AC3 - Add A rests as GTC
Requirements: R3, R4, R7, R12, R13
On `create(4, 5, 90, 110, Direct)` and symbol `S`, an `A` for stock `S` padded with spaces, buy `B`, order reference `1`, shares `10`, price `100` returns status `Applied`. The book result is sequence `1` and one `Accepted` event with time in force `GTC`. `find_order(1)` shows remaining `10` at price `100`.

### AC4 - Add F uses the same command path
Requirements: R4, R7
An `F` for symbol `S`, sell `S`, order reference `2`, shares `8`, price `101` returns status `Applied`, sequence `2`, and rests the sell. The book stays uncrossed.

### AC5 - Other symbol is skipped
Requirements: R5, R8, R12
An `A` for another symbol returns status `Skipped`. The book is unchanged. The next applied command uses the sequence that was next before the skip.

### AC6 - Standard unnamed type is skipped
Requirements: R3, R6, R8
A complete `S` message of length 12 returns status `Skipped`. The book is unchanged.

### AC7 - Truncated message fails and stops
Requirements: R9, R10
A buffer that starts with type `A` and then has fewer than 35 more bytes returns status `Failed` and reason `Truncated`. The book is unchanged. A later complete message in that same buffer is not decoded.

### AC8 - Unknown type fails and stops
Requirements: R3, R9
A buffer whose next type byte is `Z` returns status `Failed` and reason `UnknownType`. The book is unchanged. Later bytes are not decoded.

### AC9 - Invalid side fails and continues
Requirements: R9, R10
An `A` for symbol `S` whose side byte is `X` returns status `Failed` and reason `InvalidSide`. The book is unchanged. A following valid `A` for symbol `S` is still applied.

### AC10 - Partial cancel modifies remaining quantity
Requirements: R7, R12, R13
After AC3, an `X` for order reference `1` and cancelled shares `4` returns status `Applied`. The book result is the next sequence and a modify that leaves remaining quantity `6` at price `100`. The order keeps its place.

### AC11 - Full execution cancels
Requirements: R7, R13
After AC10, an `E` for order reference `1` and executed shares `6` returns status `Applied` and cancels `#1`. `find_order(1)` is empty.

### AC12 - Replace modifies the original id
Requirements: R4, R7, R13
After AC4, a `U` whose original order reference is `2`, new order reference is `9`, new shares `8`, and new price `100` returns status `Applied` and modifies `#2`. `find_order(2)` is the resting or filled result of that modify. `find_order(9)` is empty unless `#9` was separately added.

### AC13 - Delete cancels
Requirements: R7, R13
A `D` for a resting order returns status `Applied` and cancels that order reference.

### AC14 - Worked trace
Requirements: R5, R6, R7, R9, R10, R11, R12, R13, R14
On `create(4, 5, 90, 110, Direct)` and symbol `S`, this buffer order holds:
1. `A`, symbol `S`, buy `#1` at `100` for `10`. Applied. Sequence `1`. Rests.
2. `A` for another symbol. Skipped. No sequence.
3. A complete `S` message. Skipped. No sequence.
4. A truncated `A`. Failed `Truncated`. Book unchanged. This case is checked on its own buffer, because R9 stops that buffer.
5. On a fresh book that has already applied step 1, an `F`, symbol `S`, sell `#2` at `101` for `8`. Applied. Sequence `2`. Rests.
6. `X`, `#1`, shares `4`. Applied. Sequence `3`. Remaining `6`. Place kept.
7. `E`, `#1`, executed shares `6`. Applied. Sequence `4`. `#1` is cancelled.
8. `U`, original `#2`, new shares `8`, new price `100`. Applied. Sequence `5`. The modify uses the existing crossing rules.
9. `D` of a remaining resting order. Applied. Cancel. Next book sequence.
10. A translated add whose price is outside `90` through `110`. Applied. Book reason `PriceOutsideWindow`. Book unchanged.
11. A translated command the book rejects keeps the book reject reason. That result is not a decoder failure.

### AC15 - Book reject is not a decoder failure
Requirements: R11, R13
A translated add with price `0` returns status `Applied` and book reason `InvalidPrice`. The book is unchanged. A translated add with shares `0` returns status `Applied` and book reason `InvalidQuantity`.

### AC16 - File input matches buffer input
Requirements: R2, R7
A file whose bytes are the AC3 message produces the same decoder status and the same book result as the same bytes passed as a buffer.

### AC17 - OrderBook is unchanged
Requirements: R15
The S1 decoder sources do not call `OrderBook`. `include/lob/order_book.hpp` and `src/order_book.cpp` stay unchanged by S1.

### AC18 - Later pipeline pieces stay out
Requirements: R16
S1 adds no MoldUDP64 parser, no UDP socket, no SPSC queue, and no thread pin.

### R17 - MoldUDP64 receiver owns the decoder handoff
`MoldUdp64Receiver` is constructed with a caller-owned `ItchDecoder`. The type name is a `[Domain Best-Practice Default]` because the accepted prototype named the receiver and left the C++ type name open. The receiver does not create a second book. S2 is one caller thread. There is no SPSC queue and no core pin.

### R18 - File path or packet buffer
The caller passes a file path or a byte buffer of one or more MoldUDP64 packets. A file is read as bytes and then decoded as a buffer. A missing or unreadable file returns one packet failure with reason `IoError` and does not change the book. An empty buffer returns no packet results and does not change the book.

### R19 - Live UDP multicast
The caller supplies the multicast group, the UDP port, and the local interface. Live receive uses POSIX UDP sockets: bind, join the multicast group, and receive datagrams. Each datagram is one packet and follows the same packet rules as a buffer packet.

### R20 - Packet layout
A packet starts with a 10-byte session, an 8-byte big-endian sequence, and a 2-byte big-endian message count. Each message then has a 2-byte big-endian length and that many ITCH bytes. The session is read and is not used to filter messages. A later packet whose session differs from the first accepted session is still applied by sequence. User choice. The ITCH message keeps the S1 type-length framing. Each ITCH message is passed to `ItchDecoder`.

### R21 - Expected sequence
The receiver starts with no expected sequence. The first accepted packet sets the expected sequence to that packet's sequence plus its message count. A later packet whose sequence equals the expected sequence is applied, and the expected sequence then advances by the message count. A packet with message count `0` carries no ITCH message. If its sequence is the expected sequence, the book stays unchanged and the expected sequence advances by `0`. User choice.

### R22 - Gap records and continues
A packet whose sequence is greater than the expected sequence records `Gap` and still applies that packet's messages. The expected sequence then advances from that packet. A gap does not consume a book sequence by itself.

### R23 - Duplicate and older sequences are skipped
A packet whose sequence equals an already accepted sequence, or whose sequence is older than the expected sequence, is skipped. Its messages are not applied again. The book is unchanged. The expected sequence does not move backward.

### R24 - Bad packet
A packet shorter than 20 bytes, a truncated message length, a message that runs past the packet, or trailing bytes after the counted messages is `BadPacket`. That packet is not applied, the book is unchanged, and the expected sequence does not advance. `IoError`, `Gap`, and `BadPacket` are packet results. S1 decoder reasons stay decoder reasons.

### R25 - Later message after a gap
After a recorded gap, a later message is still passed to `ItchDecoder`. If that message refers to an order that is not in the book, the existing book reject stays the book result. That book reject is not `Gap` and is not `BadPacket`.

### R26 - S1 decoder rules stay
S2 does not change the S1 mapping, symbol filter, skip rules, or decoder reasons. A decoder failure inside an accepted packet stays the S1 result for that message.

### R27 - OrderBook stays the oracle
The S2 sources do not call `OrderBook`. `include/lob/order_book.hpp` and `src/order_book.cpp` stay unchanged by S2.

### R28 - Later pipeline pieces stay out
S2 adds no SPSC queue, no second thread, and no core pin.

### AC19 - Empty packet buffer leaves the book
Requirements: R17, R18
An empty packet buffer returns no packet results. `total_resting_orders()` stays `0`. The next direct add returns sequence `1`.

### AC20 - Missing packet file is IoError
Requirements: R18, R24
A missing packet file returns one packet failure with reason `IoError`. The book is unchanged.

### AC21 - First packet applies its ITCH message
Requirements: R20, R21, R26
On `create(4, 5, 90, 110, Direct)` and symbol `S`, a packet with sequence `1` and count `1` holding an `A` for symbol `S`, buy `#1` at `100` for `10`, applies that add. The book sequence is `1`. The next expected MoldUDP64 sequence is `2`.

### AC22 - Gap records and still applies the later packet
Requirements: R22, R25
After AC21, a packet with sequence `3` and count `1` holding an `A` for symbol `S`, sell `#2` at `101` for `8`, records `Gap` and applies the sell. The book sequence is `2`. The next expected MoldUDP64 sequence is `4`.

### AC23 - Duplicate and older packets are skipped
Requirements: R23
After AC22, packet sequence `3` arrives again and is skipped. Packet sequence `1` arrives again and is skipped. The book is unchanged by both skips.

### AC24 - Short packet is BadPacket
Requirements: R24
A packet shorter than 20 bytes returns `BadPacket`. The book is unchanged. The expected sequence does not advance.

### AC25 - Missing order after a gap keeps the book reject
Requirements: R25, R26
After AC22, a `D` for an order reference that never arrived is still given to the decoder. The book reject stays the book result.

### AC26 - File packets match buffer packets
Requirements: R18, R21
A file whose bytes are the AC21 packet produces the same packet result and the same book result as the same bytes passed as a buffer.

### AC27 - Live datagram uses the packet rules
Requirements: R19, R20
After the caller supplies the group, the port, and the interface, one received datagram with the AC21 packet produces the same book result as that packet passed as a buffer.

### AC28 - OrderBook is unchanged by S2
Requirements: R27
The S2 sources do not call `OrderBook`. `include/lob/order_book.hpp` and `src/order_book.cpp` stay unchanged by S2.

### AC29 - SPSC and pinning stay out of S2
Requirements: R28
S2 adds no SPSC queue, no second thread, and no core pin.

### AC30 - Count zero leaves the book and the expected sequence
Requirements: R21
After AC21, a packet with sequence `2` and count `0` applies no ITCH message. The book is unchanged. The next expected MoldUDP64 sequence stays `2`.

### AC31 - A different session is still applied by sequence
Requirements: R20, R21
After AC21, a packet whose session differs from the first packet, and whose sequence is `2`, with count `1` and a valid `A` for symbol `S`, is applied by sequence. The session difference does not skip the packet and is not `BadPacket`.

### R29 - SpscQueue owns the ring
`SpscQueue` is constructed with a caller-chosen capacity. The type name is a `[Domain Best-Practice Default]` because the accepted prototype named `SpscQueue` and left the C++ type name open. The queue does not decode ITCH and does not call `PooledOrderBook`. S3 does not start the ingress thread or the matcher thread and does not pin a core. A test may use one producer and one consumer.

### R30 - Capacity is a power of two
The capacity must be a power of two and greater than zero. A capacity of `0`, or a capacity that is not a power of two, creates no queue. User choice.

### R31 - One translated command per slot
One slot carries one translated command. An add carries order id, side, price, quantity, and time in force `GTC`. A cancel carries the order id. A modify carries the order id, the new price, and the new quantity. User choice.

### R32 - Producer writes and consumer reads
Only the producer writes a slot and advances the producer index. Only the consumer reads a slot and advances the consumer index. The producer publishes a written slot with `release`. The consumer observes that slot with `acquire`. The index wraps with a mask of capacity minus one.

### R33 - Empty take
A new queue is empty. A take from an empty queue returns no command and leaves the queue empty.

### R34 - Offer and take keep the command
The producer offers one translated command. The consumer takes that same command. Commands leave in the order they were offered.

### R35 - Full queue waits
When the queue is full, the producer waits until the consumer frees a slot. The waiting command is not dropped and does not overwrite an unread slot. After the consumer takes one command, the waiting offer completes. User choice. This story sets no latency target for that wait.

### R36 - Worked trace capacity
The S3 trace uses capacity `4`. The observable steps are AC39.

### R37 - OrderBook stays the oracle
The S3 sources do not call `OrderBook`. `include/lob/order_book.hpp` and `src/order_book.cpp` stay unchanged by S3. `PooledOrderBook` matching rules stay unchanged.

### R38 - Later pipeline pieces stay out
S3 adds no core pin and does not start the ingress thread or the matcher thread. Those stay in S4.

### R39 - S1 and S2 rules stay
S3 does not change the ITCH mapping, the MoldUDP64 sequence rules, or the packet results.

### R40 - Queue reports empty and full
The queue reports whether it is empty and whether it is full. It does not return a dropped-message result, because a full queue waits.

### AC32 - New queue is empty
Requirements: R29, R33, R40
`SpscQueue` with capacity `4` is empty. A take returns no command. The queue stays empty.

### AC33 - Bad capacity creates no queue
Requirements: R30
Capacity `0` creates no queue. Capacity `3` creates no queue.

### AC34 - Add crosses the queue
Requirements: R31, R32, R34
The producer offers an add for buy `#1` at `100` for `10` with time in force `GTC`. The consumer takes that add. The order id, side, price, quantity, and time in force match. The queue is then empty.

### AC35 - Cancel crosses the queue
Requirements: R31, R34
The producer offers a cancel of `#1`. The consumer takes that cancel. The order id is `#1`.

### AC36 - Modify crosses the queue
Requirements: R31, R34
The producer offers a modify of `#1` to price `101` and quantity `8`. The consumer takes that modify. The order id, new price, and new quantity match.

### AC37 - Commands leave in offer order
Requirements: R34
The producer offers the AC34 add, then the AC35 cancel. The first take returns the add. The second take returns the cancel.

### AC38 - Full queue waits and drops nothing
Requirements: R35, R40
On capacity `4`, the producer offers adds for buy `#1`, `#2`, `#3`, and `#4`, each at `100` for `10` with time in force `GTC`. Those four offers fill the queue. The queue reports full. A fifth offer, an add for buy `#5` at `100` for `10` with time in force `GTC`, does not complete while the queue stays full. The consumer takes one command, and that take returns the add for `#1`. The waiting offer then completes. The queue then holds the adds for `#2`, `#3`, `#4`, and `#5`, in that order. No offered command is dropped.

### AC39 - Worked trace
Requirements: R33, R34, R35, R36
On capacity `4`:
1. A take from the empty queue returns no command.
2. The producer offers an add for buy `#1` at `100` for `10`. The consumer takes that add.
3. The producer offers a cancel of `#1`. The consumer takes that cancel.
4. The producer offers adds for buy `#1`, `#2`, `#3`, and `#4`, each at `100` for `10`. Those four offers fill the queue. A fifth offer, an add for buy `#5` at `100` for `10`, waits.
5. The consumer takes one command, and that take returns the add for `#1`. The waiting offer then completes.
6. Capacity `3` creates no queue.

### AC40 - OrderBook is unchanged by S3
Requirements: R37
The S3 sources do not call `OrderBook`. `include/lob/order_book.hpp` and `src/order_book.cpp` stay unchanged by S3.

### AC41 - Pipeline threads and pinning stay out of S3
Requirements: R38
S3 adds no core pin and does not start the ingress thread or the matcher thread.

### AC42 - Earlier decoder tests still pass
Requirements: R39
The S1 and S2 tests still pass after S3.

### AC43 - Full and empty reports
Requirements: R40
A new capacity `4` queue reports empty and not full. After the four AC38 offers it reports full and not empty. After one take it reports neither empty nor full. After the remaining commands are taken, including the fifth offer, the queue reports empty.

## Constraints
- ISO C++20, the existing CMake layout, and the existing warning flags.
- Integer prices and quantities only.
- S1 reads a file or a buffer. S2 also reads MoldUDP64 packets and live UDP multicast. S3 hands one translated command across a lock-free SPSC ring.
- Tests use crafted binary messages. Historical ITCH replay stays in Epic 5.
- `OrderBook` and `PooledOrderBook` matching rules stay unchanged.
- The external ITCH PDF was not read.

## Out of Scope
- Core pinning, and starting the ingress thread or the matcher thread.
- Applying a taken command to `PooledOrderBook`. That stays in S4.
- SBE and FIX.
- Changing `OrderBook` or `PooledOrderBook` matching rules.
- Changing the approved S1 requirements R1–R16 and AC1–AC18, or the approved S2 requirements R17–R28 and AC19–AC31.
- Historical ITCH replay and benchmarks.
- S4 and S5 of this epic.
- Dropping a command when the queue is full.
- A latency or throughput target.

## Unresolved Ambiguities (if any)
- None that block this draft. Capacity, the full-queue wait, and the slot payload are locked above from the user choices.
