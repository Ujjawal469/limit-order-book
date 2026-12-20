# Sub-Tasks: S1 through S5

## Epic & Spec Reference
- Epic: `pre-prototype/limit_order_book_epic.md`
- Spec: `specify/limit_order_book_spec.md`
- Accepted prototypes: `prototype/limit_order_book_prototype_v1.md`, `prototype/limit_order_book_prototype_v2.md`, `prototype/limit_order_book_prototype_v3.md`, `prototype/limit_order_book_prototype_v4.md`, `prototype/limit_order_book_prototype_v5.md`

## Sub-Task Breakdown (Grouped Requirements)

### ST1 - GTC command result and the three rejects
- **Parent Story:** S1
- **Grouped Requirements:** R1, R2, R3, R4
- **Linked Acceptance Criteria:** AC6, AC7, AC8, AC9, AC10
- **Deliverable Summary:** A GTC add returns a gap-free sequence and an ordered event list. Quantity `0`, a non-positive price, and an already accepted id each return one `Rejected` event and leave the book unchanged. A rejected id is not accepted and may be used later. An accepted id stays rejected forever, including after the order fills.
- **Dependencies:** None

### ST2 - Resting a GTC that does not cross
- **Parent Story:** S1
- **Grouped Requirements:** R5, R9
- **Linked Acceptance Criteria:** AC1, AC2, AC3, AC4
- **Deliverable Summary:** A valid GTC that does not cross emits only `Accepted` and rests at the tail of its price. A higher bid becomes the best bid. A sell above the best bid rests on the ask. After each add the book is uncrossed and each level's quantity and count match its orders.
- **Dependencies:** ST1

### ST3 - Price-time matching and the GTC remainder
- **Parent Story:** S1
- **Grouped Requirements:** R6, R7, R8, R9
- **Linked Acceptance Criteria:** AC5, AC11, AC12
- **Deliverable Summary:** A crossing GTC emits `Accepted` and then one `Trade` per fill, at the maker price, oldest order first inside a price. Filled makers and empty levels disappear before the next fill. A partial maker keeps its place. A remaining taker rests at its limit with no extra event. A fully filled taker does not rest and does not emit `Cancelled`. The same adds always produce the same events and the same book.
- **Dependencies:** ST2

### ST4 - IOC match and cancel the remainder
- **Parent Story:** S2
- **Grouped Requirements:** R10, R13
- **Linked Acceptance Criteria:** AC13, AC18, AC19, AC20, AC25, AC26, AC28
- **Deliverable Summary:** A valid IOC emits `Accepted`, matches by the S1 price-time rules, and never rests. A remainder, including the whole order when nothing crosses, ends the event list with `Cancelled`. A complete fill emits no `Cancelled`. Quantity `0`, a non-positive price, and an already accepted id still reject first.
- **Dependencies:** ST3

### ST5 - FOK all or nothing
- **Parent Story:** S2
- **Grouped Requirements:** R11
- **Linked Acceptance Criteria:** AC14, AC15, AC21, AC22
- **Deliverable Summary:** Before any trade, a FOK checks that crossing size is at least the order quantity. If it is not, the result is `FokInsufficientLiquidity` and the book is unchanged. If it is, the order fills completely, does not rest, and emits no `Cancelled`.
- **Dependencies:** ST3

### ST6 - PostOnly rest or reject
- **Parent Story:** S2
- **Grouped Requirements:** R12
- **Linked Acceptance Criteria:** AC16, AC17, AC23, AC24
- **Deliverable Summary:** A PostOnly that would trade is `PostOnlyWouldCross` and the book is unchanged. A PostOnly that would not trade emits only `Accepted` and rests at the tail of its price. An empty opposite side does not cross.
- **Dependencies:** ST2

### ST7 - S2 ids and the repeated trace
- **Parent Story:** S2
- **Grouped Requirements:** R4, R13, R14
- **Linked Acceptance Criteria:** AC27, AC29
- **Deliverable Summary:** An IOC id stays accepted after `Cancelled`. A filled FOK id stays accepted. A rejected FOK or PostOnly id does not. Running the eight-add trace twice produces the same events and the same book, and the book stays uncrossed.
- **Dependencies:** ST4, ST5, ST6

### ST8 - Cancel a resting order
- **Parent Story:** S3
- **Grouped Requirements:** R15, R16, R20
- **Linked Acceptance Criteria:** AC30, AC31, AC32, AC40, AC45
- **Deliverable Summary:** Cancel of the tail, the middle, or the head emits one `Cancelled` event for the quantity that was resting and leaves the other orders in order. An id that is not resting is `UnknownOrderId` and the book is unchanged. The cancelled id stays accepted.
- **Dependencies:** ST2

### ST9 - Modify in place, move to the tail, or reject
- **Parent Story:** S3
- **Grouped Requirements:** R17, R18, R19, R20
- **Linked Acceptance Criteria:** AC33, AC34, AC35, AC36, AC39, AC41
- **Deliverable Summary:** The same price with a remaining quantity that does not grow emits one `Modified` event and keeps FIFO place. A larger quantity, or a new price that does not cross, loses place and rests at the tail. `new_qty == 0` is `InvalidQuantity` before the price check and the resting-id check.
- **Dependencies:** ST2

### ST10 - A crossing modify and the repeated S3 book
- **Parent Story:** S3
- **Grouped Requirements:** R18, R21
- **Linked Acceptance Criteria:** AC37, AC38, AC42, AC43, AC44
- **Deliverable Summary:** A crossing modify emits `Modified` and then one `Trade` per fill at the maker price. A remainder rests at the new price. A full fill emits no `Cancelled`. A resting `PostOnly` matches instead of rejecting. The same command list run twice produces the same events and the same book.
- **Dependencies:** ST3, ST9

### ST11 - Best prices, spread, and counts
- **Parent Story:** S4
- **Grouped Requirements:** R22, R23, R24, R27
- **Linked Acceptance Criteria:** AC46, AC47, AC48
- **Deliverable Summary:** `best_bid` and `best_ask` return price, total quantity, and order count, or empty. `spread` is the ask price minus the bid price, or empty when either side is empty. The three counts match the resting book. A query takes no sequence and does not change the book.
- **Dependencies:** ST2

### ST12 - Depth without order ids
- **Parent Story:** S4
- **Grouped Requirements:** R25
- **Linked Acceptance Criteria:** AC48, AC49
- **Deliverable Summary:** `depth` walks one side from the best price. Zero levels returns an empty result. A request longer than the book returns only the levels that exist. Each level is price, total, and count, with no order ids.
- **Dependencies:** ST9, ST11

### ST13 - Find a resting order
- **Parent Story:** S4
- **Grouped Requirements:** R26
- **Linked Acceptance Criteria:** AC49, AC54, AC55
- **Deliverable Summary:** `find_order` returns side, price, initial, remaining, and filled for a resting id. It returns empty for a rejected, cancelled, or filled id. It does not return cancelled quantity.
- **Dependencies:** ST3, ST8, ST9

### ST14 - Invalid time in force and the repeated S4 book
- **Parent Story:** S4
- **Grouped Requirements:** R22, R28
- **Linked Acceptance Criteria:** AC50, AC51, AC52, AC53, AC56
- **Deliverable Summary:** After quantity `0`, a non-positive price, and a duplicate id, a time in force outside the four is `InvalidTimeInForce` and the id is not stored. A later valid add of that id is accepted. Running AC48 through AC54 twice produces the same events, sequences, queries, and book.
- **Dependencies:** ST12, ST13

### ST15 - Invariant check and accepted-order accounting
- **Parent Story:** S5
- **Grouped Requirements:** R29, R30, R31
- **Linked Acceptance Criteria:** AC57, AC58, AC59, AC60, AC61, AC62
- **Deliverable Summary:** `check_invariants()` returns `true` only when all five checks hold, and it changes neither the book nor the sequence. Accounting stays for every accepted id, including a filled or cancelled order. `find_order` still returns empty when the id is not resting. A reject leaves that accounting unchanged.
- **Dependencies:** ST14

### ST16 - The check after every command, and the same result twice
- **Parent Story:** S5
- **Grouped Requirements:** R32, R33
- **Linked Acceptance Criteria:** AC63, AC64
- **Deliverable Summary:** The existing story tests and the S5 coverage call `check_invariants()` after every command and assert `true`. The suite covers the cases named in R33. The same commands produce the same events and the same book.
- **Dependencies:** ST15

### ST17 - Debug build and the sanitizer build
- **Parent Story:** S5
- **Grouped Requirements:** R34, R35
- **Linked Acceptance Criteria:** AC65, AC66
- **Deliverable Summary:** The Debug build in `build/` compiles cleanly with the required warning flags and without sanitizers. `build-san/` compiles the same tests with AddressSanitizer and UndefinedBehaviorSanitizer together, and that run is clean. The invariant trace matches the Debug result.
- **Dependencies:** ST16
