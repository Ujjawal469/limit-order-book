# Pre-Prototype: Zero-Allocation Pools, Intrusive Book, and Flat Ladder

## Epic Reference
`pre-prototype/limit_order_book_pools_epic.md`

## Gate Coverage & Decision Log (G1–G9)
- **D1 [G1] - Second book:** Keep the current `OrderBook` unchanged as the oracle, and add a second book with the same commands and queries. — User choice.
- **D2 [G2] - Same behaviour:** The second book keeps the current matching, reject, event, sequence, and query behaviour, except for the new capacity and price-window rejects. — User choice.
- **D3 [G3] - Construction limits:** The caller passes the maximum resting orders, the maximum accepted ids, and the price window at construction. The pools are allocated then. — User choice. The accepted-id limit was a separate choice, because the current book remembers every accepted id.
- **D4 [G3] - Ladder choice:** Both a direct-indexed ladder and a ring ladder are available. The caller chooses which one when the book is constructed. — User choice.
- **D5 [G3] - Structures named by the requirements:** Pre-allocated slab or object pools, 32-bit intrusive FIFO lists, a two-level occupancy bitset using `std::countl_zero` or `std::countr_zero`, and an open-addressing backward-shift id table. — Stated in the Epic 2 row of `requirements.md`.
- **D6 [G4] - Performance:** No latency or throughput target. Still one thread. Capacity is the bound. Benchmarks stay in Epic 5. — User choice.
- **D7 [G5] - Capacity exhaustion:** If the resting-order pool, the id table, or the accepted-id table is full, reject the command, leave the book unchanged, and use a new reject reason. — User choice.
- **D8 [G5] - Price window:** If an add or modify price is outside the configured window, reject the command and leave the book unchanged. The ladder does not recenter and does not grow. — User choice.
- **D9 [G6] - Public interface:** The same methods and event fields as the current book, plus the constructor limits and the new reject reasons. — User choice.
- **D10 [G7] - Build:** ISO C++20, the existing CMake layout, and the existing warning flags. The bitset scan uses the C++20 names in `requirements.md`. No new third-party library is named. — From `requirements.md` and the existing project build.
- **D11 [G8] - Verification:** GoogleTest. After construction, add, cancel, and modify do no heap allocation. The current story cases match the existing book when the command stays inside capacity and the price window. Sanitizer builds stay. No benchmark. Differential fuzzing stays in Epic 5. — User choice.
- **D12 [G9] - Story split:** Five stories, all required. S1 pools. S2 intrusive FIFO. S3 ladder and bitset. S4 id table. S5 zero-allocation checks against the oracle. — User choice.
- **D13 [G5] - Reject-reason names:** `[Domain Best-Practice Default]` Use `CapacityExhausted` when a pool or table is full, and `PriceOutsideWindow` when the price is outside the window. The user required a new reject reason and did not name it. `/specify` should confirm these names.

## Refined Stories

### S1 - Pre-allocated order pools
- **Priority:** P0
- **Actor / Context:** The caller constructs the second book with a maximum resting-order count and a maximum accepted-id count.
- **Description / Scope:** Construction allocates the slab or object pools up to those limits. After construction, taking and returning an order slot does not call the heap. A request that needs a slot when the pool is full is rejected, and the book is unchanged.
- **Key Constraints:** The existing `OrderBook` is not modified. No latency target. Single-threaded.
- **Dependencies:** None

### S2 - 32-bit intrusive FIFO lists
- **Priority:** P0
- **Actor / Context:** The second book rests, matches, cancels, and modifies orders.
- **Description / Scope:** Each price level's FIFO is an intrusive list whose links are 32-bit indices into the pool, not `std::list` nodes. A same-price quantity decrease keeps the order's place. A larger quantity, or any price change, moves the order to the tail. Matching stays price-time, at the maker price, with the same time-in-force rules as the oracle.
- **Key Constraints:** Same event order and quantities as the current book for commands inside capacity and the price window.
- **Dependencies:** S1

### S3 - Flat ladder and occupancy bitset
- **Priority:** P0
- **Actor / Context:** The caller chooses a direct-indexed ladder or a ring ladder, and a price window, at construction.
- **Description / Scope:** Price levels live in that ladder. A two-level occupancy bitset finds the best bid and the best ask with `std::countl_zero` or `std::countr_zero`. An empty level is cleared so the best prices stay exact. A price outside the window is rejected and the book is unchanged. The ladder does not recenter and does not grow.
- **Key Constraints:** Both ladder kinds use the same price window rule. Queries return the same shapes as the current book.
- **Dependencies:** S1, S2

### S4 - Open-addressing id table
- **Priority:** P0
- **Actor / Context:** Cancel, modify, duplicate detection, and `find_order` look up an `OrderId`.
- **Description / Scope:** Resting lookup and accepted-id accounting use an open-addressing table with backward-shift deletion, not `std::unordered_map`. A resting id is found without scanning the book. An accepted id, including a filled or cancelled id, stays recorded up to the constructed accepted-id limit and cannot be reused. `find_order` still returns empty when the id is not resting. When the accepted-id table is full, a new add is rejected and the book is unchanged.
- **Key Constraints:** The table is allocated at construction. Lookup on the command path does not allocate.
- **Dependencies:** S1, S2

### S5 - Zero-allocation checks against the oracle
- **Priority:** P0
- **Actor / Context:** The developer builds and runs the suite.
- **Description / Scope:** GoogleTest runs the current story cases against the second book and the existing `OrderBook`. When a command stays inside capacity and the price window, events, sequences, and query results match. After construction, add, cancel, and modify perform no heap allocation. Capacity and price-window rejects leave the second book unchanged. The Debug build and the sanitizer build both run these tests. No benchmark is added.
- **Key Constraints:** Tests must not weaken a check to obtain a pass. The oracle book stays the current `OrderBook`.
- **Dependencies:** S1, S2, S3, S4

## Story Close-Out
When a story has finished every stage through `/verify` and the verification record is `PASS`, the completed story code must not stay only on the local machine. Commit that story's spec, plan, implementation, tests, and verification if they are still uncommitted, push the branch, and either merge the work to `main` or open a pull request of the code targeting `main`. This close-out happens after the story is done. It does not authorize a commit during `/plan`, `/implement`, or `/verify` before the story is finished. Epic 1 story S5 is still `UNVERIFIED`, so that close-out has not started.

## Open Risks & Ambiguities (if any)
- The second book's C++ type name is not chosen. `/prototype` should name it.
- The price window encoding is not chosen: a minimum and maximum price, or a base price and a width. `/prototype` should fix the constructor shape.
- The order of the new rejects relative to the existing add and modify rejects is not chosen. `/specify` should fix that order.
- D13 names `CapacityExhausted` and `PriceOutsideWindow` as defaults. `/specify` should confirm the names.
- The user required no heap allocation for add, cancel, and modify. Whether queries may allocate is not stated.
- A ring ladder still uses the constructed price window, because an outside price is rejected rather than recentered. `/prototype` should show that window on the ring.
- Epic 1 `/verify` ST17 on 20 Dec 2026 remains `UNVERIFIED`. Starting Epic 2 does not verify those leftover Epic 1 criteria.
