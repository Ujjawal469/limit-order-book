# Verification: E3-S1 ITCH Decoder, E3-S2 MoldUDP64 Sequence and Gaps, E3-S3 Lock-Free SPSC, E3-S4 Core-Pinned Pipeline, and E3-S5 Tests

This record includes `/verify` ST1, `/verify` ST2, and `/verify` ST3 on 26 Dec 2026, and the 1 Jan 2027 `/verify` of the approved R9 and AC7 text. The current final status is the 1 Jan 2027 run. ST1, ST2, and ST3 are implemented. The 26 Dec 2026 commands below ran in the open project folder after the ST1 sources there matched the session sources. The specification stayed `APPROVED` and was not edited.

Commands on 26 Dec 2026, in the open project folder:

- `cmake --build build` of `e3_st1_frame`, `e2_st1_create`, `e2_st12_oracle`, `st2_rest`, and `lob`. `lob` and `e3_st1_frame` compiled with `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror` and no `-fsanitize`. `LOB_SANITIZE=OFF`.
- `./build/e3_st1_frame` passed 8 tests: `Ac1EmptyBufferLeavesSequenceOne`, `Ac2MissingFileIsIoError`, `ValidAddIsApplied`, `Ac5OtherSymbolIsSkipped`, `Ac6SystemMessageIsSkipped`, `Ac7TruncatedStopsTheBuffer`, `Ac8UnknownTypeStopsTheBuffer`, and `Ac9InvalidSideContinuesAndAppliesTheNextAdd`.
- `ctest --test-dir build -R 'e3_st1|e2_st1|e2_st2|e2_st3|e2_st4|e2_st5|e2_st6|e2_st7|e2_st8|e2_st9|e2_st10|e2_st11|e2_st12'` passed 13 of 13.
- `./build/st2_rest` passed 5 tests.
- An independent probe compiled against `build/liblob.a` wrote one `A` for symbol `S`, buy `#1`, shares `10`, price `100` to a file. `decode_file` returned one `Applied` result, sequence `1`, and remaining `10`. The probe printed `PROBE_OK`.
- `include/lob/itch_decoder.hpp` and `src/itch_decoder.cpp` contain no thread, socket, MoldUDP64, or SPSC name.
- `include/lob/order_book.hpp`, `src/order_book.cpp`, `include/lob/pooled_order_book.hpp`, and `src/pooled_order_book.cpp` have no diff.
- The session worktree has no `build/` directory.
- `/verify` ST2 rebuilt `e3_st2_map`, `e3_st1_frame`, and `st2_rest` in the open project folder. `./build/e3_st2_map` passed 9 tests: `Ac3AddARestsAsGtc`, `Ac4AddFRestsTheSell`, `Ac10PartialCancelKeepsPlace`, `Ac11FullExecutionCancels`, `ExecutedCReducesRemaining`, `Ac12ReplaceModifiesTheOriginalId`, `Ac13DeleteCancels`, `Ac15BookRejectIsNotADecoderFailure`, and `Ac14WorkedTrace`. `./build/e3_st1_frame` passed 8 tests. `ctest --test-dir build -R 'e3_st1|e3_st2'` passed 2 of 2. `./build/st2_rest` passed 5 tests.

## R1 - ItchDecoder owns one symbol and one book (Sub-Task: ST1)
Status: PASS

### Implementation
- `include/lob/itch_decoder.hpp`
- `src/itch_decoder.cpp`
- `ItchDecoder` stores a `PooledOrderBook` reference and one symbol. It does not create a book.

### Evidence
- `Ac1EmptyBufferLeavesSequenceOne` constructed the decoder with `create(4, 5, 90, 110, Direct)` and symbol `S`.
- The decoder sources include no thread start.

### Acceptance Criteria
- AC1: PASS

## R2 - File path or byte buffer (Sub-Task: ST1)
Status: PASS

### Implementation
- `decode_file` reads the file bytes and calls `decode_buffer`.
- A missing file returns one `Failed` result with `IoError`.

### Evidence
- `Ac1EmptyBufferLeavesSequenceOne` returned an empty result list. `total_resting_orders()` stayed `0`. The next direct add returned sequence `1`.
- `Ac2MissingFileIsIoError` returned one `Failed` result with `IoError`. The next direct add returned sequence `1`.
- The file probe returned one `Applied` result, sequence `1`, and remaining `10`.

### Acceptance Criteria
- AC1: PASS
- AC2: PASS

## R3 - Type byte gives the message length (Sub-Task: ST1)
Status: PASS

### Implementation
- `MessageLength` uses the approved R3 lengths.
- Multi-byte fields are read big-endian.

### Evidence
- `Ac6SystemMessageIsSkipped` placed a 12-byte `S` before an `A`. The `A` was `Applied` at sequence `1`.
- `ValidAddIsApplied` decoded shares `10` and price `100` from the big-endian fields.
- `Ac7TruncatedStopsTheBuffer` used type `A` and 19 more bytes and returned `Truncated`.

### Acceptance Criteria
- AC6: PASS
- AC7: PASS

## R5 - Symbol filter (Sub-Task: ST1)
Status: PASS

### Implementation
- `A` and `F` compare the 8-byte stock field with the configured symbol after trailing spaces are ignored.

### Evidence
- `Ac5OtherSymbolIsSkipped` returned `Skipped`. The next direct add returned sequence `1`.
- `ValidAddIsApplied` used stock `S` padded with spaces and applied the add.

### Acceptance Criteria
- AC5: PASS

## R6 - Skip a standard type outside the named set (Sub-Task: ST1)
Status: PASS

### Implementation
- A table type outside the named set returns `Skipped` and advances by the table length.

### Evidence
- `Ac6SystemMessageIsSkipped` returned `Skipped` for the `S` message. The following `A` used sequence `1`.

### Acceptance Criteria
- AC6: PASS

## R8 - One result per message (Sub-Task: ST1)
Status: PASS

### Implementation
- Each message returns `Skipped`, `Failed`, or `Applied`.
- A valid named message is applied and the result carries the book `CommandResult`.

### Evidence
- `ValidAddIsApplied` returned `Applied`, sequence `1`, one `Accepted` event with `GTC`, remaining `10`, price `100`.
- `Ac5OtherSymbolIsSkipped` and `Ac6SystemMessageIsSkipped` returned `Skipped` and consumed no sequence.
- `Ac9InvalidSideContinuesAndAppliesTheNextAdd` returned `Failed` and then `Applied` at sequence `1`.

### Acceptance Criteria
- AC5: PASS
- AC9: PASS

## R9 - Truncated, unknown type, and invalid side (Sub-Task: ST1)
Status: PASS

### Implementation
- A short message returns `Truncated` and stops the buffer.
- A type outside the table returns `UnknownType` and stops the buffer.
- An `A` or `F` with a side other than `B` or `S` returns `InvalidSide` and continues.

### Evidence
- `Ac7TruncatedStopsTheBuffer` returned `Truncated` and left the book empty. That buffer ended at 20 bytes.
- `Ac8UnknownTypeStopsTheBuffer` returned `UnknownType`. The later `A` was not decoded. The book stayed empty.
- `Ac9InvalidSideContinuesAndAppliesTheNextAdd` returned `InvalidSide`, then applied `#2`. `#1` was not resting.
- The 1 Jan 2027 `/verify` against the approved text is recorded below. That run observed the truncated failure, the unchanged book, the stop at the end of the buffer, `UnknownType` leaving later bytes undecoded, and `InvalidSide` continuing.

### Acceptance Criteria
- AC7: PASS
- AC8: PASS
- AC9: PASS

## R10 - Continue after a bad message (Sub-Task: ST1)
Status: PASS

### Implementation
- After `InvalidSide`, the decoder continues with the next message.

### Evidence
- `Ac9InvalidSideContinuesAndAppliesTheNextAdd` applied the following valid `A` at sequence `1`.

### Acceptance Criteria
- AC9: PASS

## R16 - No later Epic 3 behavior (Sub-Task: ST1)
Status: PASS

### Implementation
- ST1 added the decoder sources and `tests/e3_st1_frame.cpp`.

### Evidence
- The decoder sources contain no MoldUDP64 parser, UDP socket, SPSC queue, or thread pin.
- `CMakeLists.txt` adds `src/itch_decoder.cpp` and ctest `e3_st1`.

### Acceptance Criteria
- AC18: PASS

## R4 - Named message fields (Sub-Task: ST2)
Status: PASS

### Implementation
- `src/itch_decoder.cpp` reads the approved offsets.

### Evidence
- `./build/e3_st2_map` passed 9 tests, including `Ac3AddARestsAsGtc`, `Ac4AddFRestsTheSell`, `Ac10PartialCancelKeepsPlace`, `Ac11FullExecutionCancels`, `ExecutedCReducesRemaining`, `Ac12ReplaceModifiesTheOriginalId`, and `Ac13DeleteCancels`.
- `Ac12ReplaceModifiesTheOriginalId` left `#9` empty and kept `#2`.

### Acceptance Criteria
- AC3: PASS
- AC4: PASS
- AC12: PASS

## R7 - Command mapping (Sub-Task: ST2)
Status: PASS

### Evidence
- `Ac3AddARestsAsGtc` returned sequence `1`, one `Accepted` event with `GTC`, remaining `10`, price `100`.
- `Ac4AddFRestsTheSell` returned sequence `2` and rested the sell at `101`.
- `Ac10PartialCancelKeepsPlace` left remaining `6` at price `100` and preserved priority.
- `Ac11FullExecutionCancels` cancelled `#1`.
- `ExecutedCReducesRemaining` left remaining `6` at price `100`.
- `Ac13DeleteCancels` cancelled `#1`.

### Acceptance Criteria
- AC3: PASS
- AC4: PASS
- AC10: PASS
- AC11: PASS
- AC13: PASS

## R11 - Book rejects keep the book reason (Sub-Task: ST2)
Status: PASS

### Evidence
- `Ac15BookRejectIsNotADecoderFailure` returned `Applied` with `InvalidPrice` for price `0` and `InvalidQuantity` for shares `0`.
- `Ac14WorkedTrace` returned `Applied` with `PriceOutsideWindow` for price `80`.

### Acceptance Criteria
- AC15: PASS
- AC14: PASS

## R12 - Sequence follows the book (Sub-Task: ST2)
Status: PASS

### Evidence
- `Ac3AddARestsAsGtc` used sequence `1`.
- `Ac4AddFRestsTheSell` used sequence `2`.
- `Ac14WorkedTrace` used sequences `1` through `6` for the applied steps. The skip and truncated steps consumed no sequence.

### Acceptance Criteria
- AC3: PASS
- AC14: PASS

## R13 - Existing book rules stay (Sub-Task: ST2)
Status: PASS

### Evidence
- The ST2 cases used the existing add, cancel, and modify results.
- `include/lob/order_book.hpp`, `src/order_book.cpp`, `include/lob/pooled_order_book.hpp`, and `src/pooled_order_book.cpp` have no diff.
- `./build/st2_rest` passed 5 tests.

### Acceptance Criteria
- AC10: PASS
- AC14: PASS

## R14 - Worked trace book (Sub-Task: ST2)
Status: PASS

### Evidence
- `Ac14WorkedTrace` used `create(4, 5, 90, 110, Direct)` and symbol `S` and passed steps 1 through 11. The truncated step ran on its own buffer.

### Acceptance Criteria
- AC14: PASS

## R15 - OrderBook stays the oracle and is not fed (Sub-Task: ST3)
Status: PASS

### Implementation
- The decoder calls `PooledOrderBook` only.
- `include/lob/order_book.hpp` and `src/order_book.cpp` have no diff.

### Evidence
- `/verify` ST3 rebuilt `e3_st3_file`, `e3_st2_map`, and `e3_st1_frame` in the open project folder.
- `./build/e3_st3_file` passed `Ac16FileInputMatchesBufferInput`. The file and the buffer both returned `Applied`, sequence `1`, and the same resting quantity.
- `./build/e3_st2_map` passed 9 tests, including `Ac14WorkedTrace`.
- `./build/e3_st1_frame` passed 8 tests.
- `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3'` passed 3 of 3.
- `src/itch_decoder.cpp` and `include/lob/itch_decoder.hpp` do not include `order_book.hpp` and do not name `lob::OrderBook`.

### Acceptance Criteria
- AC16: PASS
- AC17: PASS
- AC14: PASS

## E3-S2 verification on 27 Dec 2026

This section records `/verify` ST4, `/verify` ST5, and `/verify` ST6. ST4, ST5, and ST6 are implemented. The commands below ran in the open project folder after the S2 sources there matched the session sources. The specification stayed `APPROVED` and was not edited. At that run, E3-S1 R9 and AC7 were UNVERIFIED.

Commands on 27 Dec 2026, in the open project folder:

- `cmake -S . -B build -DLOB_SANITIZE=OFF` and `cmake --build build` of `e3_st6_udp`, `e3_st5_gap`, `e3_st4_mold`, `e3_st3_file`, `e3_st2_map`, `e3_st1_frame`, `st2_rest`, and `lob`. `lob` and `e3_st6_udp` compiled with `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror` and no `-fsanitize`.
- `./build/e3_st4_mold` passed 5 tests: `Ac19EmptyPacketBufferLeavesTheBook`, `Ac21FirstPacketAppliesItsItchMessage`, `Ac26FilePacketsMatchBufferPackets`, `Ac30CountZeroLeavesTheBookAndTheExpectedSequence`, and `Ac31DifferentSessionIsStillAppliedBySequence`.
- `./build/e3_st5_gap` passed 5 tests: `Ac20MissingPacketFileIsIoError`, `Ac22GapRecordsAndStillAppliesTheLaterPacket`, `Ac23DuplicateAndOlderPacketsAreSkipped`, `Ac24ShortPacketIsBadPacket`, and `Ac25MissingOrderAfterAGapKeepsTheBookReject`.
- `./build/e3_st6_udp` passed `Ac27LiveDatagramUsesThePacketRules`.
- `./build/e3_st1_frame` passed 8 tests. `./build/e3_st2_map` passed 9 tests. `./build/e3_st3_file` passed 1 test. `./build/st2_rest` passed 5 tests.
- `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3|e3_st4|e3_st5|e3_st6'` passed 6 of 6.
- An independent probe compiled against `build/liblob.a` applied the AC21 packet, then sent a truncated length, a message that ran past the packet, and a live datagram with one trailing byte. Each bad case returned `Failed` `BadPacket`. The first two left remaining `1` and expected sequence `2`. The trailing datagram left the book empty and left the expected sequence unset. The probe printed `PROBE_OK`.
- `include/lob/mold_udp64_receiver.hpp` and `src/mold_udp64_receiver.cpp` contain no `OrderBook`, thread, SPSC, or core-pin name.
- `include/lob/order_book.hpp`, `src/order_book.cpp`, `include/lob/pooled_order_book.hpp`, `src/pooled_order_book.cpp`, `include/lob/itch_decoder.hpp`, and `src/itch_decoder.cpp` have no diff.
- The session worktree has no `build/` directory.

## R17 - MoldUDP64 receiver owns the decoder handoff (Sub-Task: ST4)
Status: PASS

### Implementation
- `include/lob/mold_udp64_receiver.hpp`
- `src/mold_udp64_receiver.cpp`
- `MoldUdp64Receiver` stores an `ItchDecoder` reference. It does not create a book.

### Evidence
- `Ac19EmptyPacketBufferLeavesTheBook` constructed the receiver with an `ItchDecoder` on `create(4, 5, 90, 110, Direct)` and symbol `S`.
- The receiver sources start no thread and pin no core.

### Acceptance Criteria
- AC19: PASS

## R18 - File path or packet buffer (Sub-Task: ST4)
Status: PASS

### Implementation
- `receive_file` reads the file bytes and calls `receive_buffer`.
- A missing file returns one `Failed` packet result with `IoError`.
- An empty buffer returns no packet results.

### Evidence
- `Ac19EmptyPacketBufferLeavesTheBook` returned no packet results. `total_resting_orders()` stayed `0`. The next direct add returned sequence `1`.
- `Ac20MissingPacketFileIsIoError` returned one `Failed` result with `IoError`. The book stayed empty.
- `Ac26FilePacketsMatchBufferPackets` produced the same packet status, book sequence, and remaining quantity from the file and the buffer.

### Acceptance Criteria
- AC19: PASS
- AC20: PASS
- AC26: PASS

## R19 - Live UDP multicast (Sub-Task: ST6)
Status: PASS

### Implementation
- `bind_multicast` takes the group, the port, and the local interface.
- The receiver creates a POSIX UDP socket, binds the port, and joins the multicast group on that interface.
- `receive_datagram` reads one datagram and applies the same packet rules as a buffer packet.

### Evidence
- `Ac27LiveDatagramUsesThePacketRules` bound group `239.255.42.99`, a caller port, and interface `127.0.0.1`.
- One received datagram of the AC21 packet returned `Applied`, book sequence `1`, remaining `10`, and expected sequence `2`. Those results matched the same packet passed as a buffer.

### Acceptance Criteria
- AC27: PASS

## R20 - Packet layout (Sub-Task: ST4)
Status: PASS

### Implementation
- The receiver reads the 10-byte session, the 8-byte big-endian sequence, and the 2-byte big-endian count.
- Each message uses a 2-byte big-endian length and that many ITCH bytes, then `ItchDecoder::decode_buffer`.
- The session is not used to filter messages.

### Evidence
- `Ac21FirstPacketAppliesItsItchMessage` applied the length-prefixed `A` and rested `#1` with remaining `10`.
- `Ac31DifferentSessionIsStillAppliedBySequence` applied a later packet whose session was `SESSION2`. The result was `Applied`, not `Skipped` and not `BadPacket`. `#2` rested with remaining `8`.

### Acceptance Criteria
- AC21: PASS
- AC31: PASS

## R21 - Expected sequence (Sub-Task: ST4)
Status: PASS

### Implementation
- The receiver starts with no expected sequence.
- The first accepted packet sets the expected sequence to packet sequence plus message count.
- A later packet whose sequence equals the expected sequence is applied, and the expected sequence advances by the count.
- Count `0` applies no message and advances the expected sequence by `0`.

### Evidence
- `Ac19EmptyPacketBufferLeavesTheBook` left `expected_sequence()` empty.
- `Ac21FirstPacketAppliesItsItchMessage` set the next expected sequence to `2`.
- `Ac30CountZeroLeavesTheBookAndTheExpectedSequence` applied no ITCH message. The book stayed at one resting order. The next expected sequence stayed `2`.
- `Ac31DifferentSessionIsStillAppliedBySequence` advanced the expected sequence to `3`.

### Acceptance Criteria
- AC21: PASS
- AC30: PASS
- AC31: PASS

## R22 - Gap records and continues (Sub-Task: ST5)
Status: PASS

### Implementation
- A packet sequence greater than the expected sequence records `Gap` and still applies that packet's messages.
- The expected sequence then advances from that packet.

### Evidence
- `Ac22GapRecordsAndStillAppliesTheLaterPacket` returned `Gap` for sequence `3`. The sell `#2` was applied at book sequence `2` with remaining `8`. The next expected sequence was `4`.

### Acceptance Criteria
- AC22: PASS

## R23 - Duplicate and older sequences are skipped (Sub-Task: ST5)
Status: PASS

### Implementation
- A packet sequence older than the expected sequence is `Skipped`. Messages are not applied again. The expected sequence does not move backward.

### Evidence
- `Ac23DuplicateAndOlderPacketsAreSkipped` skipped sequence `3` and then sequence `1`. Both orders stayed resting with remaining `10` and `8`. The expected sequence stayed `4`.

### Acceptance Criteria
- AC23: PASS

## R24 - Bad packet (Sub-Task: ST5)
Status: PASS

### Implementation
- A packet shorter than 20 bytes, a truncated message length, a message that runs past the packet, or trailing bytes after the counted messages of one datagram is `BadPacket`.
- That packet is not applied. The book is unchanged. The expected sequence does not advance.
- A missing packet file is `IoError`.

### Evidence
- `Ac24ShortPacketIsBadPacket` returned `Failed` `BadPacket` for a 19-byte packet. `#1` stayed resting with remaining `10`. The expected sequence stayed `2`.
- `Ac20MissingPacketFileIsIoError` returned `IoError` and left the book unchanged.
- The R24 probe returned `BadPacket` for a truncated length and for a message that ran past the packet. Both left remaining `1` and expected sequence `2`.
- The same probe sent a live datagram with one trailing byte after the counted message. The result was `BadPacket`. The book stayed empty. The expected sequence stayed unset.

### Acceptance Criteria
- AC20: PASS
- AC24: PASS

## R25 - Later message after a gap (Sub-Task: ST5)
Status: PASS

### Implementation
- After a gap, a later message is still passed to the decoder.
- A delete of an order that never arrived keeps the book reject.

### Evidence
- `Ac22GapRecordsAndStillAppliesTheLaterPacket` applied the later sell after the gap.
- `Ac25MissingOrderAfterAGapKeepsTheBookReject` returned packet status `Applied`, not `Gap` and not `Failed`. The decoder result was `Applied` with book reason `UnknownOrderId`. Both resting orders stayed.

### Acceptance Criteria
- AC22: PASS
- AC25: PASS

## R26 - S1 decoder rules stay (Sub-Task: ST4)
Status: PASS

### Implementation
- Each extracted ITCH message is passed to the existing decoder.
- `include/lob/itch_decoder.hpp` and `src/itch_decoder.cpp` have no diff.

### Evidence
- `Ac21FirstPacketAppliesItsItchMessage` returned decoder status `Applied` and book sequence `1`.
- `./build/e3_st1_frame` passed 8 tests. `./build/e3_st2_map` passed 9 tests.
- `Ac25MissingOrderAfterAGapKeepsTheBookReject` kept the S1 book-reject result.

### Acceptance Criteria
- AC21: PASS
- AC25: PASS

## R27 - OrderBook stays the oracle (Sub-Task: ST6)
Status: PASS

### Implementation
- The S2 sources do not call `OrderBook` and do not include `order_book.hpp`.

### Evidence
- `include/lob/mold_udp64_receiver.hpp` and `src/mold_udp64_receiver.cpp` contain no `OrderBook` name.
- `include/lob/order_book.hpp` and `src/order_book.cpp` have no diff.

### Acceptance Criteria
- AC28: PASS

## R28 - Later pipeline pieces stay out (Sub-Task: ST6)
Status: PASS

### Implementation
- S2 adds no SPSC queue, no second thread, and no core pin.

### Evidence
- The S2 sources contain no thread, SPSC, or core-pin name.
- Live receive uses one POSIX UDP socket on the caller thread.

### Acceptance Criteria
- AC29: PASS

## E3-S2 story status
PASS

R17 through R28 passed. AC19 through AC31 passed. No executed S2 check failed.

## E3-S3 verification on 27 Dec 2026

This section records `/verify` ST7, `/verify` ST8, and `/verify` ST9. ST7, ST8, and ST9 are implemented. The commands below ran in the open project folder after the S3 sources there matched the session sources. The specification stayed `APPROVED` and was not edited. At that run, E3-S1 R9 and AC7 were UNVERIFIED.

Commands on 27 Dec 2026, in the open project folder:

- `cmake --build build` of `e3_st8_wait`, `e3_st7_queue`, `e3_st6_udp`, `e3_st5_gap`, `e3_st4_mold`, `e3_st3_file`, `e3_st2_map`, `e3_st1_frame`, `st2_rest`, and `lob`. `lob` and `e3_st8_wait` compiled with `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror` and no `-fsanitize`. `LOB_SANITIZE=OFF`.
- `./build/e3_st7_queue` passed 6 tests: `Ac32NewQueueIsEmpty`, `Ac33BadCapacityCreatesNoQueue`, `Ac34AddCrossesTheQueue`, `Ac35CancelCrossesTheQueue`, `Ac36ModifyCrossesTheQueue`, and `Ac43FullAndEmptyReports`.
- `./build/e3_st8_wait` passed 3 tests: `Ac37CommandsLeaveInOfferOrder`, `Ac38FullQueueWaitsAndDropsNothing`, and `Ac39WorkedTrace`.
- `./build/e3_st1_frame` passed 8 tests. `./build/e3_st2_map` passed 9 tests. `./build/e3_st3_file` passed 1 test. `./build/e3_st4_mold` passed 5 tests. `./build/e3_st5_gap` passed 5 tests. `./build/e3_st6_udp` passed 1 test. `./build/st2_rest` passed 5 tests.
- `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3|e3_st4|e3_st5|e3_st6|e3_st7|e3_st8'` passed 8 of 8.
- `src/spsc_queue.cpp` loads the opposite index with `memory_order_acquire` and stores the published index with `memory_order_release`. The slot index uses `mask_`, which is capacity minus one.
- `include/lob/spsc_queue.hpp` and `src/spsc_queue.cpp` contain no `OrderBook` or `PooledOrderBook` name, and they start no thread and pin no core. `offer` waits with a short sleep.
- `include/lob/order_book.hpp`, `src/order_book.cpp`, `include/lob/pooled_order_book.hpp`, `src/pooled_order_book.cpp`, `include/lob/itch_decoder.hpp`, and `src/itch_decoder.cpp` have no diff.
- The session worktree has no `build/` directory.

## R29 - SpscQueue owns the ring (Sub-Task: ST7)
Status: PASS

### Implementation
- `include/lob/spsc_queue.hpp`
- `src/spsc_queue.cpp`
- `SpscQueue::create` builds the ring. The queue does not call the book.

### Evidence
- `Ac32NewQueueIsEmpty` constructed capacity `4`.
- The queue sources include no book header.

### Acceptance Criteria
- AC32: PASS

## R30 - Capacity is a power of two (Sub-Task: ST7)
Status: PASS

### Evidence
- `Ac33BadCapacityCreatesNoQueue` returned no queue for capacity `0` and capacity `3`.
- `Ac39WorkedTrace` also returned no queue for capacity `3`.

### Acceptance Criteria
- AC33: PASS

## R31 - One translated command per slot (Sub-Task: ST7)
Status: PASS

### Evidence
- `Ac34AddCrossesTheQueue` took buy `#1` at `100` for `10` with `GTC`.
- `Ac35CancelCrossesTheQueue` took cancel of `#1`.
- `Ac36ModifyCrossesTheQueue` took modify of `#1` to price `101` and quantity `8`.

### Acceptance Criteria
- AC34: PASS
- AC35: PASS
- AC36: PASS

## R32 - Producer writes and consumer reads (Sub-Task: ST8)
Status: PASS

### Implementation
- `offer` writes the slot, then stores the producer index with `release`.
- `take` loads the producer index with `acquire` before reading the slot, then stores the consumer index with `release`.

### Evidence
- `Ac34AddCrossesTheQueue` returned the offered add.
- `Ac38FullQueueWaitsAndDropsNothing` took `#1`, then `#2`, `#3`, `#4`, and `#5` after the ring wrapped.

### Acceptance Criteria
- AC34: PASS
- AC38: PASS

## R33 - Empty take (Sub-Task: ST7)
Status: PASS

### Evidence
- `Ac32NewQueueIsEmpty` returned no command from the empty queue, and the queue stayed empty.
- `Ac39WorkedTrace` step 1 returned no command.

### Acceptance Criteria
- AC32: PASS
- AC39: PASS

## R34 - Offer and take keep the command (Sub-Task: ST8)
Status: PASS

### Evidence
- `Ac37CommandsLeaveInOfferOrder` took the add, then the cancel.
- `Ac34AddCrossesTheQueue`, `Ac35CancelCrossesTheQueue`, and `Ac36ModifyCrossesTheQueue` returned the offered fields.

### Acceptance Criteria
- AC34: PASS
- AC35: PASS
- AC36: PASS
- AC37: PASS

## R35 - Full queue waits (Sub-Task: ST8)
Status: PASS

### Evidence
- `Ac38FullQueueWaitsAndDropsNothing` filled capacity `4`. The fifth offer had not completed after 20 milliseconds while the queue stayed full. After the take of `#1`, the fifth offer completed. The later takes returned `#2`, `#3`, `#4`, and `#5`.

### Acceptance Criteria
- AC38: PASS
- AC39: PASS

## R36 - Worked trace capacity (Sub-Task: ST8)
Status: PASS

### Evidence
- `Ac39WorkedTrace` used capacity `4` and passed steps 1 through 6.

### Acceptance Criteria
- AC39: PASS

## R37 - OrderBook stays the oracle (Sub-Task: ST9)
Status: PASS

### Evidence
- The S3 sources contain no `OrderBook` name.
- `include/lob/order_book.hpp` and `src/order_book.cpp` have no diff.

### Acceptance Criteria
- AC40: PASS

## R38 - Later pipeline pieces stay out (Sub-Task: ST9)
Status: PASS

### Evidence
- The queue sources start no thread and pin no core.
- The ST8 test starts one producer thread only to observe the full-queue wait.

### Acceptance Criteria
- AC41: PASS

## R39 - S1 and S2 rules stay (Sub-Task: ST9)
Status: PASS

### Evidence
- `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3|e3_st4|e3_st5|e3_st6'` passed as part of the 8 of 8 run.
- The decoder sources have no diff.

### Acceptance Criteria
- AC42: PASS

## R40 - Queue reports empty and full (Sub-Task: ST7)
Status: PASS

### Evidence
- `Ac32NewQueueIsEmpty` reported empty and not full.
- `Ac43FullAndEmptyReports` reported full after four offers, neither empty nor full after one take, and empty after the remaining commands were taken.

### Acceptance Criteria
- AC32: PASS
- AC43: PASS

## E3-S3 story status
PASS

R29 through R40 passed. AC32 through AC43 passed. No executed S3 check failed.


## E3-S4 verification on 27 Dec 2026

This section records `/verify` ST10, `/verify` ST11, and `/verify` ST12. ST10, ST11, and ST12 are implemented. The commands below ran in the open project folder after the S4 sources there matched the session sources. The specification stayed `APPROVED` and was not edited. At that run, E3-S1 R9 and AC7 were UNVERIFIED.

Commands on 27 Dec 2026, in the open project folder:

- `cmake --build build` of `e3_st10_pin`, `e3_st11_apply`, `e3_st12_live`, `e3_st1_frame`, `e3_st2_map`, `e3_st3_file`, `e3_st4_mold`, `e3_st5_gap`, `e3_st6_udp`, `e3_st7_queue`, `e3_st8_wait`, `st2_rest`, and `lob`. `lob` compiled with `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror` and no `-fsanitize`. `LOB_SANITIZE=OFF`.
- `./build/e3_st10_pin` passed 3 tests: `Ac44BadCapacityStartsNoPipeline`, `Ac50EachThreadIsPinnedToItsCore`, and `Ac51StopJoinsBothThreads`.
- `./build/e3_st11_apply` passed 9 tests: `Ac45BufferAddRestsThroughThePipeline`, `Ac46FilePacketsMatchBufferPackets`, `Ac47GapRecordsAndStillAppliesTheLaterPacket`, `Ac48ShortPacketIsBadPacket`, `Ac49ExecuteReducesOnTheMatcher`, `Ac55InvalidSideIsNotApplied`, `Ac56EmptyBufferLeavesTheBook`, `Ac57FullQueueDropsNothing`, and `Ac58WorkedTrace`.
- `./build/e3_st12_live` passed 1 test: `Ac52LiveDatagramUsesThePipelineRules`.
- `./build/e3_st1_frame` passed 8 tests. `./build/e3_st2_map` passed 9 tests. `./build/e3_st3_file` passed 1 test. `./build/e3_st4_mold` passed 5 tests. `./build/e3_st5_gap` passed 5 tests. `./build/e3_st6_udp` passed 1 test. `./build/e3_st7_queue` passed 6 tests. `./build/e3_st8_wait` passed 3 tests. `./build/st2_rest` passed 5 tests.
- `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3|e3_st4|e3_st5|e3_st6|e3_st7|e3_st8|e3_st10|e3_st11|e3_st12'` passed 11 of 11.
- `src/itch_pipeline.cpp` calls `pthread_setaffinity_np` and starts the matcher thread and the ingress thread.
- `include/lob/itch_pipeline.hpp` and `src/itch_pipeline.cpp` contain no `OrderBook` name.
- `include/lob/order_book.hpp`, `src/order_book.cpp`, `include/lob/pooled_order_book.hpp`, and `src/pooled_order_book.cpp` have no diff.
- The session worktree has no `build/` directory.

## R41 - ItchPipeline owns the two threads (Sub-Task: ST10)
Status: PASS

### Implementation
- `include/lob/itch_pipeline.hpp`
- `src/itch_pipeline.cpp`
- `ItchPipeline` stores the caller book, the symbol, the capacity, and the two cores.

### Evidence
- `Ac44BadCapacityStartsNoPipeline` constructed the pipeline with `create(4, 5, 90, 110, Direct)` and symbol `S`.

### Acceptance Criteria
- AC44: PASS

## R42 - Capacity and cores (Sub-Task: ST10)
Status: PASS

### Implementation
- Capacity `3` creates no queue, so `start_buffer` returns false.

### Evidence
- `Ac44BadCapacityStartsNoPipeline` left the book empty, and the next book add used sequence `1`.

### Acceptance Criteria
- AC44: PASS

## R43 - Buffer, file, or live UDP (Sub-Task: ST11)
Status: PASS

### Implementation
- The pipeline accepts a packet buffer, a packet file, or live UDP after `bind_multicast`.

### Evidence
- `Ac45BufferAddRestsThroughThePipeline` rested `#1`.
- `Ac46FilePacketsMatchBufferPackets` matched the file and buffer books, and a missing file returned `IoError`.
- `Ac52LiveDatagramUsesThePipelineRules` rested `#1` from group `239.255.42.99` on `127.0.0.1`.
- `Ac56EmptyBufferLeavesTheBook` returned no packet results.

### Acceptance Criteria
- AC45: PASS
- AC46: PASS
- AC52: PASS
- AC56: PASS

## R44 - Ingress translates and does not write the book (Sub-Task: ST11)
Status: PASS

### Implementation
- Ingress offers translated commands. Book writes are in `apply_command`, which the matcher thread calls.

### Evidence
- `Ac45BufferAddRestsThroughThePipeline` observed `#1` resting with remaining `10` after `stop`.

### Acceptance Criteria
- AC45: PASS

## R45 - Matcher applies the commands (Sub-Task: ST11)
Status: PASS

### Implementation
- The matcher applies add, cancel, modify, and reduce on `PooledOrderBook`.

### Evidence
- `Ac45BufferAddRestsThroughThePipeline` and `Ac57FullQueueDropsNothing` observed the resting orders after `stop`.

### Acceptance Criteria
- AC45: PASS
- AC57: PASS

## R46 - Reduce stays on the matcher (Sub-Task: ST11)
Status: PASS

### Implementation
- `E`, `C`, and `X` cross the queue as `Reduce`. The matcher looks up remaining quantity.

### Evidence
- `Ac49ExecuteReducesOnTheMatcher` left `#1` resting with remaining `6` after executed shares `4`.

### Acceptance Criteria
- AC49: PASS

## R47 - Gap records and continues (Sub-Task: ST11)
Status: PASS

### Implementation
- A sequence ahead of the expected sequence records `Gap` and still offers the later messages.

### Evidence
- `Ac47GapRecordsAndStillAppliesTheLaterPacket` recorded `Gap` and rested `#1` and `#2`.

### Acceptance Criteria
- AC47: PASS

## R48 - Bad message leaves the book unchanged (Sub-Task: ST11)
Status: PASS

### Implementation
- A short packet is `BadPacket`. An invalid side is `Failed` `InvalidSide` and is not offered.

### Evidence
- `Ac48ShortPacketIsBadPacket` left the book empty.
- `Ac55InvalidSideIsNotApplied` left the book empty and reported `InvalidSide`.

### Acceptance Criteria
- AC48: PASS
- AC55: PASS

## R49 - Start, drain, and join (Sub-Task: ST10)
Status: PASS

### Implementation
- `start` launches the ingress thread and the matcher thread. `stop` joins both.

### Evidence
- `Ac51StopJoinsBothThreads` observed `joined()` after `stop`.
- `Ac45BufferAddRestsThroughThePipeline` read the book after `stop`.

### Acceptance Criteria
- AC45: PASS
- AC51: PASS

## R50 - Each thread is pinned (Sub-Task: ST10)
Status: PASS

### Implementation
- Each thread calls `pthread_setaffinity_np` and records the affinity it observed.

### Evidence
- `Ac50EachThreadIsPinnedToItsCore` observed ingress only on core `0` and the matcher only on core `1`.

### Acceptance Criteria
- AC50: PASS

## R51 - Exactly two threads (Sub-Task: ST10)
Status: PASS

### Implementation
- `start_threads` starts only the matcher thread and the ingress thread.

### Evidence
- Source inspection found those two `std::thread` members.
- `Ac50EachThreadIsPinnedToItsCore` ran with both threads pinned.

### Acceptance Criteria
- AC50: PASS

## R52 - OrderBook stays the oracle (Sub-Task: ST12)
Status: PASS

### Implementation
- The pipeline sources do not call `OrderBook`.

### Evidence
- `include/lob/itch_pipeline.hpp` and `src/itch_pipeline.cpp` contain no `OrderBook` name.
- `include/lob/order_book.hpp` and `src/order_book.cpp` have no diff.

### Acceptance Criteria
- AC53: PASS

## R53 - Earlier rules stay (Sub-Task: ST12)
Status: PASS

### Implementation
- S4 did not change the decoder or the MoldUDP64 receiver sources.

### Evidence
- The S1, S2, and S3 tests passed in the S4 verify run.

### Acceptance Criteria
- AC54: PASS

## R54 - Worked trace (Sub-Task: ST11)
Status: PASS

### Implementation
- The worked trace uses the R54 book, symbol, capacity, and cores.

### Evidence
- `Ac58WorkedTrace` pinned both threads, rested `#1`, recorded the gap and rested `#2`, rejected the short packet, and joined both threads.

### Acceptance Criteria
- AC58: PASS

## E3-S4 story status
PASS

R41 through R54 passed. AC44 through AC58 passed. No executed S4 check failed.


## E3-S5 verification on 27 Dec 2026

This section records `/verify` ST13 and `/verify` ST14. ST13 and ST14 are implemented. The commands below ran in the open project folder. The specification stayed `APPROVED` and was not edited. At that run, E3-S1 R9 and AC7 were UNVERIFIED.

Commands on 27 Dec 2026, in the open project folder:

- The Debug rebuild used `LOB_SANITIZE=OFF`. `lob` compiled with `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror` and no `-fsanitize`.
- `./build/e3_st13_suite` passed 4 tests: `Ac59SuiteRestsACraftedAdd`, `Ac60SuiteGapContinues`, `Ac61SuiteBadPacketLeavesTheBook`, and `Ac68WorkedTrace`.
- Debug `ctest --test-dir build -R 'e3_st1|e3_st2|e3_st3|e3_st4|e3_st5|e3_st6|e3_st7|e3_st8|e3_st10|e3_st11|e3_st12|e3_st13'` passed 12 of 12.
- The sanitizer rebuild in `build-san/` used `LOB_SANITIZE=ON` and `-fsanitize=address,undefined -fno-sanitize-recover=undefined`.
- `./build-san/e3_st13_suite` passed 4 tests and printed no sanitizer report.
- Sanitizer `ctest --test-dir build-san -R 'e3_st1|e3_st2|e3_st3|e3_st4|e3_st5|e3_st6|e3_st7|e3_st8|e3_st10|e3_st11|e3_st12|e3_st13'` passed 12 of 12, with no sanitizer report.
- `./build/e3_st1_frame --gtest_filter=E3St1Frame.Ac7TruncatedStopsTheBuffer` passed. `tests/e3_st1_frame.cpp` still resizes the `A` message to 20 bytes and does not append a later complete message.
- `CMakeLists.txt` contains no benchmark target.
- `tests/e3_st13_suite.cpp` uses `PooledOrderBook` and does not name `OrderBook`.
- The session worktree has no `build/` directory.

## R55 - Crafted pipeline suite (Sub-Task: ST13)
Status: PASS

### Implementation
- `tests/e3_st13_suite.cpp`
- The suite feeds crafted packets through `ItchPipeline`.

### Evidence
- `Ac59SuiteRestsACraftedAdd` rested `#1` with remaining `10`.

### Acceptance Criteria
- AC59: PASS

## R56 - Gap continues in the suite (Sub-Task: ST13)
Status: PASS

### Evidence
- `Ac60SuiteGapContinues` recorded `Gap` and rested `#1` and `#2`.

### Acceptance Criteria
- AC60: PASS

## R57 - Bad message stays unapplied (Sub-Task: ST13)
Status: PASS

### Evidence
- `Ac61SuiteBadPacketLeavesTheBook` reported `Failed` and left the book empty.

### Acceptance Criteria
- AC61: PASS

## R58 - Debug build runs the suite (Sub-Task: ST14)
Status: PASS

### Evidence
- `./build/e3_st13_suite` passed 4 tests.

### Acceptance Criteria
- AC62: PASS

## R59 - Sanitizer build runs the suite (Sub-Task: ST14)
Status: PASS

### Evidence
- `./build-san/e3_st13_suite` passed 4 tests and printed no sanitizer report.

### Acceptance Criteria
- AC63: PASS

## R60 - Earlier tests stay (Sub-Task: ST14)
Status: PASS

### Evidence
- Debug and sanitizer ctest of the Epic 3 tests passed 12 of 12.

### Acceptance Criteria
- AC64: PASS

## R61 - No benchmark (Sub-Task: ST14)
Status: PASS

### Evidence
- `CMakeLists.txt` contains no benchmark target.

### Acceptance Criteria
- AC65: PASS

## R62 - OrderBook stays the oracle (Sub-Task: ST14)
Status: PASS

### Evidence
- `tests/e3_st13_suite.cpp` does not name `OrderBook`.
- `include/lob/order_book.hpp` and `src/order_book.cpp` have no S5 diff.

### Acceptance Criteria
- AC66: PASS

## R63 - AC7 is not weakened (Sub-Task: ST14)
Status: PASS

### Evidence
- `Ac7TruncatedStopsTheBuffer` still resizes the `A` message to 20 bytes and does not append a later complete message.
- The 27 Dec 2026 S5 run left E3-S1 R9 and AC7 UNVERIFIED. The 1 Jan 2027 `/verify` against the approved text rechecked AC67 and is recorded below.

### Acceptance Criteria
- AC67: PASS

## R64 - Worked trace (Sub-Task: ST13)
Status: PASS

### Evidence
- `Ac68WorkedTrace` rested `#1`, recorded the gap and rested `#2`, and left the bad-packet book unchanged.
- The sanitizer build ran the same cases.

### Acceptance Criteria
- AC68: PASS

## E3-S5 story status
PASS

R55 through R64 passed. AC59 through AC68 passed. No executed S5 check failed. The 27 Dec 2026 combined record stayed UNVERIFIED because E3-S1 R9 and AC7 were then UNVERIFIED.

# Final Status
PASS

## Issues
- The bullets below are the earlier UNVERIFIED history. The current result is the 1 Jan 2027 `/verify` section. R9 and AC7 are PASS against the approved text. No current issue remains.
- AC7 says a later complete message in the same truncated buffer is not decoded. The executed truncated buffer ended at 20 bytes, so that later message was not present. AC7 stays UNVERIFIED.
- R9 stays UNVERIFIED because the truncated stop was not observed with later bytes in the same buffer.
- On 26 Dec 2026 a later probe tried the AC7 later-message sentence. A 20-byte buffer starting with `A` returned `Failed` `Truncated`, and the book stayed empty. The same 20-byte prefix followed by a complete `A` for `#2` was 56 bytes, with 55 bytes after the type byte. That buffer is not the AC7 precondition of fewer than 35 more bytes. The decoder returned `Skipped` and then `UnknownType`. `#2` was not resting. A 35-byte prefix followed by the same later `A` returned `Applied` at sequence `1`, then `UnknownType`. The later-message sentence still was not executed on a buffer that meets the AC7 length precondition.
- No executed check failed. Story close-out does not start while verification is UNVERIFIED.
- On 27 Dec 2026 the user asked to close E3-S1 and to start E3-S2 and E3-S3. That close-out publishes the implemented decoder. It does not change this record from UNVERIFIED, and it does not mark AC7 or R9 PASS.
- On 27 Dec 2026 `/verify` ST4, ST5, and ST6 passed R17 through R28 and AC19 through AC31. The combined specification record stays UNVERIFIED because E3-S1 R9 and AC7 remain UNVERIFIED. That S2 pass does not mark E3-S1 PASS.
- On 27 Dec 2026 `/verify` ST7, ST8, and ST9 passed R29 through R40 and AC32 through AC43. The combined specification record stays UNVERIFIED because E3-S1 R9 and AC7 remain UNVERIFIED. That S3 pass does not mark E3-S1 PASS.
- On 27 Dec 2026 `/verify` ST10, ST11, and ST12 passed R41 through R54 and AC44 through AC58. The combined specification record stays UNVERIFIED because E3-S1 R9 and AC7 remain UNVERIFIED. That S4 pass does not mark E3-S1 PASS.
- On 27 Dec 2026 `/verify` ST13 and ST14 passed R55 through R64 and AC59 through AC68. The E3-S5 story status is PASS. The combined specification record stays UNVERIFIED because E3-S1 R9 and AC7 remain UNVERIFIED. That S5 pass does not mark E3-S1 PASS.
- On 1 Jan 2027 the leftover later-message sentence was checked again. A 20-byte buffer starting with `A` returned one `Failed` `Truncated` result and left the book empty. A 35-byte buffer starting with `A` returned `Failed` `Truncated` and left the book empty. The same 20-byte prefix followed by a complete `A` for `#2` was 56 bytes, so it no longer met the AC7 length precondition. The decoder returned `Skipped` and then `UnknownType`. `#2` was not resting. A complete `A` followed by a 20-byte tail returned `Applied`, then `Truncated`. `#1` rested and `#2` did not. A complete `A`, a 20-byte truncated prefix, and a later complete `A` returned `Applied`, `Skipped`, and `UnknownType`. The later bytes filled the truncated length, so the decoder never saw `Truncated`. `Truncated` occurs only when the buffer ends, so a later complete message cannot exist after `Truncated` in the same buffer. `./build/e3_st1_frame` passed `Ac7TruncatedStopsTheBuffer` and `Ac8UnknownTypeStopsTheBuffer`. No executed check failed. R9 and AC7 stay UNVERIFIED. On 1 Jan 2027 the user approved the edited specification with the message "ok approve that". That approval does not mark R9 or AC7 PASS. A later `/verify` against the approved text has not been run.

## 1 Jan 2027 `/verify` of the approved R9 and AC7 text
The specification is `APPROVED`. The later-message sentence of AC7 is discarded. This run verified the approved sentences: a truncated `A` fails, the book stays unchanged, and decoding stops because the buffer has ended.

The open-folder sources matched the session sources for `include/lob/itch_decoder.hpp`, `src/itch_decoder.cpp`, `tests/e3_st1_frame.cpp`, `specify/limit_order_book_itch_spec.md`, and `CMakeLists.txt`. The session worktree had no `build/` and no `build-san/`.

- Debug `e3_st1_frame` flags were `-g -std=c++20 -Wall -Wextra -Wpedantic -Wshadow -Werror`. Sanitizer flags added `-fsanitize=address,undefined -fno-sanitize-recover=undefined`.
- `cmake --build` of the Epic 3 targets in `build/` and `build-san/` finished.
- Debug `ctest` `e3_st1` through `e3_st8` and `e3_st10` through `e3_st13` passed 12 of 12. The sanitizer run passed the same 12 of 12, with no sanitizer report.
- `./build/e3_st1_frame` passed 8 tests, including `Ac7TruncatedStopsTheBuffer`, `Ac8UnknownTypeStopsTheBuffer`, and `Ac9InvalidSideContinuesAndAppliesTheNextAdd`. `./build-san/e3_st1_frame` passed the same 8 tests.
- `tests/e3_st1_frame.cpp` `Ac7TruncatedStopsTheBuffer` still builds an `A`, resizes it to 20 bytes, and does not append a later complete message. The test expects one result, `Failed` `Truncated`, and `0` resting orders.

Probe compiled against the open-folder Debug library, and again against the sanitizer library. Both probes printed the same results and exited `0`:
- A 20-byte buffer starting with `A` has 19 bytes after the type byte, which is fewer than 35. `decode_buffer` returned one result, `Failed` `Truncated`. The book stayed empty. `find_order` of `#1` was empty. The next direct add used sequence `1`.
- A 35-byte buffer starting with `A` has 34 bytes after the type byte. The result was one `Failed` `Truncated`. The book stayed empty.
- A complete `A` for `#1` was `Applied` at sequence `1` and `#1` rested with remaining `10`. A later 20-byte buffer starting with `A` returned one `Failed` `Truncated`. `#1` still rested with remaining `10`. `#2` was not resting. The next direct add used sequence `2`.
- A buffer whose first byte is `Z`, followed by a complete `A` for `#1`, returned one result, `Failed` `UnknownType`. `#1` was not resting.
- An `A` whose side byte is `X`, followed by a valid `A` for `#2`, returned `Failed` `InvalidSide` and then `Applied` at sequence `1`. `#2` rested. `#1` was not resting.

R9 passed. AC7 passed. R63 and AC67 passed against the approved text: the AC7 test still uses a truncated `A` buffer and does not append a later complete message, and the discarded later-message sentence is not required. R1 through R64 and AC1 through AC68 are PASS. No executed check failed. The specification stayed `APPROVED` and was not edited. Story close-out did not start. Nothing was committed or pushed.

## Traceability
- R1 -> ST1 -> plan R1 -> `ItchDecoder` -> `Ac1EmptyBufferLeavesSequenceOne` -> AC1 -> PASS
- R2 -> ST1 -> plan R2 -> file and buffer decode -> AC1, AC2, and the file probe -> PASS
- R3 -> ST1 -> plan R3 -> length table and big-endian reads -> AC6 PASS, AC7 PASS -> PASS
- R5 -> ST1 -> plan R5 -> symbol filter -> AC5 -> PASS
- R6 -> ST1 -> plan R6 -> unnamed type skip -> AC6 -> PASS
- R8 -> ST1 -> plan R8 -> one result per message -> AC5, AC9, and `ValidAddIsApplied` -> PASS
- R9 -> ST1 -> plan R9 -> decoder failures -> AC7 PASS, AC8 PASS, AC9 PASS -> PASS
- R10 -> ST1 -> plan R10 -> continue after `InvalidSide` -> AC9 -> PASS
- R16 -> ST1 -> plan R16 -> no later pipeline pieces -> AC18 -> PASS
- R4 -> ST2 -> plan R4 -> named offsets -> AC3, AC4, AC12 -> PASS
- R7 -> ST2 -> plan R7 -> command mapping -> AC3, AC4, AC10, AC11, AC13 -> PASS
- R11 -> ST2 -> plan R11 -> book reject stays Applied -> AC14, AC15 -> PASS
- R12 -> ST2 -> plan R12 -> book sequence -> AC3, AC14 -> PASS
- R13 -> ST2 -> plan R13 -> existing book rules -> AC10, AC14 -> PASS
- R14 -> ST2 -> plan R14 -> worked trace -> AC14 -> PASS
- R15 -> ST3 -> plan R15 -> `OrderBook` not fed -> AC16, AC17 -> PASS
- R17 -> ST4 -> plan R17 -> `MoldUdp64Receiver` -> `Ac19EmptyPacketBufferLeavesTheBook` -> AC19 -> PASS
- R18 -> ST4 -> plan R18 -> file and packet buffer -> AC19, AC20, AC26 -> PASS
- R19 -> ST6 -> plan R19 -> POSIX multicast -> `Ac27LiveDatagramUsesThePacketRules` -> AC27 -> PASS
- R20 -> ST4 -> plan R20 -> packet layout -> AC21, AC31 -> PASS
- R21 -> ST4 -> plan R21 -> expected sequence -> AC21, AC30, AC31 -> PASS
- R22 -> ST5 -> plan R22 -> gap records and continues -> AC22 -> PASS
- R23 -> ST5 -> plan R23 -> skip duplicate and older -> AC23 -> PASS
- R24 -> ST5 -> plan R24 -> bad packet and missing file -> AC20, AC24, and the R24 probe -> PASS
- R25 -> ST5 -> plan R25 -> later message after a gap -> AC22, AC25 -> PASS
- R26 -> ST4 -> plan R26 -> S1 decoder rules stay -> AC21, AC25 -> PASS
- R27 -> ST6 -> plan R27 -> `OrderBook` not fed -> AC28 -> PASS
- R28 -> ST6 -> plan R28 -> no SPSC, thread, or pin -> AC29 -> PASS
- R29 -> ST7 -> plan R29 -> `SpscQueue` -> `Ac32NewQueueIsEmpty` -> AC32 -> PASS
- R30 -> ST7 -> plan R30 -> power-of-two capacity -> AC33 -> PASS
- R31 -> ST7 -> plan R31 -> one command per slot -> AC34, AC35, AC36 -> PASS
- R32 -> ST8 -> plan R32 -> `acquire` and `release` -> AC34, AC38 -> PASS
- R33 -> ST7 -> plan R33 -> empty take -> AC32, AC39 -> PASS
- R34 -> ST8 -> plan R34 -> offer and take -> AC34, AC35, AC36, AC37 -> PASS
- R35 -> ST8 -> plan R35 -> full queue waits -> AC38, AC39 -> PASS
- R36 -> ST8 -> plan R36 -> worked trace -> AC39 -> PASS
- R37 -> ST9 -> plan R37 -> `OrderBook` not fed -> AC40 -> PASS
- R38 -> ST9 -> plan R38 -> no pipeline thread or pin -> AC41 -> PASS
- R39 -> ST9 -> plan R39 -> S1 and S2 tests still pass -> AC42 -> PASS
- R40 -> ST7 -> plan R40 -> empty and full reports -> AC32, AC43 -> PASS
