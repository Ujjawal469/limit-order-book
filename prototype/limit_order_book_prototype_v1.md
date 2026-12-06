# Prototype v1: S1 GTC Price-Time Matching

## Status
Accepted. Merged to `main` by https://github.com/Ujjawal469/limit-order-book/pull/1 at `ef56433`. This version covers **S1 only**. S2, S3, S4, and S5 are not in these diagrams.

## Epic Reference
`pre-prototype/limit_order_book_epic.md`

## Story Coverage
- **S1:** architecture, add flow, order states, memory layout, and the worked trace below.
- **S2–S5:** no diagram in v1.

## Decisions Used
- **D2:** price-time priority, maker price, GTC rest-or-match. No `Market` order.
- **D3:** integer price and quantity. An accepted id is never reusable.
- **D4:** one thread. `std::map`, `std::list`, and `std::unordered_map`.
- **D7 / D8:** the command returns a sequence number and an ordered `std::vector` of events.
- **D12:** `Accepted` for the original quantity, then one `Trade` per fill. A remainder rests with no extra event. A full fill emits no `Cancelled`.
- **D13:** the add flow shows three rejects. Each leaves the book unchanged.

## Diagrams
- [Architecture](mockup/limit_order_book_arch_v1.svg) — P1, P5, P7
- [Add flow](mockup/limit_order_book_flow_v1.svg) — P2, P6
- [Order states](mockup/limit_order_book_state_v1.svg) — P3
- [Memory layout](mockup/limit_order_book_memory_v1.svg) — P4
- [Worked trace](mockup/limit_order_book_trace_v1.svg) — P2, with the maker-price sweep in numbers

## Gate Coverage

### P1 — Component boundaries
One `OrderBook` on the caller's thread. `add` validates, matches, and rests. Bids, asks, and the two indexes live inside the book. There is no separate matcher, no network, and no second module in S1.

### P2 — Critical path
`add(id, side, price, qty, GTC)` assigns the next sequence number, appends `Accepted` with the original quantity, then matches while the order still has quantity and the opposite side crosses. A buy matches asks at or below its limit, lowest ask first. A sell matches bids at or above its limit, highest bid first. Inside one price, the oldest order is first. The trade price is the maker's price. Each fill appends one `Trade`. A filled maker is removed immediately. An empty level is removed immediately. If the taker still has quantity, it is inserted at the tail of its price level and no further event is emitted. If the taker quantity reaches 0, it is not inserted and `Cancelled` is not emitted.

### P3 — States
- **Rejected.** Terminal. The order is not in the book and the id is not stored.
- **Resting.** In a FIFO level with remaining quantity greater than 0. A partial fill stays in this state.
- **Filled.** Terminal. Removed at once. The id remains accepted, so it cannot be added again. It is not in the resting index.

S1 has no cancel state and no modify state.

### P4 — Memory
- Bids are a `std::map` ordered highest price first, so `begin()` is the best bid.
- Asks are a `std::map` ordered lowest price first, so `begin()` is the best ask.
- Each level is a `std::list` of orders, oldest at the head, plus the level's total quantity and order count.
- `resting_index` maps an id to its list node and contains only orders still in a level.
- `accepted_ids` keeps every id that has been `Accepted`, including ids whose orders have filled.
- An order stores id, side, price, initial quantity, remaining quantity, and filled quantity. Cancelled quantity is 0 in S1.
- Price is `int64_t`. Quantity is `uint64_t`.

### P5 — Concurrency
One caller thread. The caller waits until `add` returns. No mutex, no atomic, no queue, and no second thread.

### P6 — Rejects
Before `Accepted` and before any book change:

| Condition | Result |
|---|---|
| `qty == 0` | `Rejected` / `InvalidQuantity` |
| `price <= 0` | `Rejected` / `InvalidPrice` |
| id already accepted | `Rejected` / `DuplicateOrderId` |

The sequence number is still returned. The id from a rejected add is not stored. Other reject reasons belong to S4 and are not on this diagram.

### P7 — API for S1
```text
CommandResult add(OrderId id, Side side, Price price, Quantity qty, TimeInForce tif)

CommandResult
  sequence
  events    ordered vector
```

S1 calls this with `GTC` only. Event fields used here:

- `Accepted(order_id, side, price, qty, time_in_force)` with the original quantity
- `Rejected(order_id, reason)`
- `Trade(maker_id, taker_id, taker_side, price, qty, maker_remaining, taker_remaining)` with the maker's price

### P8 — Traceability
S1 is mapped by all five files in `prototype/mockup/` named `limit_order_book_*_v1.svg`. S2–S5 are intentionally absent, so this version is not the prototype for the whole epic.

## Worked Trace
The picture is `mockup/limit_order_book_trace_v1.svg`.

| Step | Command | Result |
|---|---|---|
| 1 | Buy #1, 100 x 50, GTC | Rests. `Accepted` only. |
| 2 | Buy #2, 100 x 30, GTC | Joins the tail at 100, behind #1. |
| 3 | Buy #3, 102 x 20, GTC | New best bid. |
| 4 | Sell #4, 105 x 40, GTC | Does not cross. Rests. Spread is 3. |
| 5 | Sell #5, 99 x 60, GTC | `Accepted`, then a trade of 20 at 102 against #3, then a trade of 40 at 100 against #1. #5 does not rest. |
| 6 | Add #1 again | `Rejected` / `DuplicateOrderId`. Book unchanged. |
| 7 | Buy #9 at price 0 | `Rejected` / `InvalidPrice`. Id 9 is not stored. |

After step 5 the bids are `#1 (10)` then `#2 (30)` at 100. Level 102 is gone. The ask is `#4 (40)` at 105. Best bid is below best ask.

## Approval
Review this version in https://github.com/Ujjawal469/limit-order-book/pull/1 on `approval-for-raw-design`. Merge to `main` accepts the S1 raw design. A requested change becomes `_v2` and does not overwrite these `_v1` files.
