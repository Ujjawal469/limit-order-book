# Sub-Tasks: E5-S1 Differential Fuzzer, E5-S2 ITCH Replay, E5-S3 rdtscp Benchmarks, E5-S4 perf stat, and E5-S5 Tests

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

### ST7 - perf stat collection and report
- **Parent Story:** S4
- **Grouped Requirements:** R36, R37, R38, R39
- **Linked Acceptance Criteria:** AC36, AC37, AC38, AC39
- **Deliverable Summary:** `counters` runs the S3 command shapes. R37, R38, R39, AC38, and AC39 are discarded. Successful `perf stat` collection is no longer a required deliverable. AC37 stays the request check.
- **Dependencies:** ST6

### ST8 - Missing collection and the S4 boundary
- **Parent Story:** S4
- **Grouped Requirements:** R40, R41, R42, R43, R44, R45
- **Linked Acceptance Criteria:** AC40, AC41, AC42, AC43, AC44, AC45
- **Deliverable Summary:** A missing collection prints no invented values and exits `0`. An unknown argument exits `1`. The recorded collection is the Debug build. `OrderBook` stays unchanged. Earlier checks still run.
- **Dependencies:** ST7

### ST9 - Combined suite and harness launches
- **Parent Story:** S5
- **Grouped Requirements:** R46, R47, R48, R49
- **Linked Acceptance Criteria:** AC46, AC47, AC48, AC49, AC50
- **Deliverable Summary:** The existing S1 and S2 suites stay. `e5_st5_suite` re-runs the fuzzer checks and the replay checks, then launches `replay`, `bench`, and `counters`. The same programs are also run directly. S5 adds no new command.
- **Dependencies:** ST8

### ST10 - Builds, unweakened checks, and the S5 boundary
- **Parent Story:** S5
- **Grouped Requirements:** R50, R51, R52, R53, R54, R55, R56
- **Linked Acceptance Criteria:** AC51, AC52, AC53, AC54, AC55, AC56
- **Deliverable Summary:** Debug and sanitizer builds run the GoogleTest checks. `bench` and `counters` stay Debug runs. A missing collection prints no invented values and exits `0`. `OrderBook` stays unchanged. Discarded successful-collection ids are not marked `PASS`.
- **Dependencies:** ST9
