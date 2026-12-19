# Pre-Prototype: Limit Order Book and Matching Engine

## Epic Reference
`pre-prototype/limit_order_book_epic.md`

## Gate Coverage & Decision Log (G1–G9)
- **D1 [G1] - Epic boundary:** This epic is only the in-repo reference engine. Pools, protocols, iceberg and stop orders, self-trade prevention, auctions, and benchmarks stay out of scope. — The user chose the in-repo `requirements.md` over the five-phase study roadmap.
- **D2 [G2] - Order types and matching:** `GTC`, `IOC`, `FOK`, and `PostOnly` only. No `Market` order. Buys match asks at or below the limit, lowest ask first. Sells match bids at or above the limit, highest bid first. FIFO inside a level. Every trade prints at the maker price. — The user excluded `Market`. The rest is stated in `requirements.md`.
- **D3 [G3] - Identifiers and numbers:** `Price` is `int64_t` ticks `> 0`. `Quantity` is `uint64_t` `> 0`. `OrderId` is a caller-supplied `uint64_t`. An accepted id is not reusable for the life of the book; a later `Add` with that id is `DuplicateOrderId`. Each command gets one monotonic sequence number. `new_qty` means the new remaining quantity. — The user locked id reuse. The numeric types are stated in `requirements.md`.
- **D4 [G4] - Performance:** No latency or throughput target. The book is synchronous and single-threaded. STL containers are acceptable. Benchmarking is out of scope. Cancel lookup is average O(1). — Stated in `requirements.md`.
- **D5 [G5] - Modify of zero quantity:** `Modify` with `new_qty == 0` is rejected and the book is unchanged. Unknown ids, `new_price <= 0`, `qty == 0`, `price <= 0`, a duplicate id, and an invalid time in force are also rejections and do not change the book. — The user chose reject rather than cancel for a zero quantity.
- **D6 [G5] - Invalid time in force:** `[Domain Best-Practice Default]` The reject reason is `InvalidTimeInForce`. `requirements.md` requires the rejection and does not name the reason. The existing reason list is otherwise used as written: `InvalidQuantity`, `InvalidPrice`, `DuplicateOrderId`, `UnknownOrderId`, `PostOnlyWouldCross`, `FokInsufficientLiquidity`.
- **D7 [G6] - Event delivery:** Each command returns an ordered `std::vector` of events, not a callback. Event kinds are `Accepted`, `Rejected`, `Trade`, `Cancelled`, and `Modified`, with the fields named in `requirements.md`. — The user chose the vector. The requirements already say each command returns an ordered list.
- **D8 [G6] - Sequence on the result:** `[Domain Best-Practice Default]` The return value carries the command sequence number together with the event vector. The sequence is not a field of each event. `requirements.md` assigns one sequence number per command and does not place it on the event records.
- **D9 [G7] - Build:** ISO C++20, CMake, directories `include/`, `src/`, and `tests/`. Clean build under `-Wall -Wextra -Wpedantic -Wshadow -Werror`. No OS-specific calls. — Stated in `requirements.md`.
- **D10 [G8] - Verification:** GoogleTest. The test list in `requirements.md` is required, including `check_invariants()` after every step. AddressSanitizer and UndefinedBehaviorSanitizer must be clean. Identical inputs must yield identical events and identical final state. — The user chose GoogleTest.
- **D11 [G9] - Story split:** Five stories, all required. S1 GTC matching. S2 IOC, FOK, and PostOnly. S3 Cancel and Modify. S4 queries, events, and rejections. S5 build and sanitizer tests. — The user chose this split. Nothing in the written behaviour is a stretch item.
- **D12 [P2] - GTC event order:** `Accepted` for the original quantity, then one `Trade` per fill, in match order. A resting remainder emits no further event. A full fill does not rest and does not emit `Cancelled`. — The user chose this for the S1 prototype.
- **D13 [P6] - S1 reject exits:** The S1 add flow shows three rejects before any match: `qty == 0`, `price <= 0`, and an already accepted id. Each leaves the book unchanged. Reason names stay with S4. — The user chose to show these exits on the S1 diagram.
- **D22 [G6] - Invariant check result:** `check_invariants()` returns `true` when all five checks hold, and `false` when any check fails. Tests assert `true` after each step. — The user chose this for S5.
- **D23 [G3] - Closed-order accounting:** Quantity accounting is kept for every accepted id, including an order that has filled or been cancelled, so `check_invariants()` can verify `filled + remaining + cancelled == initial` for every accepted order. `find_order` still returns empty when the id is not resting, and it still omits cancelled quantity. — The user chose this for S5.
- **D24 [G7] - Sanitizer build:** The current Debug build stays without sanitizers. A separate build compiles the same tests with AddressSanitizer and UndefinedBehaviorSanitizer together. — The user chose this for S5.
- **D25 [P4] - Accepted-order ledger:** A map from each accepted `OrderId` to initial, remaining, filled, and cancelled. The resting index stays the lookup for resting orders only. — The user chose this for prototype v5.
- **D26 [P7] - Invariant call:** A public const method `bool check_invariants() const` on `OrderBook`. It does not change the book or the sequence. — The user chose this for prototype v5.
- **D27 [P2] - Where the check runs:** The existing story tests and the S5 coverage call `check_invariants()` after every command. — The user chose this for prototype v5.
- **D28 [P7] - Sanitizer directory:** The sanitizer build is a separate directory beside the existing Debug `build/` in the open project folder. That Debug build stays in place. — The user chose this for prototype v5.

## Refined Stories

### S1 - GTC price-time matching
- **Priority:** P0
- **Actor / Context:** The in-process caller adds one order at a time.
- **Description / Scope:** Accept a `GTC` order onto an empty or resting book. If it does not cross, it rests at the tail of its price level. If it crosses, it matches best price first and FIFO within a level, at the maker price, including a partial fill and a sweep across levels. A fully filled resting order is removed immediately. An emptied level is removed immediately, so the best bid and best ask stay exact. After the command the book is uncrossed.
- **Key Constraints:** Integer ticks only. Single-threaded. No `Market` orders. STL containers are allowed. This story owns resting and matching for `GTC` only.
- **Dependencies:** None

### S2 - IOC, FOK, and PostOnly
- **Priority:** P0
- **Actor / Context:** The in-process caller adds an order that must not rest in the ordinary `GTC` way.
- **Description / Scope:** `IOC` matches what it can at or better than its limit and cancels any remainder. It never rests. `FOK` checks that crossing quantity is enough before it changes the book or emits a trade. If it is not enough, the order is rejected, no trade is emitted, and the book is unchanged. If it is enough, the whole order fills. `PostOnly` rests at its limit only when it would not match. If `buy_price >= best_ask` or `sell_price <= best_bid`, it is rejected with no trades.
- **Key Constraints:** The match itself uses the S1 price-time and maker-price rules. A failed `FOK` and a crossing `PostOnly` are atomic rejects.
- **Dependencies:** S1

### S3 - Cancel and Modify
- **Priority:** P0
- **Actor / Context:** The in-process caller changes or removes a resting order.
- **Description / Scope:** `Cancel` finds a resting order by `OrderId` in average O(1) time, unlinks it, subtracts its quantity from the level, drops the level if it is empty, and reports the cancelled quantity. An unknown or already closed id is rejected and the book is unchanged. `Modify` with a smaller quantity at the same price updates the quantity in place and keeps FIFO place. A larger quantity at the same price, or any price change, removes the order and inserts it at the tail of the target level. If the new price crosses, it matches immediately under the S1 rules. `new_qty == 0`, `new_price <= 0`, and an unknown id are rejected and the book is unchanged.
- **Key Constraints:** `new_qty` is the new remaining quantity. A zero quantity is not a cancel.
- **Dependencies:** S1

### S4 - Queries, events, and rejections
- **Priority:** P0
- **Actor / Context:** The in-process caller reads the book and inspects the result of a command.
- **Description / Scope:** Each command returns its sequence number and an ordered `std::vector` of `Accepted`, `Rejected`, `Trade`, `Cancelled`, and `Modified`. `best_bid()` and `best_ask()` return price, total quantity, and order count, or empty when that side is empty. `spread()` is empty when either side is empty. `depth(side, max_levels)` returns L2 levels best first. `find_order` returns side, price, initial quantity, remaining quantity, and filled quantity, or empty when the order is not resting. `total_resting_orders()`, `bid_level_count()`, and `ask_level_count()` are exact. Generic rejects use the reason codes in D5 and D6. A closed `OrderId` cannot be added again.
- **Key Constraints:** Queries do not change the book. This story owns the result schema and the read API. S1–S3 own when a match, cancel, or modify emits those events.
- **Dependencies:** S1

### S5 - Build and sanitizer tests
- **Priority:** P0
- **Actor / Context:** The developer builds and runs the suite.
- **Description / Scope:** C++20 CMake project with `include/`, `src/`, and `tests/`. The build is clean under `-Wall -Wextra -Wpedantic -Wshadow -Werror`. GoogleTest covers an empty book, a no-cross rest, an exact fill, a partial fill, a multi-level sweep, FIFO within a level, the maker-price rule, each order type including a failed `FOK` that does not touch the book and a `PostOnly` that rejects when it would cross, cancel of the head, middle, and tail of a level, modify with priority kept, modify with priority lost, a modify that crosses, every rejection path, and `check_invariants()` after every step. `check_invariants()` returns `true` when the five checks hold, and tests assert `true`. Quantity accounting stays available for every accepted id, including a filled or cancelled order. The same commands produce the same events and the same final state. The existing Debug build stays without sanitizers. A separate build compiles the same tests with AddressSanitizer and UndefinedBehaviorSanitizer together, and that run is clean.
- **Key Constraints:** Tests must not weaken a check to obtain a pass. No benchmark target. `find_order` stays the S4 lookup: empty when the id is not resting, and no cancelled quantity.
- **Dependencies:** S1, S2, S3, S4

## Story Close-Out
When a story has finished every stage through `/verify` and the verification record is `PASS`, the completed story code must not stay only on the local machine. Commit that story's spec, plan, implementation, tests, and verification if they are still uncommitted, push the branch, and either merge the work to `main` or open a pull request of the code targeting `main`. This close-out happens after the story is done. It does not authorize a commit during `/plan`, `/implement`, or `/verify` before the story is finished. S4 finished every stage. S3 also finished every stage, and the S4 code depends on that S3 work. Both stories were still local, so that completed code is submitted as pull request 8: https://github.com/Ujjawal469/limit-order-book/pull/8.

## Open Risks & Ambiguities (if any)
- A `Modify` that leaves both price and remaining quantity unchanged emits one `Modified` with priority preserved. The book is otherwise unchanged. The user chose this for prototype v3.
- D6 names `InvalidTimeInForce`. The user confirmed that name, and the check after the three existing add rejects, for prototype v4. `/specify` should record that choice.
- D8 puts the sequence number on the command result, beside the vector. `/specify` should confirm that shape.
- The FIX order-state matrix page returned HTTP 500, so it was not used. Quantity accounting follows `requirements.md`: `filled_qty + remaining_qty + cancelled_qty == initial_qty`.
- S5 decisions D22 through D28 are recorded. Prototype v5 is accepted. S5 is not specified until `/specify` S5 is requested.
