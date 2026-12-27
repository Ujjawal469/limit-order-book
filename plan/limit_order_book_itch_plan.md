# Implementation Plan: E3-S1 ITCH Decoder, E3-S2 MoldUDP64 Sequence and Gaps, E3-S3 Lock-Free SPSC, E3-S4 Core-Pinned Pipeline, and E3-S5 Tests

## Scope
- Specification: `specify/limit_order_book_itch_spec.md` (`APPROVED`)
- Sub-Tasks: `specify/limit_order_book_itch_subtasks.md`
- On 27 Dec 2026 the user asked for all E3-S2 planning, implementation, and verification. This update plans ST4, ST5, and ST6. R1–R16 stay the S1 plan. S2 is R17–R28 and AC19–AC31.
- ST1 is planned and implemented: R1, R2, R3, R5, R6, R8, R9, R10, R16, and AC1, AC2, AC5, AC6, AC7, AC8, AC9, and AC18. Those sections stay.
- `/verify` ST1 on 26 Dec 2026 is `UNVERIFIED`. R9 and AC7 are UNVERIFIED. No executed check failed.
- This update plans **ST2**: R4, R7, R11, R12, R13, R14, and AC3, AC4, AC10, AC11, AC12, AC13, AC14, and AC15.
- The user chose that ST1 also applies a valid named message, so R8 can return `Applied` with the book `CommandResult`. ST2 still owns the full mapping acceptance cases AC3, AC4, AC10, AC11, AC12, AC13, AC14, and AC15.
- ST2 is planned and implemented. This update also plans **ST3**: R2, R14, R15, and AC14, AC16, and AC17.
- `ItchDecoder` is a new type. It is constructed with a caller-owned `PooledOrderBook` and one symbol. It does not create a second book.
- The decoder reads a file path or a byte buffer. A file is read as bytes and then decoded as a buffer.
- Each message starts with its type byte. The type gives the length from the approved R3 table. Integer fields are big-endian.
- A named message for the configured symbol is translated with the approved R7 mapping and applied to `PooledOrderBook`. A book reject stays `Applied` and keeps the book reason.
- Another symbol is `Skipped`. A standard type outside `A`, `F`, `E`, `C`, `X`, `D`, and `U` is `Skipped`. A skip consumes no book sequence.
- `A` and `F` carry the stock field. `E`, `C`, `X`, `D`, and `U` have no stock field, so the symbol filter does not skip them.
- A missing or unreadable file is one `Failed` result with `IoError`. A truncated message is `Failed` with `Truncated` and stops that buffer. A type byte outside the R3 table is `Failed` with `UnknownType` and stops that buffer. An `A` or `F` whose side is not `B` or `S` is `Failed` with `InvalidSide`, and decoding continues.
- AC9's following valid `A` is applied in ST1.
- `OrderBook` and `PooledOrderBook` sources stay unchanged.
- S1 adds no MoldUDP64 parser, no UDP socket, no SPSC queue, and no thread pin.
- The ST1 test is `tests/e3_st1_frame.cpp`, ctest `e3_st1`.
- Compile in the open project folder. Do not create a `build/` directory in the session worktree. Patch each `CMakeLists.txt` in place. Do not copy the session `CMakeLists.txt` over the open-folder file.

## R1 - ItchDecoder owns one symbol and one book (Sub-Task: ST1)

### Files
- `include/lob/itch_decoder.hpp`
- `src/itch_decoder.cpp`
- `tests/e3_st1_frame.cpp`
- `CMakeLists.txt`

### Changes
- Add `ItchDecoder`. The constructor takes a `PooledOrderBook` reference and one symbol string. The decoder stores that symbol and uses the caller's book. It does not construct another book.
- Decoding runs on the caller thread. The decoder starts no thread and pins no core.
- `OrderBook` is not included by the decoder sources.

### Tests
- `tests/e3_st1_frame.cpp` constructs `ItchDecoder` with a `PooledOrderBook` from `create(4, 5, 90, 110, Direct)` and symbol `S`.

### Verification
- `./build/e3_st1_frame`
- Inspect `include/lob/itch_decoder.hpp` and `src/itch_decoder.cpp` for one book reference, one symbol, and no thread or socket.

## R2 - File path or byte buffer (Sub-Task: ST1)

### Files
- `include/lob/itch_decoder.hpp`
- `src/itch_decoder.cpp`
- `tests/e3_st1_frame.cpp`

### Changes
- The decoder accepts a file path or a byte buffer and returns one result list.
- A file is opened as bytes. Those bytes are decoded with the same buffer path.
- A missing or unreadable file returns one result with status `Failed` and reason `IoError`. The book is unchanged.
- An empty buffer returns an empty result list and does not change the book.
- ST1 does not yet compare a file result with a buffer result of the same bytes. That equality is AC16 in ST3.

### Tests
- Empty buffer: empty result list, `total_resting_orders()` stays `0`, and a later direct book command still returns sequence `1`.
- A path that does not name a readable file: one `Failed` result with `IoError`, and the book unchanged.

### Verification
- `./build/e3_st1_frame`

## R3 - Type byte gives the message length (Sub-Task: ST1)

### Files
- `include/lob/itch_decoder.hpp`
- `src/itch_decoder.cpp`
- `tests/e3_st1_frame.cpp`

### Changes
- Read the type byte, look up the approved length, and advance by that length when the remaining bytes are enough.
- Use the approved lengths: `S` 12, `R` 39, `H` 25, `Y` 20, `L` 26, `V` 35, `W` 12, `K` 28, `J` 35, `h` 21, `A` 36, `F` 40, `E` 31, `C` 36, `X` 23, `D` 19, `U` 35, `P` 44, `Q` 40, `B` 19, `I` 50, `N` 20.
- Read multi-byte integers as big-endian.
- Do not parse MoldUDP64.

### Tests
- A complete `S` message of length 12 is one result and does not consume the following bytes as part of that message.
- A buffer that starts with `A` and then has fewer than 35 more bytes is `Truncated`.

### Verification
- `./build/e3_st1_frame`

## R5 - Symbol filter (Sub-Task: ST1)

### Files
- `src/itch_decoder.cpp`
- `tests/e3_st1_frame.cpp`

### Changes
- For `A` and `F`, read the 8-byte stock field at offset 24.
- The configured symbol matches that field after trailing spaces are ignored on both sides.
- An `A` or `F` whose stock does not match is `Skipped`, is not applied, consumes no book sequence, and is not a decoder failure.
- `E`, `C`, `X`, `D`, and `U` have no stock field. They are not skipped by the symbol filter.

### Tests
- An `A` for another symbol returns `Skipped`. The book is unchanged. A later direct book command uses the sequence that was next before the skip.

### Verification
- `./build/e3_st1_frame`

## R6 - Skip a standard type outside the named set (Sub-Task: ST1)

### Files
- `src/itch_decoder.cpp`
- `tests/e3_st1_frame.cpp`

### Changes
- A type in the R3 table that is not `A`, `F`, `E`, `C`, `X`, `D`, or `U` is `Skipped`, is not applied, consumes no book sequence, and is not a decoder failure.
- Advance by the table length so the next message starts at the next type byte.

### Tests
- A complete `S` message of length 12 returns `Skipped`. The book is unchanged.

### Verification
- `./build/e3_st1_frame`

## R8 - One result per message (Sub-Task: ST1)

### Files
- `include/lob/itch_decoder.hpp`
- `src/itch_decoder.cpp`
- `tests/e3_st1_frame.cpp`

### Changes
- Return one result per message, in buffer order.
- Status is `Skipped`, `Failed`, or `Applied`.
- A `Failed` result carries one reason: `Truncated`, `UnknownType`, `InvalidSide`, or `IoError`.
- An `Applied` result carries the book's `CommandResult`.
- A valid named message is translated with the approved R7 mapping and applied to the caller's book:
  - `A` and `F` become a `GTC` add. Side `B` is `Buy`. Side `S` is `Sell`. The ITCH price is the book tick. The order reference becomes the book id.
  - `D` becomes cancel of that order reference.
  - `X`, `E`, and `C` reduce remaining quantity by the removed shares, or cancel if nothing remains.
  - `U` modifies the original order reference to the new shares and the new price. The new order reference does not replace the book id.
- A book reject stays `Applied` and keeps the book reason and sequence.
- A skip and a decoder failure consume no book sequence.
- `IoError` is the one result for a missing file. It is not a per-message result inside a buffer.
- The detailed mapping acceptance cases stay in ST2. ST1 still applies the mapping so `Applied` is a real book result.

### Tests
- The ST1 cases check status and reason, result order, and that a skip or failure leaves the next book sequence unchanged.
- AC9 checks that the valid `A` after `InvalidSide` returns `Applied` and rests.
- One valid `A` for symbol `S` returns `Applied` and changes the book, so R8's applied result is observed.

### Verification
- `./build/e3_st1_frame`

## R9 - Truncated, unknown type, and invalid side (Sub-Task: ST1)

### Files
- `src/itch_decoder.cpp`
- `tests/e3_st1_frame.cpp`

### Changes
- If the remaining bytes are fewer than the type length, return `Failed` with `Truncated`, leave the book unchanged, and stop that buffer.
- If the type byte is not in the R3 table, return `Failed` with `UnknownType`, leave the book unchanged, and stop that buffer.
- If an `A` or `F` for the configured symbol has a side other than `B` or `S`, return `Failed` with `InvalidSide`, leave the book unchanged, and continue with the next message.
- After `Truncated` or `UnknownType`, do not decode later bytes in the same buffer.

### Tests
- Truncated `A`: `Failed` `Truncated`, book unchanged, later complete message in that buffer not decoded.
- Type `Z`: `Failed` `UnknownType`, book unchanged, later bytes not decoded.
- `A` for symbol `S` with side `X`: `Failed` `InvalidSide`, book unchanged. A following valid `A` for symbol `S` returns `Applied`.

### Verification
- `./build/e3_st1_frame`

## R10 - Continue after a bad message (Sub-Task: ST1)

### Files
- `src/itch_decoder.cpp`
- `tests/e3_st1_frame.cpp`

### Changes
- After `InvalidSide`, continue with later messages in the same buffer.
- After `Truncated` or `UnknownType`, stop that buffer, as R9 requires.
- A later valid message after `InvalidSide` is still applied.

### Tests
- After an invalid-side `A`, a following valid `A` for symbol `S` returns `Applied`.

### Verification
- `./build/e3_st1_frame`

## R16 - No later Epic 3 behavior (Sub-Task: ST1)

### Files
- `include/lob/itch_decoder.hpp`
- `src/itch_decoder.cpp`
- `CMakeLists.txt`

### Changes
- Add only the decoder sources and the ST1 test target.
- Do not add a MoldUDP64 parser, a UDP socket, an SPSC queue, or a thread pin.

### Tests
- AC18 is checked by source inspection and by the ST1 build, which links only the existing library and GoogleTest.

### Verification
- Inspect the decoder sources and `CMakeLists.txt`.
- `./build/e3_st1_frame`

## Final Verification
- Configure and build in the open project folder `build/` with `LOB_SANITIZE=OFF`, C++20, and `-Wall -Wextra -Wpedantic -Wshadow -Werror`.
- `./build/e3_st1_frame`
- `ctest --test-dir build -R e3_st1`
- `ctest --test-dir build -R 'e2_st1|e2_st2|e2_st3|e2_st4|e2_st5|e2_st6|e2_st7|e2_st8|e2_st9|e2_st10|e2_st11|e2_st12'`
- `./build/st2_rest`
- Confirm `include/lob/order_book.hpp`, `src/order_book.cpp`, `include/lob/pooled_order_book.hpp`, and `src/pooled_order_book.cpp` are unchanged.

## R4 - Named message fields (Sub-Task: ST2)

### Files
- `src/itch_decoder.cpp`
- `tests/e3_st2_map.cpp`

### Changes
- ST1 already reads the approved offsets. ST2 keeps those reads.
- `A` and `F` use order reference at 11, side at 19, shares at 20, stock at 24, and price at 32. `F` attribution at 36 is not used.
- `E` and `C` use order reference at 11 and executed shares at 19. `C` execution price at 32 is not applied as a book price.
- `X` uses order reference at 11 and cancelled shares at 19.
- `D` uses order reference at 11.
- `U` uses original reference at 11, new reference at 19, new shares at 27, and new price at 31. The new reference does not replace the book id.

### Tests
- `tests/e3_st2_map.cpp` builds each named message with those offsets and checks the book result.

### Verification
- `./build/e3_st2_map`

## R7 - Command mapping (Sub-Task: ST2)

### Files
- `src/itch_decoder.cpp`
- `tests/e3_st2_map.cpp`

### Changes
- ST1 already applies the approved mapping. ST2 keeps it.
- `A` and `F` become `GTC` adds. `D` becomes cancel. `X`, `E`, and `C` reduce remaining quantity or cancel. `U` modifies the original id.
- A crossing modify uses the existing book rules.

### Tests
- AC3, AC4, AC10, AC11, AC12, and AC13.
- A `C` message reduces remaining quantity the same way as `E`.

### Verification
- `./build/e3_st2_map`

## R11 - Book rejects keep the book reason (Sub-Task: ST2)

### Files
- `src/itch_decoder.cpp`
- `tests/e3_st2_map.cpp`

### Changes
- A translated command rejected by the book stays `Applied` and keeps the book reject reason and sequence.

### Tests
- AC15: price `0` returns `InvalidPrice`. Shares `0` returns `InvalidQuantity`.
- AC14 step 10: a price outside `90` through `110` returns `PriceOutsideWindow`.

### Verification
- `./build/e3_st2_map`

## R12 - Sequence follows the book (Sub-Task: ST2)

### Files
- `src/itch_decoder.cpp`
- `tests/e3_st2_map.cpp`

### Changes
- A translated command uses the book's next sequence. A skip or decoder failure consumes no sequence.

### Tests
- AC3 sequence `1`. AC4 sequence `2`. AC10 sequence `3`. AC11 sequence `4`. AC12 sequence `5`.

### Verification
- `./build/e3_st2_map`

## R13 - Existing book rules stay (Sub-Task: ST2)

### Files
- `src/itch_decoder.cpp`
- `tests/e3_st2_map.cpp`

### Changes
- Translated commands call the existing `PooledOrderBook` add, cancel, and modify. ST2 does not change those rules.
- `OrderBook` is not modified.

### Tests
- AC10 keeps the order at price `100` with remaining `6`.
- AC12 modifies `#2` and leaves `#9` empty.
- AC14 uses the existing crossing and reject rules.

### Verification
- `./build/e3_st2_map`
- Confirm pooled and oracle sources are unchanged.

## R14 - Worked trace book (Sub-Task: ST2)

### Files
- `tests/e3_st2_map.cpp`

### Changes
- The trace uses `create(4, 5, 90, 110, Direct)` and symbol `S`.
- The truncated step runs on its own buffer.

### Tests
- AC14 steps 1 through 11.

### Verification
- `./build/e3_st2_map`

## ST2 Final Verification
- Build `e3_st2_map` in the open project folder with `LOB_SANITIZE=OFF`.
- `./build/e3_st2_map`
- `ctest --test-dir build -R 'e3_st1|e3_st2'`
- `./build/e3_st1_frame`
- `./build/st2_rest`

## R2 - File path or byte buffer (Sub-Task: ST3)

### Files
- `tests/e3_st3_file.cpp`

### Changes
- ST1 already reads a file as bytes and decodes that buffer. ST3 checks that the file result matches the buffer result.

### Tests
- AC16: a file of the AC3 bytes and the same bytes as a buffer produce the same status, sequence, and book result.

### Verification
- `./build/e3_st3_file`

## R15 - OrderBook stays the oracle and is not fed (Sub-Task: ST3)

### Files
- `src/itch_decoder.cpp`
- `include/lob/itch_decoder.hpp`

### Changes
- The decoder does not call `OrderBook`.
- `include/lob/order_book.hpp` and `src/order_book.cpp` stay unchanged.

### Tests
- AC17 is checked by source inspection and by confirming those two files have no diff.

### Verification
- Inspect the decoder sources.
- `git diff` of the `OrderBook` sources.

## R14 - Worked trace book (Sub-Task: ST3)

### Files
- `tests/e3_st2_map.cpp`

### Changes
- AC14 was executed with ST2. ST3 re-runs that trace.

### Tests
- `./build/e3_st2_map` includes `Ac14WorkedTrace`.

### Verification
- `./build/e3_st2_map`

## ST3 Final Verification
- Build `e3_st3_file` in the open project folder with `LOB_SANITIZE=OFF`.
- `./build/e3_st3_file`
- `./build/e3_st2_map`
- `./build/e3_st1_frame`
- `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3'`

## S2 Scope
- `MoldUdp64Receiver` holds a caller-owned `ItchDecoder`. It does not create a book.
- The receiver exposes the next expected MoldUDP64 sequence so AC21, AC24, and AC30 can observe it. The query is empty before the first accepted packet.
- A packet result carries the packet sequence, a packet status, an optional packet reason, and the decoder results for messages that were passed on.
- Packet statuses are `Applied`, `Skipped`, `Gap`, and `Failed`. Packet reasons are `IoError` and `BadPacket`.
- A buffer may contain one or more packets. The receiver walks packets until the buffer ends.
- `OrderBook` and `PooledOrderBook` sources stay unchanged. `ItchDecoder` sources stay unchanged.
- Compile in the open project folder. Do not create a `build/` directory in the session worktree. Patch each `CMakeLists.txt` in place.

## R17 - MoldUDP64 receiver owns the decoder handoff (Sub-Task: ST4)

### Files
- `include/lob/mold_udp64_receiver.hpp`
- `src/mold_udp64_receiver.cpp`
- `tests/e3_st4_mold.cpp`
- `CMakeLists.txt`

### Changes
- Add `MoldUdp64Receiver`. The constructor takes an `ItchDecoder` reference.
- The receiver starts no thread and pins no core.
- The receiver sources do not include `order_book.hpp`.

### Tests
- `tests/e3_st4_mold.cpp` constructs the receiver with an `ItchDecoder` on `create(4, 5, 90, 110, Direct)` and symbol `S`.

### Verification
- Build and run `e3_st4_mold`.

## R18 - File path or packet buffer (Sub-Task: ST4)

### Files
- `include/lob/mold_udp64_receiver.hpp`
- `src/mold_udp64_receiver.cpp`
- `tests/e3_st4_mold.cpp`

### Changes
- `receive_buffer` walks the packet bytes. An empty buffer returns no packet results.
- `receive_file` reads the file bytes and calls `receive_buffer`.
- A missing file returns one `Failed` packet result with `IoError`. That missing-file case is executed in ST5 with AC20.

### Tests
- AC19 empty buffer.
- AC26 file bytes match the AC21 buffer.

### Verification
- `./build/e3_st4_mold`

## R20 - Packet layout (Sub-Task: ST4)

### Files
- `src/mold_udp64_receiver.cpp`
- `tests/e3_st4_mold.cpp`

### Changes
- Read the 10-byte session, the 8-byte big-endian sequence, and the 2-byte big-endian count.
- For each count, read a 2-byte big-endian length and that many ITCH bytes, then call `ItchDecoder::decode_buffer` on that message.
- Do not filter on the session. AC31 uses a different session and still applies the packet by sequence.

### Tests
- AC21 and AC31.

### Verification
- `./build/e3_st4_mold`

## R21 - Expected sequence (Sub-Task: ST4)

### Files
- `include/lob/mold_udp64_receiver.hpp`
- `src/mold_udp64_receiver.cpp`
- `tests/e3_st4_mold.cpp`

### Changes
- The first accepted packet sets the expected sequence to packet sequence plus message count.
- A later packet whose sequence equals the expected sequence is applied, and the expected sequence advances by the count.
- Count `0` applies no message. If that packet sequence is the expected sequence, the expected sequence advances by `0`.

### Tests
- AC21, AC30, and AC31.

### Verification
- `./build/e3_st4_mold`

## R26 - S1 decoder rules stay (Sub-Task: ST4)

### Files
- `src/mold_udp64_receiver.cpp`
- `src/itch_decoder.cpp`

### Changes
- Each extracted ITCH message is passed to the existing decoder. ST4 does not change decoder mapping, symbol filter, or decoder reasons.

### Tests
- AC21 checks the applied add and book sequence `1`.
- Re-run `./build/e3_st1_frame` and `./build/e3_st2_map`.

### Verification
- `./build/e3_st4_mold`
- `./build/e3_st1_frame`
- `./build/e3_st2_map`

## ST4 Final Verification
- Build `e3_st4_mold`, `e3_st1_frame`, `e3_st2_map`, and `e3_st3_file` in the open project folder with `LOB_SANITIZE=OFF`.
- `./build/e3_st4_mold`
- `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3|e3_st4'`

## R22 - Gap records and continues (Sub-Task: ST5)

### Files
- `src/mold_udp64_receiver.cpp`
- `tests/e3_st5_gap.cpp`

### Changes
- A packet sequence greater than the expected sequence records `Gap` and still applies that packet's messages.
- The expected sequence then advances from that packet.
- The gap itself consumes no book sequence.

### Tests
- AC22.

### Verification
- `./build/e3_st5_gap`

## R23 - Duplicate and older sequences are skipped (Sub-Task: ST5)

### Files
- `src/mold_udp64_receiver.cpp`
- `tests/e3_st5_gap.cpp`

### Changes
- A duplicate sequence and an older sequence are `Skipped`. Messages are not applied again. The book is unchanged. The expected sequence does not move backward.

### Tests
- AC23.

### Verification
- `./build/e3_st5_gap`

## R24 - Bad packet (Sub-Task: ST5)

### Files
- `src/mold_udp64_receiver.cpp`
- `tests/e3_st5_gap.cpp`

### Changes
- A packet shorter than 20 bytes, a truncated length, a message that runs past the packet, or trailing bytes after the counted messages is `BadPacket`.
- That packet is not applied. The book is unchanged. The expected sequence does not advance.
- A missing packet file is `IoError`.

### Tests
- AC20 and AC24.

### Verification
- `./build/e3_st5_gap`

## R25 - Later message after a gap (Sub-Task: ST5)

### Files
- `src/mold_udp64_receiver.cpp`
- `tests/e3_st5_gap.cpp`

### Changes
- After a gap, a later message is still passed to the decoder.
- A delete of an order that never arrived keeps the book reject. That reject is not `Gap` and not `BadPacket`.

### Tests
- AC25.

### Verification
- `./build/e3_st5_gap`

## ST5 Final Verification
- Build `e3_st5_gap` and the earlier E3 tests in the open project folder.
- `./build/e3_st5_gap`
- `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3|e3_st4|e3_st5'`

## R19 - Live UDP multicast (Sub-Task: ST6)

### Files
- `include/lob/mold_udp64_receiver.hpp`
- `src/mold_udp64_receiver.cpp`
- `tests/e3_st6_udp.cpp`

### Changes
- `bind_multicast` takes the group, the port, and the local interface.
- Use POSIX sockets: create a UDP socket, bind the port, and join the multicast group on that interface.
- `receive_datagram` reads one datagram and applies the same packet rules as a buffer packet.

### Tests
- AC27 sends the AC21 packet to the bound group and port on the local interface and checks the same book result as the buffer path.

### Verification
- `./build/e3_st6_udp`

## R27 - OrderBook stays the oracle (Sub-Task: ST6)

### Files
- `src/mold_udp64_receiver.cpp`
- `include/lob/mold_udp64_receiver.hpp`

### Changes
- S2 sources do not call `OrderBook` and do not include `order_book.hpp`.

### Tests
- Inspect the S2 sources.
- `git diff` of the `OrderBook` sources.

### Verification
- Source inspection.

## R28 - Later pipeline pieces stay out (Sub-Task: ST6)

### Files
- `src/mold_udp64_receiver.cpp`
- `include/lob/mold_udp64_receiver.hpp`

### Changes
- S2 adds no SPSC queue, no second thread, and no core pin.

### Tests
- Inspect the S2 sources for thread, queue, and pin names.

### Verification
- Source inspection.

## ST6 Final Verification
- Build `e3_st6_udp` and the earlier E3 tests in the open project folder.
- `./build/e3_st6_udp`
- `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3|e3_st4|e3_st5|e3_st6'`
- Re-run `./build/st2_rest`.

## S3 Scope
- On 27 Dec 2026 the user approved the E3-S3 specification. This update plans ST7, ST8, and ST9. R1–R28 stay the earlier plan. S3 is R29–R40 and AC32–AC43.
- `SpscQueue::create` returns a queue only when the capacity is a power of two and greater than zero.
- One slot holds one `QueueCommand`: add, cancel, or modify.
- `offer` waits while the queue is full. `take` returns no command when the queue is empty.
- The producer publishes with `release`. The consumer observes with `acquire`.
- The queue does not call `PooledOrderBook` or `OrderBook`.
- S3 starts no ingress thread, no matcher thread, and no core pin. A test may use one producer thread and one consumer thread to observe the full-queue wait.
- Compile in the open project folder. Do not create a `build/` directory in the session worktree. Patch each `CMakeLists.txt` in place.

## R29 - SpscQueue owns the ring (Sub-Task: ST7)

### Files
- `include/lob/spsc_queue.hpp`
- `src/spsc_queue.cpp`
- `tests/e3_st7_queue.cpp`
- `CMakeLists.txt`

### Changes
- Add `SpscQueue`. `create` takes the capacity.
- The queue stores commands only. It does not include the book headers.

### Tests
- AC32 constructs capacity `4`.

### Verification
- Build and run `e3_st7_queue`.

## R30 - Capacity is a power of two (Sub-Task: ST7)

### Files
- `src/spsc_queue.cpp`
- `tests/e3_st7_queue.cpp`

### Changes
- `create` returns no queue for capacity `0` or a capacity that is not a power of two.

### Tests
- AC33.

### Verification
- `./build/e3_st7_queue`

## R31 - One translated command per slot (Sub-Task: ST7)

### Files
- `include/lob/spsc_queue.hpp`
- `src/spsc_queue.cpp`
- `tests/e3_st7_queue.cpp`

### Changes
- An add command carries order id, side, price, quantity, and `GTC`.
- A cancel command carries the order id.
- A modify command carries the order id, the new price, and the new quantity.

### Tests
- AC34, AC35, and AC36.

### Verification
- `./build/e3_st7_queue`

## R33 - Empty take (Sub-Task: ST7)

### Files
- `src/spsc_queue.cpp`
- `tests/e3_st7_queue.cpp`

### Changes
- A take from an empty queue returns no command.

### Tests
- AC32.

### Verification
- `./build/e3_st7_queue`

## R40 - Queue reports empty and full (Sub-Task: ST7)

### Files
- `include/lob/spsc_queue.hpp`
- `src/spsc_queue.cpp`
- `tests/e3_st7_queue.cpp`

### Changes
- `empty` and `full` report the queue state.

### Tests
- AC32 and AC43.

### Verification
- `./build/e3_st7_queue`

## ST7 Final Verification
- Build `e3_st7_queue` in the open project folder with `LOB_SANITIZE=OFF`.
- `./build/e3_st7_queue`

## R32 - Producer writes and consumer reads (Sub-Task: ST8)

### Files
- `src/spsc_queue.cpp`
- `tests/e3_st8_wait.cpp`

### Changes
- The producer writes the slot, then stores the producer index with `release`.
- The consumer loads the producer index with `acquire` before reading the slot.
- The consumer frees the slot by storing the consumer index with `release`.
- The slot index is the ring index masked with capacity minus one.

### Tests
- AC34 already checks one add. ST8 checks order and the full-queue wait.

### Verification
- `./build/e3_st8_wait`

## R34 - Offer and take keep the command (Sub-Task: ST8)

### Files
- `src/spsc_queue.cpp`
- `tests/e3_st8_wait.cpp`

### Changes
- Commands leave in offer order.

### Tests
- AC37.

### Verification
- `./build/e3_st8_wait`

## R35 - Full queue waits (Sub-Task: ST8)

### Files
- `src/spsc_queue.cpp`
- `tests/e3_st8_wait.cpp`

### Changes
- `offer` waits while the queue is full. It does not drop the command and does not overwrite an unread slot.
- The wait uses a short pause and checks again. There is no latency target.

### Tests
- AC38. The test uses one producer thread for the fifth offer and the caller thread as the consumer.

### Verification
- `./build/e3_st8_wait`

## R36 - Worked trace capacity (Sub-Task: ST8)

### Files
- `tests/e3_st8_wait.cpp`

### Changes
- The trace uses capacity `4`.

### Tests
- AC39.

### Verification
- `./build/e3_st8_wait`

## ST8 Final Verification
- Build `e3_st8_wait` and `e3_st7_queue` in the open project folder.
- `./build/e3_st8_wait`
- `./build/e3_st7_queue`

## R37 - OrderBook stays the oracle (Sub-Task: ST9)

### Files
- `src/spsc_queue.cpp`
- `include/lob/spsc_queue.hpp`

### Changes
- S3 sources do not call `OrderBook` and do not include `order_book.hpp`.

### Tests
- AC40 is checked by source inspection and by confirming the `OrderBook` sources have no diff.

### Verification
- Source inspection.

## R38 - Later pipeline pieces stay out (Sub-Task: ST9)

### Files
- `src/spsc_queue.cpp`
- `include/lob/spsc_queue.hpp`

### Changes
- The queue starts no thread and pins no core.

### Tests
- AC41 is checked by source inspection of the queue sources.

### Verification
- Source inspection.

## R39 - S1 and S2 rules stay (Sub-Task: ST9)

### Files
- `src/itch_decoder.cpp`
- `src/mold_udp64_receiver.cpp`

### Changes
- S3 does not change the decoder or the receiver.

### Tests
- AC42 re-runs the S1 and S2 tests.

### Verification
- `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3|e3_st4|e3_st5|e3_st6|e3_st7|e3_st8'`

## ST9 Final Verification
- Build the E3 tests in the open project folder.
- `./build/e3_st7_queue`
- `./build/e3_st8_wait`
- `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3|e3_st4|e3_st5|e3_st6|e3_st7|e3_st8'`
- Re-run `./build/st2_rest`.

## S4 scope
On 27 Dec 2026 the user asked for E3-S4 planning, implementation, and verification. This update plans ST10, ST11, and ST12. R1–R40 stay the earlier plan. S4 is R41–R54 and AC44–AC58. The specification is `APPROVED`.
- `ItchPipeline` is a new type. It holds the caller book, the symbol, the queue, and the two cores.
- Ingress parses MoldUDP64 packets with the S2 rules and translates named ITCH messages. It does not call `add`, `cancel`, or `modify`.
- `E`, `C`, and `X` cross the queue as `Reduce`. The matcher looks up remaining quantity and modifies or cancels.
- Each thread pins with `pthread_setaffinity_np`.
- `start` launches exactly two threads. `stop` ends input, drains the queue, and joins both threads.
- Live UDP uses the S2 group, port, and interface.
- `OrderBook` and `PooledOrderBook` sources stay unchanged.
- Compile in the open project folder. Patch each `CMakeLists.txt` in place.

## R41 - ItchPipeline owns the two threads (Sub-Task: ST10)

### Files
- `include/lob/itch_pipeline.hpp`
- `src/itch_pipeline.cpp`
- `tests/e3_st10_pin.cpp`
- `CMakeLists.txt`

### Changes
- Add `ItchPipeline`. The constructor stores the book reference, the symbol, the capacity, and the two cores. It does not start a thread.

### Tests
- `tests/e3_st10_pin.cpp` constructs the pipeline with `create(4, 5, 90, 110, Direct)`, symbol `S`, capacity `4`, and cores `0` and `1`.

### Verification
- Build and run `e3_st10_pin`.

## R42 - Capacity and cores (Sub-Task: ST10)

### Files
- `src/itch_pipeline.cpp`
- `tests/e3_st10_pin.cpp`

### Changes
- Capacity `0` or a non-power-of-two capacity starts no pipeline. A core that cannot be pinned starts no pipeline.

### Tests
- AC44 uses capacity `3`.

### Verification
- `./build/e3_st10_pin`

## R49 - Start, drain, and join (Sub-Task: ST10)

### Files
- `src/itch_pipeline.cpp`
- `tests/e3_st10_pin.cpp`

### Changes
- `start` launches the ingress thread and the matcher thread. `stop` ends input, drains the queue, and joins both threads.

### Tests
- AC51 stops the pipeline and then reads the book.

### Verification
- `./build/e3_st10_pin`

## R50 - Each thread is pinned (Sub-Task: ST10)

### Files
- `src/itch_pipeline.cpp`
- `tests/e3_st10_pin.cpp`

### Changes
- Each thread calls `pthread_setaffinity_np` for its caller-chosen core and records the affinity it observed.

### Tests
- AC50 checks that ingress ran only on core `0` and the matcher ran only on core `1`.

### Verification
- `./build/e3_st10_pin`

## R51 - Exactly two threads (Sub-Task: ST10)

### Files
- `src/itch_pipeline.cpp`

### Changes
- The pipeline starts only the ingress thread and the matcher thread.

### Tests
- AC50 runs with those two pinned threads.

### Verification
- Source inspection and `./build/e3_st10_pin`.

## R43 - Buffer, file, or live UDP (Sub-Task: ST11)

### Files
- `src/itch_pipeline.cpp`
- `tests/e3_st11_apply.cpp`
- `tests/e3_st12_live.cpp`

### Changes
- The caller selects a packet buffer, a packet file, or live UDP. A missing file is `IoError`. An empty buffer returns no packet results.

### Tests
- AC45, AC46, AC52, and AC56.

### Verification
- `./build/e3_st11_apply` and `./build/e3_st12_live`

## R44 - Ingress translates and does not write the book (Sub-Task: ST11)

### Files
- `src/itch_pipeline.cpp`

### Changes
- Ingress offers translated commands. It does not call `add`, `cancel`, or `modify`.

### Tests
- AC45 rests `#1` only after the matcher applies the add.

### Verification
- Source inspection and `./build/e3_st11_apply`

## R45 - Matcher applies the commands (Sub-Task: ST11)

### Files
- `src/itch_pipeline.cpp`
- `tests/e3_st11_apply.cpp`

### Changes
- The matcher takes each command and applies it to `PooledOrderBook`.

### Tests
- AC45 and AC57.

### Verification
- `./build/e3_st11_apply`

## R46 - Reduce stays on the matcher (Sub-Task: ST11)

### Files
- `include/lob/spsc_queue.hpp`
- `src/itch_pipeline.cpp`
- `tests/e3_st11_apply.cpp`

### Changes
- Add `QueueCommandKind::Reduce`. The matcher looks up the resting order and modifies remaining down, or cancels if nothing remains.

### Tests
- AC49.

### Verification
- `./build/e3_st11_apply`

## R47 - Gap records and continues (Sub-Task: ST11)

### Files
- `src/itch_pipeline.cpp`
- `tests/e3_st11_apply.cpp`

### Changes
- A sequence ahead of the expected sequence records `Gap` and still offers the later messages.

### Tests
- AC47.

### Verification
- `./build/e3_st11_apply`

## R48 - Bad message leaves the book unchanged (Sub-Task: ST11)

### Files
- `src/itch_pipeline.cpp`
- `tests/e3_st11_apply.cpp`

### Changes
- A bad packet or a bad ITCH message is reported and is not offered as a book command.

### Tests
- AC48 and AC55.

### Verification
- `./build/e3_st11_apply`

## R54 - Worked trace (Sub-Task: ST11)

### Files
- `tests/e3_st11_apply.cpp`

### Changes
- No extra engine change beyond ST10 and ST11.

### Tests
- AC58 runs the five worked-trace steps.

### Verification
- `./build/e3_st11_apply`

## R52 - OrderBook stays the oracle (Sub-Task: ST12)

### Files
- `include/lob/itch_pipeline.hpp`
- `src/itch_pipeline.cpp`

### Changes
- The pipeline sources do not call `OrderBook`. Book sources stay unchanged.

### Tests
- AC53 is source inspection.

### Verification
- Source inspection.

## R53 - Earlier rules stay (Sub-Task: ST12)

### Files
- `src/itch_decoder.cpp`
- `src/mold_udp64_receiver.cpp`
- `src/spsc_queue.cpp`

### Changes
- S4 does not change the S1 mapping or the S2 sequence rules. The queue gains the reduce kind and keeps the S3 offer and take rules.

### Tests
- AC54 re-runs the S1, S2, and S3 tests.

### Verification
- `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3|e3_st4|e3_st5|e3_st6|e3_st7|e3_st8'`

## ST12 Final Verification
- Build the E3 tests in the open project folder.
- `./build/e3_st10_pin`
- `./build/e3_st11_apply`
- `./build/e3_st12_live`
- `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3|e3_st4|e3_st5|e3_st6|e3_st7|e3_st8|e3_st10|e3_st11|e3_st12'`
- Re-run `./build/st2_rest`.

## S5 scope
On 27 Dec 2026 the user asked for E3-S5 planning, implementation, and verification. This update plans ST13 and ST14. S5 is R55–R64 and AC59–AC68. The specification is `APPROVED`.
- The S5 test is `tests/e3_st13_suite.cpp`, ctest `e3_st13`.
- The suite crafts a pipeline add, a gap that continues, and a bad packet that leaves the book unchanged.
- Debug and sanitizer builds both run that suite and the earlier Epic 3 tests.
- S5 adds no benchmark and does not rewrite AC7.
- Compile in the open project folder. Patch each `CMakeLists.txt` in place.

## R55 - Crafted pipeline suite (Sub-Task: ST13)

### Files
- `tests/e3_st13_suite.cpp`
- `CMakeLists.txt`

### Changes
- Add the S5 GoogleTest suite. It feeds crafted packets through `ItchPipeline`.

### Tests
- AC59.

### Verification
- `./build/e3_st13_suite`

## R56 - Gap continues in the suite (Sub-Task: ST13)

### Files
- `tests/e3_st13_suite.cpp`

### Changes
- No engine change. The suite records the gap and checks the later rest.

### Tests
- AC60.

### Verification
- `./build/e3_st13_suite`

## R57 - Bad message stays unapplied (Sub-Task: ST13)

### Files
- `tests/e3_st13_suite.cpp`

### Changes
- No engine change. The suite checks that a short packet leaves the book unchanged.

### Tests
- AC61.

### Verification
- `./build/e3_st13_suite`

## R64 - Worked trace (Sub-Task: ST13)

### Files
- `tests/e3_st13_suite.cpp`

### Changes
- No extra engine change.

### Tests
- AC68 runs the crafted add, the gap, and the bad packet.

### Verification
- `./build/e3_st13_suite` and `./build-san/e3_st13_suite`

## R58 - Debug build runs the suite (Sub-Task: ST14)

### Files
- `CMakeLists.txt`

### Changes
- Register ctest `e3_st13`.

### Tests
- AC62.

### Verification
- Debug build of `e3_st13_suite`.

## R59 - Sanitizer build runs the suite (Sub-Task: ST14)

### Files
- `CMakeLists.txt`

### Changes
- The S5 target calls `lob_apply_sanitizers`.

### Tests
- AC63.

### Verification
- Sanitizer build of `e3_st13_suite`.

## R60 - Earlier tests stay (Sub-Task: ST14)

### Files
- existing Epic 3 tests

### Changes
- S5 does not change the earlier rules.

### Tests
- AC64.

### Verification
- Re-run the S1 through S4 tests on Debug and sanitizer builds.

## R61 - No benchmark (Sub-Task: ST14)

### Files
- `CMakeLists.txt`

### Changes
- Add no benchmark target.

### Tests
- AC65 is source inspection.

### Verification
- Source inspection.

## R62 - OrderBook stays the oracle (Sub-Task: ST14)

### Files
- `tests/e3_st13_suite.cpp`

### Changes
- The S5 test does not call `OrderBook`.

### Tests
- AC66.

### Verification
- Source inspection.

## R63 - AC7 is not weakened (Sub-Task: ST14)

### Files
- `tests/e3_st1_frame.cpp`

### Changes
- Leave the AC7 test unchanged.

### Tests
- AC67.

### Verification
- Re-run `./build/e3_st1_frame` and inspect `Ac7TruncatedStopsTheBuffer`.

## ST14 Final Verification
- Debug and sanitizer builds in the open project folder.
- `./build/e3_st13_suite`
- `./build-san/e3_st13_suite`
- Re-run the earlier Epic 3 tests on both builds.
