# Sub-Tasks: E2-S1, E2-S2, E2-S3, E2-S4, and E2-S5 Pre-allocated Pools, Intrusive FIFO, Queries, Flat Ladder, Id Table, and Oracle Checks

## Epic & Spec Reference
- Epic: `pre-prototype/limit_order_book_pools_epic.md`
- Spec: `specify/limit_order_book_pools_spec.md`

## Sub-Task Breakdown (Grouped Requirements)

### ST1 - Create the pooled book and its two capacities
- **Parent Story:** S1
- **Grouped Requirements:** R1, R2
- **Linked Acceptance Criteria:** AC1, AC2, AC9
- **Deliverable Summary:** `PooledOrderBook::create` returns a book only when both maxima are greater than `0`. The result is `std::optional<PooledOrderBook>`. `OrderBook` stays unchanged.
- **Dependencies:** None

### ST2 - Resting and accepted-id slot lifetime, and CapacityExhausted
- **Parent Story:** S1
- **Grouped Requirements:** R3, R4, R5, R6, R7, R8
- **Linked Acceptance Criteria:** AC3, AC4, AC5, AC6, AC7, AC8
- **Deliverable Summary:** A resting order holds a resting slot that is freed when the order stops resting. An accepted id holds a record that is never freed. A new accept or a new rest that lacks a free slot returns `CapacityExhausted` and leaves the book unchanged. Existing rejects keep their own reasons. Commands inside capacity match `OrderBook`.
- **Dependencies:** ST1

### ST3 - Intrusive FIFO order, price-time matching, and the 32-bit create limit
- **Parent Story:** S2
- **Grouped Requirements:** R9, R10, R11, R14, R15, R16
- **Linked Acceptance Criteria:** AC10, AC11, AC15, AC16
- **Deliverable Summary:** Each price level keeps resting orders in time order with 32-bit slot links. Matching starts at the head. Cancel removes one order and keeps the others in order. A rejected command leaves that order unchanged. A resting maximum above `4294967295` returns no book. Commands inside capacity match `OrderBook` events, sequences, `find_order`, and `total_resting_orders`.
- **Dependencies:** ST2

### ST4 - Modify place rules and oracle results
- **Parent Story:** S2
- **Grouped Requirements:** R12, R13, R16
- **Linked Acceptance Criteria:** AC12, AC13, AC14, AC17, AC18, AC19
- **Deliverable Summary:** A same-price modify that does not increase quantity keeps place. A larger quantity or a price change moves the order to the tail. A crossing price change matches at the maker price. Commands inside capacity match `OrderBook` events, sequences, `find_order`, and `total_resting_orders`. `OrderBook` stays unchanged.
- **Dependencies:** ST3

### ST5 - Query methods and oracle query results
- **Parent Story:** S2
- **Grouped Requirements:** R17, R18
- **Linked Acceptance Criteria:** AC20, AC21, AC22, AC23, AC24, AC25
- **Deliverable Summary:** `PooledOrderBook` returns the same `best_bid`, `best_ask`, `spread`, `bid_level_count`, `ask_level_count`, `depth`, and `level_at` results as `OrderBook`. A query returns a copy, does not consume a sequence, and leaves the book unchanged. `level_at` lists resting orders in FIFO order. `check_invariants` is not added. `OrderBook` stays unchanged.
- **Dependencies:** ST4

### ST6 - Create with the price window and the ladder kind
- **Parent Story:** S3
- **Grouped Requirements:** R1, R9, R19, R20
- **Linked Acceptance Criteria:** AC26, AC35
- **Deliverable Summary:** `create` takes the two maxima, the inclusive minimum price, the inclusive maximum price, and `Direct` or `Ring`. An invalid window, a zero maximum, or a resting maximum above `4294967295` returns no book. Earlier create cases run with a covering window.
- **Dependencies:** ST5

### ST7 - Ladder levels, occupancy bitset, and both ladder kinds
- **Parent Story:** S3
- **Grouped Requirements:** R10, R21, R22, R23, R27
- **Linked Acceptance Criteria:** AC27, AC31, AC32, AC33, AC34
- **Deliverable Summary:** Price levels live in the chosen ladder. The occupancy bitset finds the best bid and the best ask. An empty level is cleared. `Direct` and `Ring` use the same window and return the same query results. The ladder does not recenter or grow. `OrderBook` stays unchanged.
- **Dependencies:** ST6

### ST8 - PriceOutsideWindow on add and modify
- **Parent Story:** S3
- **Grouped Requirements:** R24, R25, R26, R27
- **Linked Acceptance Criteria:** AC28, AC29, AC30
- **Deliverable Summary:** An add or modify price outside the window returns `PriceOutsideWindow` and leaves the book unchanged. Existing add and modify rejects keep their own reasons. On add, `PriceOutsideWindow` runs before `CapacityExhausted`. The reject consumes a sequence.
- **Dependencies:** ST7

### ST9 - Id table allocation, lookup, and accepted-id lifetime
- **Parent Story:** S4
- **Grouped Requirements:** R2, R4, R20, R28, R29, R30, R31
- **Linked Acceptance Criteria:** AC36, AC37, AC38, AC43
- **Deliverable Summary:** Create allocates one open-addressing table whose slot count equals the accepted-id maximum. The accepted-id slab is not kept. Lookup hashes the id and probes the table. Order id `0` is valid. Cancel, modify, duplicate detection, and `find_order` use that lookup. An accepted id stays after cancel or fill. `create` returns no book when the table cannot be allocated.
- **Dependencies:** ST8

### ST10 - Full-table CapacityExhausted and oracle results
- **Parent Story:** S4
- **Grouped Requirements:** R5, R7, R32, R33
- **Linked Acceptance Criteria:** AC39, AC40, AC41, AC42, AC44
- **Deliverable Summary:** A full table rejects a new add with `CapacityExhausted` and leaves the book unchanged. Existing add checks and `PriceOutsideWindow` run before that reject. Cancel and modify do not take a new table entry. Commands inside capacity and the window match `OrderBook`. `OrderBook` stays unchanged.
- **Dependencies:** ST9

### ST11 - Allocation observation and no book-storage allocation after create
- **Parent Story:** S5
- **Grouped Requirements:** R34, R35, R36, R37, R38
- **Linked Acceptance Criteria:** AC45, AC46, AC47, AC48, AC49, AC50, AC51
- **Deliverable Summary:** After `create` returns, the S5 test counts allocations while a `PooledOrderBook` command runs. `add`, `cancel`, and `modify` do not allocate the book's own storage, including a shared reject, `PriceOutsideWindow`, and `CapacityExhausted`. The returned event list and the `depth` and `level_at` copies are not counted as book storage. `Ring` matches `Direct`. The public methods and `CommandResult` stay the same.
- **Dependencies:** ST10

### ST12 - Oracle comparison, Epic 2 re-run, and both builds
- **Parent Story:** S5
- **Grouped Requirements:** R39, R40, R41
- **Linked Acceptance Criteria:** AC52, AC53, AC54
- **Deliverable Summary:** The S5 suite re-runs AC1 through AC44 against both books. A command inside capacity and the price window matches `OrderBook`. A capacity or price-window reject is checked on `PooledOrderBook` only. The Debug build and the sanitizer build both run the tests. No benchmark is added. A check is not weakened. `OrderBook` stays unchanged.
- **Dependencies:** ST11
