# Pre-Prototype: Advanced Order Types, Call Auctions, and Risk Controls

## Epic Reference
`pre-prototype/limit_order_book_advanced_epic.md`

## Gate Coverage & Decision Log (G1–G9)
- **D1 [G1] - Scope:** All six capabilities named in the Epic 4 row: iceberg or reserve, stop and stop-limit, self-trade prevention, opening and closing auction uncrossing, multi-instrument routing, and pre-trade risk limits. — User choice.
- **D2 [G1] - Book:** `PooledOrderBook`. `OrderBook` stays unchanged. New-type tests check the new rules directly, because `OrderBook` has no iceberg, stop, auction, or risk commands. — User choice.
- **D3 [G1] - Instruments:** One book per instrument. A router sends each command to that instrument's book. Books do not match across instruments. — User choice.
- **D4 [G2] - Iceberg replenishment:** When the display slice is fully filled, replenish the display quantity from the reserve and place the new slice at the tail of the price level, so it loses time priority. — User choice.
- **D5 [G2] - Stop trigger and entry:** A stop or stop-limit waits off the book until a trade prints at or through the stop price. A stop-limit then enters as a limit order at its limit price. A stop then matches at any available price and does not rest. — User choice.
- **D6 [G2] - Self-trade prevention:** When an incoming order would trade with a resting order from the same participant, cancel the resting order and let the incoming order continue. Each order carries a caller-supplied participant id. — User choice.
- **D7 [G2] - Auction uncross:** The caller starts the auction and later asks for the uncross. The uncross price is the price that maximizes executable quantity. A tie uses the price closest to the reference price, then the higher price. — User choice.
- **D8 [G5] - Risk limits:** Caller-set maximum order quantity, maximum notional, and price collar. A breach rejects the order and leaves the book unchanged. — User choice.
- **D9 [G3] - Numeric types:** `Price` stays `int64_t` ticks. `Quantity` stays `uint64_t`. `OrderId` stays `uint64_t`. Display quantity, reserve quantity, stop price, limit price, maximum order quantity, maximum notional, and the price collar use those integer types. Participant id and instrument id are caller-supplied. Their exact types are not chosen. — From `requirements.md` and the existing books. Identifier types are left for `/prototype`.
- **D10 [G4] - Threading:** Epic 4 commands stay synchronous on the caller thread. The Epic 3 pipeline keeps its current add, cancel, and modify commands. This epic sets no latency or throughput target. — User choice for the threading. No latency target follows the verification choice.
- **D11 [G6] - Interfaces:** New methods on `PooledOrderBook`, each returning the existing ordered event list. Exact method names wait for `/prototype`. — User choice.
- **D12 [G7] - Build:** `[Domain Best-Practice Default]` ISO C++20, the existing CMake layout, the existing warning flags, and the existing Debug and sanitizer builds. No new third-party library is named.
- **D13 [G8] - Verification:** GoogleTest with crafted cases, plus the existing Debug and sanitizer builds. No benchmark. — User choice.
- **D14 [G9] - Story split:** Seven stories, all required. S1 iceberg and reserve. S2 stop and stop-limit. S3 self-trade prevention. S4 opening and closing auction uncrossing. S5 multi-instrument routing. S6 pre-trade risk limits. S7 tests. — User choice.

## Refined Stories

### S1 - Iceberg and reserve
- **Priority:** P0
- **Actor / Context:** The caller submits an iceberg or reserve order to `PooledOrderBook`.
- **Description / Scope:** An iceberg rests its display quantity. When that display slice is fully filled, the next slice is replenished from the reserve and joins the tail of the price level, so it loses time priority. `OrderBook` is not modified.
- **Key Constraints:** Integer prices and quantities only. Whether depth and `find_order` show only the display quantity, or the full remaining reserve, is not chosen in this pre-prototype. Exact method names wait for `/prototype`.
- **Dependencies:** None

### S2 - Stop and stop-limit
- **Priority:** P0
- **Actor / Context:** The caller submits a stop or stop-limit order. A later trade can trigger it.
- **Description / Scope:** A stop or stop-limit waits off the book until a trade prints at or through the stop price. A stop-limit then enters as a limit order at its limit price. A stop then matches at any available price and does not rest.
- **Key Constraints:** The trigger is a trade price. The time-in-force of a triggered stop-limit, and the result when a triggered stop finds an empty opposite side, are not chosen in this pre-prototype.
- **Dependencies:** None

### S3 - Self-trade prevention
- **Priority:** P0
- **Actor / Context:** The caller submits an order that carries a participant id.
- **Description / Scope:** When an incoming order would trade with a resting order from the same participant, the resting order is cancelled and the incoming order continues.
- **Key Constraints:** Each order carries a caller-supplied participant id. The participant-id type is not chosen. How self-trade prevention applies to an iceberg replenishment, a triggered stop, or an auction uncross is not chosen in this pre-prototype.
- **Dependencies:** None

### S4 - Opening and closing auction uncrossing
- **Priority:** P0
- **Actor / Context:** The caller starts an opening or closing auction and later asks for the uncross.
- **Description / Scope:** The uncross price is the price that maximizes executable quantity. A tie uses the price closest to the reference price, then the higher price. Opening and closing auctions both use this rule.
- **Key Constraints:** The source of the reference price is not chosen. Whether orders entered during the auction rest without continuous matching is not chosen in this pre-prototype.
- **Dependencies:** None

### S5 - Multi-instrument routing
- **Priority:** P0
- **Actor / Context:** The caller submits a command that names an instrument.
- **Description / Scope:** One book exists per instrument. A router sends each command to that instrument's book. Books do not match across instruments.
- **Key Constraints:** The instrument-id type and the router type name are not chosen in this pre-prototype. A command for an unknown instrument is not given a reject name yet.
- **Dependencies:** None

### S6 - Pre-trade risk limits
- **Priority:** P0
- **Actor / Context:** The caller configures risk limits and then submits an order.
- **Description / Scope:** The caller sets a maximum order quantity, a maximum notional, and a price collar. A breach rejects the order and leaves the book unchanged.
- **Key Constraints:** Reject names, and the order of these checks relative to the existing quantity, price, and duplicate-id rejects, are not chosen in this pre-prototype. Notional is an integer product of price ticks and quantity.
- **Dependencies:** None

### S7 - Tests
- **Priority:** P0
- **Actor / Context:** The developer builds and runs the suite.
- **Description / Scope:** GoogleTest uses crafted cases for iceberg replenishment, stop and stop-limit triggers, self-trade prevention, auction uncrossing, multi-instrument routing, and risk-limit rejects. The Debug build and the existing sanitizer builds both run these tests. No benchmark is added.
- **Key Constraints:** Tests must not weaken a check to obtain a pass. `OrderBook` stays unchanged. E3-S1 R9 and AC7 stay `UNVERIFIED`. Epic 1 S5 stays `UNVERIFIED`.
- **Dependencies:** S1, S2, S3, S4, S5, S6

## Story Close-Out
When a story has finished every stage through `/verify` and the verification record is `PASS`, the completed story code must not stay only on the local machine. Commit that story's spec, plan, implementation, tests, and verification if they are still uncommitted, push the branch, and either merge the work to `main` or open a pull request of the code targeting `main`. This close-out happens after the story is done. It does not authorize a commit during `/plan`, `/implement`, or `/verify` before the story is finished. Epic 1 story S5 is still `UNVERIFIED`. E3-S1 R9 and AC7 are still `UNVERIFIED`. Starting Epic 4 does not mark those records `PASS`.

## Open Risks & Ambiguities (if any)
- Exact public method names on `PooledOrderBook` are not chosen.
- Whether depth and `find_order` show only an iceberg display quantity, or the full remaining reserve, is not chosen.
- The time-in-force of a triggered stop-limit is not chosen.
- The result of a triggered stop when the opposite side is empty is not chosen.
- The participant-id type and the instrument-id type are not chosen.
- How self-trade prevention applies to an iceberg replenishment, a triggered stop, or an auction uncross is not chosen.
- The auction reference price source is not chosen.
- Whether orders entered during an auction rest without continuous matching is not chosen.
- The reject name for an unknown instrument is not chosen.
- Risk-limit reject names, and their order relative to the existing rejects, are not chosen.
- Invalid display quantity, reserve quantity, stop price, or participant id behavior is not chosen.
- E3-S1 R9 and AC7 remain `UNVERIFIED`. Epic 1 S5 remains `UNVERIFIED`.
