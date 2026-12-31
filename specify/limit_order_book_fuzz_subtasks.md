# Sub-Tasks: E5-S1 Differential Fuzzer, E5-S2 ITCH Replay, and E5-S3 rdtscp Benchmarks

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

### ST5 - Fence, samples, and percentile report
- **Parent Story:** S3
- **Grouped Requirements:** R25, R26, R27, R28, R29
- **Linked Acceptance Criteria:** AC25, AC26, AC27, AC28, AC29
- **Deliverable Summary:** `bench` measures add, cancel, and modify on the S1 book shape. Each timed command uses the `rdtscp` fence. Each operation discards 1,000 warmup commands and reports p50, p99, and p99.9 from 10,000 samples. No latency bound is applied.
- **Dependencies:** ST4

### ST6 - Command line, timer failure, and the S3 boundary
- **Parent Story:** S3
- **Grouped Requirements:** R30, R31, R32, R33, R34, R35
- **Linked Acceptance Criteria:** AC30, AC31, AC32, AC33, AC34, AC35
- **Deliverable Summary:** `bench` exits `0` after the report. A missing timer or an unknown argument exits `1`. The recorded measurement is the Debug build. `OrderBook` stays unchanged. S1 and S2 still pass. `perf stat` stays later.
- **Dependencies:** ST5
