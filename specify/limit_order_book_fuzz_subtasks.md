# Sub-Tasks: E5-S1 Differential Fuzzer and E5-S2 ITCH Replay

## Epic & Spec Reference
- Epic: `pre-prototype/limit_order_book_fuzz_epic.md`
- Spec: `specify/limit_order_book_fuzz_spec.md`

## Sub-Task Breakdown (Grouped Requirements)

### ST1 - Seeded generation and dual-book commands
- **Parent Story:** S1
- **Grouped Requirements:** R1, R2, R3, R4, R5
- **Linked Acceptance Criteria:** AC1, AC2, AC3, AC4, AC5
- **Deliverable Summary:** Each seed builds a fresh pooled book and a fresh oracle, then applies 64 add, cancel, or modify commands. Shared Epic 1 rejects may appear. Capacity and window rejects are not generated.
- **Dependencies:** None

### ST2 - Comparison, failure output, and both builds
- **Parent Story:** S1
- **Grouped Requirements:** R6, R7, R8, R9, R10, R11, R12
- **Linked Acceptance Criteria:** AC6, AC7, AC8, AC9, AC10, AC11, AC12
- **Deliverable Summary:** After each command the sequence, events, and named queries match. A disagreement prints the seed and the full command sequence, then fails. Debug and sanitizer builds both run the suite. `OrderBook` stays unchanged.
- **Dependencies:** ST1

### ST3 - Synthetic and file replay
- **Parent Story:** S2
- **Grouped Requirements:** R13, R14, R15, R16, R17
- **Linked Acceptance Criteria:** AC13, AC14, AC15, AC16, AC17
- **Deliverable Summary:** The harness replays a seeded synthetic stream and a caller-supplied file through the existing decoder onto the S1 book shape, then reports queries.
- **Dependencies:** ST2

### ST4 - Missing file, decoder failures, and the S2 boundary
- **Parent Story:** S2
- **Grouped Requirements:** R18, R19, R20, R21, R22, R23, R24
- **Linked Acceptance Criteria:** AC18, AC19, AC20, AC21, AC22, AC23, AC24
- **Deliverable Summary:** A missing file reports `IoError` and leaves the book unchanged. Existing decoder failures and skips stay. Both builds run the S2 tests. S1 still passes. `OrderBook` stays unchanged.
- **Dependencies:** ST3
