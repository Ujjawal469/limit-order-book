# Project Memory Context

Running summary of textual knowledge, Epic / Story / Sub-task / Requirement hierarchy, stage statuses, and key decisions across the SDLC lifecycle.

All project memory for this repo lives in this file. Do not keep pipeline state in chat memory.

---

## 0. Repository Orientation

Scope is this `limit-order-book` directory only.

- **Pipeline:** Spec-driven SDLC in `claude.md`. Stage commands are `/pre-prototype`, `/prototype`, `/specify`, `/plan`, `/implement`, `/verify`. Each stage reads `claude.md` and this file first, then prior artifacts inside this directory.
- **Input isolation:** Product behaviour comes from `requirements.md` and from decisions the user locked in this file. The study folder outside this repo was background for `/pre-prototype` and must not add scope.
- **Topic:** `limit_order_book`. Pre-prototype is written. Prototype v1 covers S1 only and is not accepted until `approval-for-raw-design` merges to `main`.
- **Artifacts:** pre-prototype epic and stories, `prototype/limit_order_book_prototype_v1.md`, and the five S1 diagrams in `prototype/mockup/`. No `include/`, `src/`, or `tests/`.
- **Gates:** Prototype merge gate (`approval-for-raw-design` -> `main`) has not run. No spec exists. `/plan` and `/implement` must not start without an `APPROVED` spec. Only the user may mark a spec `APPROVED`.
- **Git:** `origin` is `https://github.com/Ujjawal469/limit-order-book.git`, default branch `main`. Do not commit or push during `/plan`, `/implement`, or `/verify` unless the user asks.
- **Next step:** S1 prototype v1 is in pull request https://github.com/Ujjawal469/limit-order-book/pull/1 on `approval-for-raw-design`. Do not start `/specify` until that PR is merged. S2–S5 have no diagrams yet.

---

## 1. Active Epic & Topic Index

| Topic (`<topic_name>`) | Epic File | Prototype Version & Branch Gate | Spec Status | Plan Status | Verification Status |
|---|---|---|---|---|---|
| `limit_order_book` | `pre-prototype/limit_order_book_epic.md` | v1 S1 only, pending `approval-for-raw-design` | not started | not started | not started |

---

## 2. Epic -> Story (`S#`) -> Sub-Task (`ST#`) -> Requirement (`R#`) Summary

Topic `limit_order_book`. Sub-tasks and requirement ids are created in `/specify`, not here.

- **S1 — GTC price-time matching.** P0. No dependencies. Rest or match a `GTC` by price-time priority at the maker price.
- **S2 — IOC, FOK, and PostOnly.** P0. Depends on S1. `IOC` cancels the remainder. A failed `FOK` does not touch the book. A crossing `PostOnly` is rejected.
- **S3 — Cancel and Modify.** P0. Depends on S1. Same-price quantity decrease keeps FIFO place. Quantity increase or any price change loses place and may match. `new_qty == 0` is a reject.
- **S4 — Queries, events, and rejections.** P0. Depends on S1. Each command returns a sequence number and an ordered `std::vector` of events. Read-only BBO, spread, depth, and order lookup. Closed `OrderId`s are not reusable.
- **S5 — Build and sanitizer tests.** P0. Depends on S1–S4. C++20, CMake, GoogleTest, the required cases, ASan, and UBSan.

No `R#`, `AC#`, or `ST#` yet.

---

## 3. Decision Log (`D1`, `D2`, ...)

- **D1 [G1]:** This epic is only the reference engine in `requirements.md`. Later study-note phases are out of scope. User choice.
- **D2 [G2]:** No `Market` orders. Matching is price-time priority at the maker price for `GTC`, `IOC`, `FOK`, and `PostOnly`. User choice on `Market`; the rest is from `requirements.md`.
- **D3 [G3]:** Integer `Price` and `Quantity`. An accepted `OrderId` is never reusable. `new_qty` is the new remaining quantity. User choice on reuse.
- **D4 [G4]:** No latency target. Single-threaded. STL containers are allowed. Benchmarking is out of scope. From `requirements.md`.
- **D5 [G5]:** `Modify` with `new_qty == 0` is rejected and the book is unchanged. User choice.
- **D6 [G5]:** `[Domain Best-Practice Default]` Invalid time in force rejects with `InvalidTimeInForce`. Confirm the name in `/specify`.
- **D7 [G6]:** Each command returns an ordered `std::vector` of events. User choice.
- **D8 [G6]:** `[Domain Best-Practice Default]` The sequence number sits on the command result, beside the vector. Confirm in `/specify`.
- **D9 [G7]:** C++20, CMake, `include/`, `src/`, `tests/`, and the stated warning flags. From `requirements.md`.
- **D10 [G8]:** GoogleTest, the required cases, ASan, and UBSan. User choice of framework.
- **D11 [G9]:** Five stories, S1–S5, all required. User choice.
- **D12 [P2]:** A GTC add emits `Accepted` for the original quantity, then one `Trade` per fill. A remainder rests with no extra event. A full fill emits no `Cancelled`. User choice.
- **D13 [P6]:** The S1 flow shows rejects for zero quantity, non-positive price, and a duplicate id. The book does not change. User choice.

S1 diagrams: `prototype/mockup/limit_order_book_arch_v1.svg`, `limit_order_book_flow_v1.svg`, `limit_order_book_state_v1.svg`, `limit_order_book_memory_v1.svg`, `limit_order_book_trace_v1.svg`. Walkthrough: `prototype/limit_order_book_prototype_v1.md`.

Open for `/specify`: a modify that changes nothing, the `InvalidTimeInForce` name, and the sequence-number placement. The FIX order-state page was not readable (HTTP 500) and was not used.
