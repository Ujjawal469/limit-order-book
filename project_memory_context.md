# Project Memory Context

Running summary of textual knowledge, Epic / Story / Sub-task / Requirement hierarchy, stage statuses, and key decisions across the SDLC lifecycle.

All project memory for this repo lives in this file. Do not keep pipeline state in chat memory.

---

## 0. Repository Orientation

Scope is this `limit-order-book` directory only.

- **Pipeline:** Spec-driven SDLC in `claude.md`. Stage commands are `/pre-prototype`, `/prototype`, `/specify`, `/plan`, `/implement`, `/verify`. Each stage reads `claude.md` and this file first, then prior artifacts inside this directory.
- **Input isolation:** Product behaviour comes from `requirements.md` and from decisions the user locked in this file. The study folder outside this repo was background for `/pre-prototype` and must not add scope.
- **Topic:** `limit_order_book`. Prototype v1, v2, and v3 are accepted. Prototype v4 for S4 is pending review. The specification is `APPROVED` for S1–S3. ST1–ST10 are implemented. `/verify` ST10 on 7 Dec 2026 is `PASS`. S4 is not specified yet. S5 is not specified.
- **Artifacts:** pre-prototype epic and stories, accepted prototype v1, prototype v2 for S2, the approved spec and sub-tasks, `plan/limit_order_book_plan.md`, sources under `include/lob/`, `src/order_book.cpp`, `tests/st1_rejects.cpp`, `tests/st2_rest.cpp`, `tests/st3_match.cpp`, `tests/st4_ioc.cpp`, `tests/st5_fok.cpp`, `tests/st6_post_only.cpp`, `tests/st7_trace.cpp`, `tests/st8_cancel.cpp`, `tests/st9_modify.cpp`, `tests/st10_cross.cpp`, `CMakeLists.txt`, and `verify/limit_order_book_verification.md`.
- **Gates:** Prototype v1 merged to `main` in pull request 1, commit `ef56433`. Prototype v2 merged to `main` in pull request 3, commit `6d726f764b1c`. S2 implementation merged to `main` in pull request 4, commit `a1fdfda`. Prototype v3 merged to `main` in pull request 5, commit `1538d41`. The user approved the specification, including S3. `/verify` ST7 on 6 Dec 2026 recorded `PASS` in `verify/limit_order_book_verification.md`. R1–R14 and AC1–AC29 passed. `./build/st7_trace` passed 2 tests.
- **Git:** `origin` is `https://github.com/Ujjawal469/limit-order-book.git`, default branch `main`. Do not commit or push during `/plan`, `/implement`, or `/verify` unless the user asks.
- **Next step:** Prototype v4 for S4 is in review as pull request 6: https://github.com/Ujjawal469/limit-order-book/pull/6. It is not accepted until it merges to `main`. S5 still needs its own prototype.

---

## 1. Active Epic & Topic Index

| Topic (`<topic_name>`) | Epic File | Prototype Version & Branch Gate | Spec Status | Plan Status | Verification Status |
|---|---|---|---|---|---|
| `limit_order_book` | `pre-prototype/limit_order_book_epic.md` | v1 S1 accepted (`ef56433`); v2 S2 accepted (`6d726f764b1c`); v3 S3 accepted (`1538d41`); v4 S4 in review (pull request 6) | `APPROVED` for S1–S3 (`specify/limit_order_book_spec.md`). S4 is not specified yet. | ST10 implemented (`plan/limit_order_book_plan.md`) | `PASS` after ST10 (`verify/limit_order_book_verification.md`) |

---

## 2. Epic -> Story (`S#`) -> Sub-Task (`ST#`) -> Requirement (`R#`) Summary

Topic `limit_order_book`. Specification status: `APPROVED`, including S3. ST1–ST10 are implemented. Verification on 7 Dec 2026 after ST10: `PASS`. The open-folder ctest st1 through st10 passed 10 of 10. `./build/st10_cross` passed 2 tests. R1–R21 and AC1–AC45 passed.

ST3 files: `include/lob/order_book.hpp`, `src/order_book.cpp`, `tests/st3_match.cpp`, `CMakeLists.txt`. A valid `GTC` emits `Accepted`, then one `Trade` per fill at the maker price. A filled maker and an empty level are removed immediately. The id stays accepted. A remainder rests at the taker's price. A full fill does not rest. `./build/st1_rejects` passed 5 tests, `./build/st2_rest` passed 5, and `./build/st3_match` passed 7. AC1 through AC6 on one book returned sequences `1` through `6`. Record: `verify/limit_order_book_verification.md`.

ST4 files: `include/lob/event.hpp`, `src/order_book.cpp`, `tests/st4_ioc.cpp`, `CMakeLists.txt`. A valid `IOC` emits `Accepted`, matches with the GTC price-time loop, and does not rest. A remainder ends with `Cancelled`. A complete fill has no `Cancelled`. The current record is `verify/limit_order_book_verification.md`. Final status `PASS`.

ST5 files: `include/lob/types.hpp`, `src/order_book.cpp`, `tests/st5_fok.cpp`, `CMakeLists.txt`. After the three rejects, a `FOK` sums crossing size. Too little size is `FokInsufficientLiquidity` and the id is not stored. Enough size fills the whole order, does not rest, and emits no `Cancelled`. The current record is `verify/limit_order_book_verification.md`. Final status `PASS`.

ST6 files: `include/lob/types.hpp`, `src/order_book.cpp`, `tests/st6_post_only.cpp`, `CMakeLists.txt`. After the three rejects, a crossing `PostOnly` is `PostOnlyWouldCross` and the id is not stored. A non-crossing `PostOnly` emits `Accepted` and rests at the tail. `./build/st6_post_only` passed 7 tests. `ctest -R 'st1|st2|st3|st4|st5|st6'` passed 6 of 6. Record: `verify/limit_order_book_verification.md`. Final status `PASS`.

- **S1 — GTC price-time matching.** P0. ST1 R1–R4 (AC6–AC10). ST2 R5, R9 (AC1–AC4). ST3 R6–R9 (AC5, AC11, AC12).
- **S2 — IOC, FOK, and PostOnly.** P0. ST4 R10, R13 (AC13, AC18, AC19, AC20, AC25, AC26). ST5 R11 (AC14, AC15, AC21, AC22). ST6 R12 (AC16, AC17, AC23, AC24). ST7 R4, R13, R14 (AC27, AC29). ST4, ST5, ST6, and ST7 are implemented. ST7 adds `tests/st7_trace.cpp` and does not change the engine. `./build/st7_trace` passed 2 tests. `ctest -R 'st1|st2|st3|st4|st5|st6|st7'` passed 7 of 7. Record: `verify/limit_order_book_verification.md`. Final status `PASS`.
- **S3 — Cancel and Modify.** P0. Depends on S1. Specification is `APPROVED`. ST8, ST9, and ST10 are implemented. `/verify` ST10 on 7 Dec 2026 is `PASS`. R15–R21 and AC30–AC45 passed. `./build/st10_cross` passed 2 tests. The open-folder ctest st1 through st10 passed 10 of 10.
- **S4 — Queries, events, and rejections.** P0. Depends on S1. Prototype v4 is in review as pull request 6 and is not accepted. Queries return copies and do not take a sequence. `best_bid` and `best_ask` return price, total, and count. `depth(side, 0)` returns no levels. An out-of-range time in force is `InvalidTimeInForce` after the three existing add rejects. Walkthrough: `prototype/limit_order_book_prototype_v4.md`.
- **S5 — Build and sanitizer tests.** P0. Depends on S1–S4. C++20, CMake, GoogleTest, the required cases, ASan, and UBSan.

S1 has R1–R9, AC1–AC12, and ST1–ST3. S2 has R10–R14, AC13–AC29, and ST4–ST7. S3 has R15–R21, AC30–AC45, and ST8–ST10. The specification is `APPROVED`. Verification after ST10 is `PASS`. S4 and S5 have none until they have an accepted prototype.

---

## 3. Decision Log (`D1`, `D2`, ...)

- **D1 [G1]:** This epic is only the reference engine in `requirements.md`. Later study-note phases are out of scope. User choice.
- **D2 [G2]:** No `Market` orders. Matching is price-time priority at the maker price for `GTC`, `IOC`, `FOK`, and `PostOnly`. User choice on `Market`; the rest is from `requirements.md`.
- **D3 [G3]:** Integer `Price` and `Quantity`. An accepted `OrderId` is never reusable. `new_qty` is the new remaining quantity. User choice on reuse.
- **D4 [G4]:** No latency target. Single-threaded. STL containers are allowed. Benchmarking is out of scope. From `requirements.md`.
- **D5 [G5]:** `Modify` with `new_qty == 0` is rejected and the book is unchanged. User choice.
- **D6 [G5]:** Invalid time in force rejects with `InvalidTimeInForce`. The user confirmed the name for prototype v4.
- **D7 [G6]:** Each command returns an ordered `std::vector` of events. User choice.
- **D8 [G6]:** `[Domain Best-Practice Default]` The sequence number sits on the command result, beside the vector. Confirm in `/specify`.
- **D9 [G7]:** C++20, CMake, `include/`, `src/`, `tests/`, and the stated warning flags. From `requirements.md`.
- **D10 [G8]:** GoogleTest, the required cases, ASan, and UBSan. User choice of framework.
- **D11 [G9]:** Five stories, S1–S5, all required. User choice.
- **D12 [P2]:** A GTC add emits `Accepted` for the original quantity, then one `Trade` per fill. A remainder rests with no extra event. A full fill emits no `Cancelled`. User choice.
- **D13 [P6]:** The S1 flow shows rejects for zero quantity, non-positive price, and a duplicate id. The book does not change. User choice.
- **D14 [P2]:** A valid IOC emits `Accepted` for the original quantity, then one `Trade` per fill, then `Cancelled` for any unfilled remainder, including the full quantity when nothing matches. A complete fill emits no `Cancelled`. The id is accepted and cannot be reused. The order never rests. User choice.
- **D15 [P2]:** A modify that keeps the same price and the same remaining quantity emits one `Modified` with priority preserved. The book is otherwise unchanged. User choice for prototype v3.
- **D16 [P4]:** On modify, filled stays except for trades on that command. A decrease adds the difference to cancelled and leaves initial unchanged. An increase adds the difference to initial and leaves cancelled unchanged. Modify emits no `Cancelled`. User choice for prototype v3.
- **D17 [P2]:** A crossing modify emits `Modified` with priority lost, then one `Trade` per fill. A remainder rests at the tail of the new price. A full fill does not rest and emits no `Cancelled`. User choice for prototype v3.
- **D18 [P6]:** Modify checks are `new_qty == 0` as `InvalidQuantity`, then `new_price <= 0` as `InvalidPrice`, then a missing resting id as `UnknownOrderId`. User choice for prototype v3.
- **D19 [P7]:** `best_bid()` and `best_ask()` return price, total quantity, and order count, or empty. This replaces the price-only readers. User choice for prototype v4.
- **D20 [P7]:** `depth(side, 0)` returns no levels. A longer request returns only the levels that exist, best first, without order ids. User choice for prototype v4.
- **D21 [P6]:** On add, `InvalidTimeInForce` is checked after quantity `0`, a non-positive price, and a duplicate id. The id is not stored. User choice for prototype v4.

S1 diagrams: `prototype/mockup/limit_order_book_arch_v1.svg`, `limit_order_book_flow_v1.svg`, `limit_order_book_state_v1.svg`, `limit_order_book_memory_v1.svg`, `limit_order_book_trace_v1.svg`. Walkthrough: `prototype/limit_order_book_prototype_v1.md`.

S2 diagrams: `prototype/mockup/limit_order_book_arch_v2.svg`, `limit_order_book_flow_v2.svg`, `limit_order_book_state_v2.svg`, `limit_order_book_memory_v2.svg`, `limit_order_book_trace_v2.svg`. Walkthrough: `prototype/limit_order_book_prototype_v2.md`. Accepted in pull request 3 at `6d726f764b1c`.

S3 diagrams: `prototype/mockup/limit_order_book_arch_v3.svg`, `limit_order_book_flow_v3.svg`, `limit_order_book_state_v3.svg`, `limit_order_book_memory_v3.svg`, `limit_order_book_trace_v3.svg`. Walkthrough: `prototype/limit_order_book_prototype_v3.md`. Accepted in pull request 5 at `1538d41`.

S4 diagrams: `prototype/mockup/limit_order_book_arch_v4.svg`, `limit_order_book_flow_v4.svg`, `limit_order_book_state_v4.svg`, `limit_order_book_memory_v4.svg`, `limit_order_book_trace_v4.svg`. Walkthrough: `prototype/limit_order_book_prototype_v4.md`. In review as pull request 6. Not accepted.

Open for later stories: S5 has no prototype. A modify that changes nothing was settled by D15. Sequence placement was settled for S1 and reused by S2 and S3. The FIX order-state page was not readable (HTTP 500) and was not used.
