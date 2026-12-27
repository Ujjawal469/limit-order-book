# Verification: E3-S1 ITCH Decoder, ST1, ST2, and ST3

This record includes `/verify` ST1, `/verify` ST2, and `/verify` ST3 on 26 Dec 2026. ST1, ST2, and ST3 are implemented. The commands below ran in the open project folder after the ST1 sources there matched the session sources. The specification stayed `APPROVED` and was not edited.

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
- AC7: UNVERIFIED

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
Status: UNVERIFIED

### Implementation
- A short message returns `Truncated` and stops the buffer.
- A type outside the table returns `UnknownType` and stops the buffer.
- An `A` or `F` with a side other than `B` or `S` returns `InvalidSide` and continues.

### Evidence
- `Ac7TruncatedStopsTheBuffer` returned `Truncated` and left the book empty. That buffer ended at 20 bytes, so a later complete message in the same buffer was not present.
- `Ac8UnknownTypeStopsTheBuffer` returned `UnknownType`. The later `A` was not decoded. The book stayed empty.
- `Ac9InvalidSideContinuesAndAppliesTheNextAdd` returned `InvalidSide`, then applied `#2`. `#1` was not resting.

### Acceptance Criteria
- AC7: UNVERIFIED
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

# Final Status
UNVERIFIED

## Issues
- AC7 says a later complete message in the same truncated buffer is not decoded. The executed truncated buffer ended at 20 bytes, so that later message was not present. AC7 stays UNVERIFIED.
- R9 stays UNVERIFIED because the truncated stop was not observed with later bytes in the same buffer.
- On 26 Dec 2026 a later probe tried the AC7 later-message sentence. A 20-byte buffer starting with `A` returned `Failed` `Truncated`, and the book stayed empty. The same 20-byte prefix followed by a complete `A` for `#2` was 56 bytes, with 55 bytes after the type byte. That buffer is not the AC7 precondition of fewer than 35 more bytes. The decoder returned `Skipped` and then `UnknownType`. `#2` was not resting. A 35-byte prefix followed by the same later `A` returned `Applied` at sequence `1`, then `UnknownType`. The later-message sentence still was not executed on a buffer that meets the AC7 length precondition.
- No executed check failed. Story close-out does not start while verification is UNVERIFIED.
- On 27 Dec 2026 the user asked to close E3-S1 and to start E3-S2 and E3-S3. That close-out publishes the implemented decoder. It does not change this record from UNVERIFIED, and it does not mark AC7 or R9 PASS.

## Traceability
- R1 -> ST1 -> plan R1 -> `ItchDecoder` -> `Ac1EmptyBufferLeavesSequenceOne` -> AC1 -> PASS
- R2 -> ST1 -> plan R2 -> file and buffer decode -> AC1, AC2, and the file probe -> PASS
- R3 -> ST1 -> plan R3 -> length table and big-endian reads -> AC6 passed, AC7 UNVERIFIED -> PASS for the executed length sentences
- R5 -> ST1 -> plan R5 -> symbol filter -> AC5 -> PASS
- R6 -> ST1 -> plan R6 -> unnamed type skip -> AC6 -> PASS
- R8 -> ST1 -> plan R8 -> one result per message -> AC5, AC9, and `ValidAddIsApplied` -> PASS
- R9 -> ST1 -> plan R9 -> decoder failures -> AC8 and AC9 passed, AC7 UNVERIFIED -> UNVERIFIED
- R10 -> ST1 -> plan R10 -> continue after `InvalidSide` -> AC9 -> PASS
- R16 -> ST1 -> plan R16 -> no later pipeline pieces -> AC18 -> PASS
- R4 -> ST2 -> plan R4 -> named offsets -> AC3, AC4, AC12 -> PASS
- R7 -> ST2 -> plan R7 -> command mapping -> AC3, AC4, AC10, AC11, AC13 -> PASS
- R11 -> ST2 -> plan R11 -> book reject stays Applied -> AC14, AC15 -> PASS
- R12 -> ST2 -> plan R12 -> book sequence -> AC3, AC14 -> PASS
- R13 -> ST2 -> plan R13 -> existing book rules -> AC10, AC14 -> PASS
- R14 -> ST2 -> plan R14 -> worked trace -> AC14 -> PASS
- R15 -> ST3 -> plan R15 -> `OrderBook` not fed -> AC16, AC17 -> PASS
