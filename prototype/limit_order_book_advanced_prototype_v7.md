# Prototype v7: E4-S7 Tests

## Status
Accepted. Pull request 31 merged to `main` at `00d9f08`. This version covers **Epic 4 S7 only**. It does not replace prototype v1 through v6.

Pull request: https://github.com/Ujjawal469/limit-order-book/pull/31

## Epic Reference
`pre-prototype/limit_order_book_advanced_epic.md`

## Story Coverage
- **S7:** GoogleTest crafted cases for iceberg, stop, self-trade, auction, routing, and risk. Debug and sanitizer builds both run these tests.
- **S1–S6:** already accepted in earlier versions.

## Decisions Used
- **D13:** GoogleTest with crafted cases, plus the existing Debug and sanitizer builds. No benchmark. User choice `gtest`.
- **D53 [P8]:** Keep `e4_st1` through `e4_st6` and add one combined Epic 4 suite that re-runs the crafted cases. User choice.
- **D54 [P8]:** S7 runs both the Debug build and the sanitizer build. User choice.
- **D55 [P1]:** S7 covers all six capabilities and adds no new product behavior. User choice.
- **D56 [P7]:** The combined suite is `tests/e4_st7_suite.cpp`, executable `e4_st7_suite`, ctest `e4_st7`. `[Domain Best-Practice Default]`

## Diagrams
- [Architecture](mockup/limit_order_book_advanced_arch_v7.svg)
- [Test flow](mockup/limit_order_book_advanced_flow_v7.svg)
- [Test states](mockup/limit_order_book_advanced_state_v7.svg)
- [Test layout](mockup/limit_order_book_advanced_memory_v7.svg)
- [Worked trace](mockup/limit_order_book_advanced_trace_v7.svg)

## Gate Coverage

### P1 — Component boundaries
S7 adds tests only. `PooledOrderBook`, `InstrumentRouter`, and `OrderBook` product behavior stay as accepted in S1–S6. The combined suite does not change matching rules.

### P2 — Critical path
The developer builds the Debug tree and the sanitizer tree. `e4_st1` through `e4_st6` still run. `e4_st7` re-runs crafted cases for all six capabilities. A failed check fails the suite.

### P3 — State lifecycle
Each crafted case starts from a fresh book or router. A case ends in pass or fail. The suite does not keep book state across cases.

### P4 — Memory layout
The suite uses the existing book and router storage. It adds no new product fields.

### P5 — Concurrency
Tests run on the caller thread. The sanitizer build uses the existing AddressSanitizer and UndefinedBehaviorSanitizer flags.

### P6 — Error paths
A weakened assertion is not allowed. A sanitizer report fails the sanitizer run. E3-S1 R9 and AC7 stay UNVERIFIED. Epic 1 S5 stays UNVERIFIED.

### P7 — Interface
- Existing executables `e4_st1_iceberg` through `e4_st6_risk` stay.
- New executable `e4_st7_suite` from `tests/e4_st7_suite.cpp`.
- ctest name `e4_st7`.

### P8 — Traceability
S7 is covered by the five v7 diagrams and the trace. This prototype is submitted on `approval-for-raw-design`.

## Worked Trace
1. Build the open-folder Debug tree with `LOB_SANITIZE=OFF`.
2. Run `e4_st1` through `e4_st6` and `e4_st7`.
3. Build the open-folder sanitizer tree with `LOB_SANITIZE=ON`.
4. Run the same Epic 4 tests. A sanitizer report fails the run.
5. `OrderBook` stays unchanged.

## Out of Scope for this version
- New product behavior.
- Changing `OrderBook`.
- A benchmark.
- Marking E3-S1 or Epic 1 S5 PASS.
