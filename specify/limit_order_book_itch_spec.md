# Specification: E3-S1 ITCH Decoder

## Status
APPROVED

The user approved this specification. The approval message was "ok approve". R1–R16 and AC1–AC18 are the approved text. Requirement text was not changed when the status moved from `DRAFT` to `APPROVED`.

## Intent
Decode the ITCH messages named for Epic 3 S1 and apply each translated command to `PooledOrderBook`. The caller supplies a file path or a byte buffer and one symbol. A named message for that symbol becomes one existing add, cancel, or modify. The matcher runs under the existing book rules. A message for another symbol, or a standard ITCH type outside the named set, is skipped. A truncated message, an unknown type byte, or an invalid side is a decoder failure, is not applied, and leaves the book unchanged. Decoding then continues where the next boundary is known. `OrderBook` stays the unchanged oracle.

Accepted design: `prototype/limit_order_book_itch_prototype_v1.md`, merged in https://github.com/Ujjawal469/limit-order-book/pull/17 at `e4ef413`.

The user asked this specify run to lock the open S1 choices without a further question. Those locks are marked `[Domain Best-Practice Default]` where the accepted prototype left the choice open.

## Story Coverage
- **S1 (ITCH decoder):** R1, R2, R3, R4, R5, R6, R7, R8, R9, R10, R11, R12, R13, R14, R15, R16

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

## Constraints
- ISO C++20, the existing CMake layout, and the existing warning flags.
- Integer prices and quantities only.
- S1 reads a file or a buffer. Live UDP stays in S2.
- Tests use crafted binary messages. Historical ITCH replay stays in Epic 5.
- `OrderBook` and `PooledOrderBook` matching rules stay unchanged.

## Out of Scope
- MoldUDP64, live UDP multicast, the SPSC ring, and core pinning.
- SBE and FIX.
- Changing `OrderBook` or `PooledOrderBook` matching rules.
- Historical ITCH replay and benchmarks.
- S2 through S5 of this epic.

## Unresolved Ambiguities (if any)
- None that block this draft. The open prototype choices are locked above as `[Domain Best-Practice Default]` because this run was told not to stop for a question.
