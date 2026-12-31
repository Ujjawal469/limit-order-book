# Sub-Tasks: E5-S1 Differential Fuzzer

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
