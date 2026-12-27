# Sub-Tasks: E3-S1 ITCH Decoder

## Epic & Spec Reference
- Epic: `pre-prototype/limit_order_book_itch_epic.md`
- Spec: `specify/limit_order_book_itch_spec.md`

## Sub-Task Breakdown (Grouped Requirements)

### ST1 - Frame messages, skip, and report decoder failures
- **Parent Story:** S1
- **Grouped Requirements:** R1, R2, R3, R5, R6, R8, R9, R10, R16
- **Linked Acceptance Criteria:** AC1, AC2, AC5, AC6, AC7, AC8, AC9, AC18
- **Deliverable Summary:** `ItchDecoder` reads a file or a buffer, uses the type byte to find each message length, skips another symbol and a standard unnamed type, and reports `IoError`, `Truncated`, `UnknownType`, and `InvalidSide`. A truncated or unknown type stops that buffer. An invalid side continues.
- **Dependencies:** None

### ST2 - Translate named messages and apply them to PooledOrderBook
- **Parent Story:** S1
- **Grouped Requirements:** R4, R7, R11, R12, R13, R14
- **Linked Acceptance Criteria:** AC3, AC4, AC10, AC11, AC12, AC13, AC14, AC15
- **Deliverable Summary:** `A` and `F` become GTC adds. `D` becomes cancel. `X`, `E`, and `C` reduce remaining quantity or cancel. `U` modifies the original order id. A book reject keeps the book reason and is not a decoder failure.
- **Dependencies:** ST1

### ST3 - File input, oracle boundary, and the worked trace
- **Parent Story:** S1
- **Grouped Requirements:** R2, R14, R15
- **Linked Acceptance Criteria:** AC14, AC16, AC17
- **Deliverable Summary:** A file and a buffer of the same bytes produce the same result. The worked trace holds. `OrderBook` is not fed and is not modified.
- **Dependencies:** ST2
