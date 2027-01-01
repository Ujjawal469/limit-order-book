# Sub-Tasks: E4-S1 Iceberg and Reserve, E4-S2 Stop and Stop-Limit, E4-S3 Self-Trade Prevention, E4-S4 Auction Uncrossing, E4-S5 Multi-Instrument Routing, E4-S6 Pre-Trade Risk Limits, and E4-S7 Tests

## Epic & Spec Reference
- Epic: `pre-prototype/limit_order_book_advanced_epic.md`
- Spec: `specify/limit_order_book_advanced_spec.md`

## Sub-Task Breakdown (Grouped Requirements)

### ST1 - Iceberg entry, rejects, and display rest
- **Parent Story:** S1
- **Grouped Requirements:** R1, R2, R3, R5, R11, R12
- **Linked Acceptance Criteria:** AC1, AC6, AC7, AC8, AC13, AC14
- **Deliverable Summary:** `add_iceberg` accepts a valid `GTC` iceberg, rests only the display quantity, and rejects a bad display or total with `InvalidQuantity`. Existing price, duplicate-id, time-in-force, window, and capacity rejects still apply.
- **Dependencies:** None

### ST2 - Match, replenish, and display-only queries
- **Parent Story:** S1
- **Grouped Requirements:** R4, R6, R7, R8, R16
- **Linked Acceptance Criteria:** AC2, AC3, AC4, AC12, AC16
- **Deliverable Summary:** An iceberg matches its full total quantity. A full display fill replenishes from the reserve and joins the tail. A partial display fill keeps its place. Queries show only the display quantity. Replenishment emits no extra event.
- **Dependencies:** ST1

### ST3 - Cancel, time in force, and the S1 boundary
- **Parent Story:** S1
- **Grouped Requirements:** R9, R10, R13, R14, R15
- **Linked Acceptance Criteria:** AC5, AC9, AC10, AC11, AC15
- **Deliverable Summary:** Cancel removes the full iceberg remainder. `IOC`, `FOK`, and `PostOnly` use the total quantity and the existing reject rules. `modify` is unchanged. `OrderBook` is unchanged.
- **Dependencies:** ST1, ST2

### ST4 - Stop entry, arming, and rejects
- **Parent Story:** S2
- **Grouped Requirements:** R17, R18, R25, R26
- **Linked Acceptance Criteria:** AC17, AC23, AC24, AC28
- **Deliverable Summary:** `add_stop` and `add_stop_limit` arm a hidden stop, reject a bad quantity or price, and consume a sequence.
- **Dependencies:** ST1

### ST5 - Trigger, entry, and cancel
- **Parent Story:** S2
- **Grouped Requirements:** R19, R20, R21, R22, R23, R24, R27, R28
- **Linked Acceptance Criteria:** AC18, AC19, AC20, AC21, AC22, AC25, AC26, AC27
- **Deliverable Summary:** A qualifying trade triggers armed stops in arrival order. A stop matches and does not rest. A GTC stop-limit may rest. Cancel removes an armed stop. S1 tests still pass. `OrderBook` stays unchanged.
- **Dependencies:** ST4

### ST6 - Participant entry and the self-trade match rule
- **Parent Story:** S3
- **Grouped Requirements:** R29, R30, R31, R32, R33, R38, R41
- **Linked Acceptance Criteria:** AC29, AC30, AC31, AC32, AC37
- **Deliverable Summary:** Participant overloads accept an id. A missing participant id still matches. A same-participant resting order is cancelled and the incoming order continues. The cancel uses the incoming command sequence.
- **Dependencies:** ST5

### ST7 - Iceberg, stop, time in force, modify, and the S3 boundary
- **Parent Story:** S3
- **Grouped Requirements:** R34, R35, R36, R37, R39, R40
- **Linked Acceptance Criteria:** AC33, AC34, AC35, AC36, AC38, AC39, AC40
- **Deliverable Summary:** Self-trade prevention cancels a whole iceberg, applies to a triggered stop and to modify, excludes same-participant quantity from FOK, and rejects a same-participant PostOnly cross. S1 and S2 tests still pass. `OrderBook` stays unchanged.
- **Dependencies:** ST6

### ST8 - Auction start, rest, and rejects
- **Parent Story:** S4
- **Grouped Requirements:** R42, R43, R48, R49, R52, R55
- **Linked Acceptance Criteria:** AC41, AC42, AC46, AC47, AC48, AC49, AC53
- **Deliverable Summary:** `start_auction` opens an auction. GTC orders rest without matching. Bad auction calls and non-GTC entries are rejected. Cancel still removes a resting order.
- **Dependencies:** ST7

### ST9 - Uncross price, remainder, and the S4 boundary
- **Parent Story:** S4
- **Grouped Requirements:** R44, R45, R46, R47, R50, R51, R53, R54, R56
- **Linked Acceptance Criteria:** AC43, AC44, AC45, AC50, AC51, AC52, AC54
- **Deliverable Summary:** Uncross maximizes executable quantity, breaks ties by the reference price and then the higher price, skips a same-participant pair, and leaves unmatched quantity resting. A closing auction uses the same rule. `OrderBook` stays unchanged.
- **Dependencies:** ST8

### ST10 - Router create, rejects, and queries
- **Parent Story:** S5
- **Grouped Requirements:** R57, R58, R61, R63, R65, R66
- **Linked Acceptance Criteria:** AC55, AC59, AC61, AC62
- **Deliverable Summary:** `InstrumentRouter::create` builds one book per instrument. An unknown instrument command is `UnknownInstrument`. Queries name one instrument. Empty or duplicate create ids return no router.
- **Dependencies:** ST9

### ST11 - Routed commands, isolation, and the S5 boundary
- **Parent Story:** S5
- **Grouped Requirements:** R59, R60, R62, R64, R67, R68
- **Linked Acceptance Criteria:** AC56, AC57, AC58, AC60, AC63, AC64, AC65, AC66
- **Deliverable Summary:** A known instrument command runs on that book only. Books do not match across instruments. The same order id may rest on two instruments. S1 through S4 tests still pass. `OrderBook` stays unchanged.
- **Dependencies:** ST10

### ST12 - Risk setter and rejects
- **Parent Story:** S6
- **Grouped Requirements:** R69, R70, R71, R73, R74, R75, R76, R77, R78
- **Linked Acceptance Criteria:** AC67, AC68, AC69, AC70, AC71, AC72, AC73
- **Deliverable Summary:** `set_risk_limits` stores the three limits. A quantity, notional, or collar breach is rejected and leaves the book unchanged. A limit of `0` disables that check.
- **Dependencies:** ST11

### ST13 - Checked commands and the S6 boundary
- **Parent Story:** S6
- **Grouped Requirements:** R72, R79, R80, R81, R82, R83, R84
- **Linked Acceptance Criteria:** AC74, AC75, AC76, AC77, AC78, AC79, AC80, AC81
- **Deliverable Summary:** Entry, iceberg, stop, and modify commands are checked. A triggered stop is checked again. The router setter stays on one instrument. S1 through S5 tests still pass. `OrderBook` stays unchanged.
- **Dependencies:** ST12

### ST14 - Combined suite and kept story suites
- **Parent Story:** S7
- **Grouped Requirements:** R85, R86, R87, R88, R89, R90, R91, R94, R95
- **Linked Acceptance Criteria:** AC82, AC83, AC84, AC85, AC86, AC87, AC88, AC91
- **Deliverable Summary:** The existing Epic 4 story suites stay. The combined suite re-runs one crafted worked trace for iceberg, stop, self-trade, auction, routing, and risk. S7 adds no product behavior.
- **Dependencies:** ST13

### ST15 - Debug and sanitizer builds, and the S7 boundary
- **Parent Story:** S7
- **Grouped Requirements:** R92, R93, R96, R97, R98, R99
- **Linked Acceptance Criteria:** AC89, AC90, AC92, AC93, AC94, AC95
- **Deliverable Summary:** The Debug build and the sanitizer build both run the Epic 4 tests. `OrderBook` stays unchanged. No benchmark is added. Epic 3 and Epic 1 were later verified separately and are now `PASS`.
- **Dependencies:** ST14

