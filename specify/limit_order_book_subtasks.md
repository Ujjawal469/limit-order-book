# Sub-Tasks: S1 GTC and S2 IOC, FOK, and PostOnly

## Epic & Spec Reference
- Epic: `pre-prototype/limit_order_book_epic.md`
- Spec: `specify/limit_order_book_spec.md`
- Accepted prototypes: `prototype/limit_order_book_prototype_v1.md`, `prototype/limit_order_book_prototype_v2.md`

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
