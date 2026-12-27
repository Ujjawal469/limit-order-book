# Implementation Plan: E3-S1 ITCH Decoder

## Scope
- Specification: `specify/limit_order_book_itch_spec.md` (`APPROVED`)
- Sub-Tasks: `specify/limit_order_book_itch_subtasks.md`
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
