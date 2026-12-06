# Sub-Tasks: S1 GTC Price-Time Matching

## Epic & Spec Reference
- Epic: `pre-prototype/limit_order_book_epic.md`
- Spec: `specify/limit_order_book_spec.md`
- Accepted prototype: `prototype/limit_order_book_prototype_v1.md`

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
