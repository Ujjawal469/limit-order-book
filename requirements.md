# Limit Order Book & Matching Engine — Requirements

## 1. Goal

Build a deterministic, single-instrument, **Level-3 (Market-By-Order) Limit Order Book and Matching Engine** in **ISO C++20**.

The engine matches incoming orders against resting orders by strict **Price-Time Priority (FIFO)** with **Maker-Price Execution**. It supports `GTC`, `IOC`, `FOK` and `PostOnly` orders, `Cancel`, and `Modify`. It emits structured events for every command and exposes read-only market-data queries.

- Synchronous, single-threaded, in-memory. No networking, threads or OS-specific calls.
- Correctness, exact semantics and a clean public API come first. Standard STL containers (`std::map`, `std::list`, `std::unordered_map`) are acceptable. This engine is meant to be simple and obviously correct, so it can act as a reference for later optimised versions.

---

## 2. Vocabulary

1. **Bid:** an order to buy at no higher than its price. A higher bid has better priority.
2. **Ask:** an order to sell at no lower than its price. A lower ask has better priority.
3. **Best Bid / Best Ask (BBO):** the highest resting bid and the lowest resting ask.
4. **Spread:** `best_ask - best_bid`.
5. **Maker:** an order, or the unfilled remainder of one, resting in the book.
6. **Taker:** an incoming order that matches against resting orders.
7. **Uncrossed book:** after every command, if both sides are non-empty, `best_bid < best_ask`.
8. **L2 depth:** per price level, the total open quantity and order count, sorted best to worst.

---

## 3. Data Types

- No `float` or `double` in any price or quantity.
- `Price`: `int64_t`, in integer ticks. It must be `> 0`.
- `Quantity`: `uint64_t`. It must be `> 0`.
- `OrderId`: `uint64_t`, supplied by the caller. It must be unique among active orders.
- `Side`: `Buy` or `Sell`.
- `TimeInForce`: `GTC`, `IOC`, `FOK`, `PostOnly`.
- A monotonically increasing sequence number is assigned to each command, so event order is deterministic.

---

## 4. Matching Rules

### 4.1 Price-Time Priority and Maker Price
- A `Buy` at price `P` matches resting asks while `ask_price <= P`, lowest ask first.
- A `Sell` at price `P` matches resting bids while `bid_price >= P`, highest bid first.
- Within one price level, matching is strictly FIFO.
- Every trade executes at the **resting (maker) order's price**, never the incoming order's price. For example, a Buy at `105` against a resting Ask at `100` trades at `100`.
- Partial fills are allowed. An incoming order can sweep several price levels.
- A fully filled resting order is removed immediately. A price level that becomes empty is removed immediately, so the BBO is always exact.

### 4.2 Order types
1. **`GTC`:** matches whatever crosses. Any unfilled remainder rests at the tail of its price level.
2. **`IOC`:** matches whatever crosses at or better than its limit. Any unfilled remainder is cancelled and never rests.
3. **`FOK`:** fills completely or not at all.
   - Before changing the book or emitting any trade, check that the quantity available at crossing prices is at least the order quantity.
   - If it is not, reject the order with no trades and no change to the book.
   - If it is, fill the whole order.
4. **`PostOnly`:** never takes liquidity.
   - If the order would match any resting order (`buy_price >= best_ask` or `sell_price <= best_bid`), reject it with no trades.
   - Otherwise it rests at its limit price.

---

## 5. Commands

### 5.1 Add
- Input: `OrderId`, `Side`, `Price`, `Quantity`, `TimeInForce`.
- Reject the order, leaving the book unchanged, if any of these hold:
  - `qty == 0`
  - `price <= 0`
  - the `OrderId` is already active
  - the `TimeInForce` value is invalid

### 5.2 Cancel
- Input: `OrderId`.
- Find the resting order in average O(1) time.
- Remove it from its level's FIFO queue, subtract its quantity from the level total, and remove the level if it is now empty.
- Emit `Cancelled` with the remaining quantity. An unknown or already closed `OrderId` is rejected and the book is unchanged.

### 5.3 Modify
- Input: `OrderId`, `new_price`, `new_qty`.
- **Quantity reduced, same price:** change the quantity in place and keep the order's place in the FIFO queue.
- **Quantity increased at the same price, or any price change:** the order loses its place. It is removed and re-inserted as a new order at the tail of the target level. If the new price crosses the opposite best price, it matches immediately.
- Reject an unknown `OrderId`, `new_price <= 0`, or `new_qty == 0` (see Open Points). A rejected modify leaves the book unchanged.

---

## 6. Events

Each command returns an ordered list of events:
- `Accepted(order_id, side, price, qty, time_in_force)`
- `Rejected(order_id, reason)`, with reason one of `InvalidQuantity`, `InvalidPrice`, `DuplicateOrderId`, `UnknownOrderId`, `PostOnlyWouldCross`, `FokInsufficientLiquidity`
- `Trade(maker_id, taker_id, taker_side, price, qty, maker_remaining, taker_remaining)`, with price always the maker's price
- `Cancelled(order_id, cancelled_qty)`
- `Modified(order_id, old_price, new_price, old_qty, new_qty, priority_preserved)`

---

## 7. Queries (read-only)

- `best_bid()` and `best_ask()` return price, total quantity and order count, or empty if the side is empty.
- `spread()` returns the spread, or empty if either side is empty.
- `depth(side, max_levels)` returns the top levels of L2 depth, best first.
- `find_order(order_id)` returns side, price, initial quantity, remaining quantity and filled quantity, or empty if the order is not resting.
- `total_resting_orders()`, `bid_level_count()` and `ask_level_count()`.

---

## 8. Invariants

Provide `check_invariants()` for tests. It must verify:
1. The book is uncrossed.
2. Every resting order has `remaining_qty > 0`, and every level has `order_count > 0` and `total_qty > 0`.
3. For every level, `total_qty` equals the sum of its orders' remaining quantities, and `order_count` equals the number of orders in it.
4. For every accepted order, `filled_qty + remaining_qty + cancelled_qty == initial_qty`.
5. Every resting order is findable by its `OrderId`, and the lookup holds no stale entries.

---

## 9. Build and Verification

- C++20, CMake, with `include/`, `src/` and `tests/`.
- Compile cleanly with `-Wall -Wextra -Wpedantic -Wshadow -Werror`.
- Tests pass cleanly under AddressSanitizer and UndefinedBehaviorSanitizer.
- Identical command sequences produce identical events and identical final state. There is no clock or randomness in the matching code.
- Tests cover:
  - an empty book
  - a no-cross rest
  - an exact fill
  - a partial fill
  - a multi-level sweep
  - FIFO within a level
  - the maker-price rule
  - each order type, including `FOK` leaving the book untouched when it fails and `PostOnly` rejecting when it would cross
  - cancelling the head, middle and tail of a level
  - modify with priority kept, modify with priority lost, and a modify that crosses
  - every rejection path
  - `check_invariants()` after every step

---

## 10. Out of Scope

Custom memory allocators, specialised price-ladder or hash-table structures, market-data protocol parsing, networking, multithreading, iceberg and stop orders, self-trade prevention, auctions, multiple instruments, risk checks, and performance benchmarking.

---

## 11. Open Points

1. Should a `Market` order type be included?
2. Should `Modify` with `new_qty == 0` be rejected or treated as a cancel?
3. Should events be returned as a `std::vector` or delivered through a callback?
4. Should a closed `OrderId` be reusable?
5. Which test framework: GoogleTest, Catch2, or plain asserts?

---

## 12. Sources

1. WK Selph, *How to Build a Fast Limit Order Book* (2011). Data model: ordered price levels, a FIFO queue per level, and an `OrderId` index.
   - https://raman.fyi/books/low-latency-systems-fundamentals/6-23-order-book-references/
2. NASDAQ TotalView-ITCH 5.0 specification. Order add, execute, cancel, delete and replace semantics, and integer prices.
   - https://www.nasdaqtrader.com/content/technicalsupport/specifications/dataproducts/NQTVITCHspecification.pdf
3. NASDAQ OUCH 5.0 specification. Time-in-force semantics and cancel/replace priority rules.
   - https://www.nasdaqtrader.com/content/technicalsupport/specifications/TradingProducts/OUCH5.0.pdf
4. FIX Trading Community, Order State Matrices. Order lifecycle states and quantity accounting.
   - https://www.fixtrading.org/standards/fix-order-state-matrices/
5. Gareth Cooke, *Anvil: Design & Architecture*. Separation of book state, level queues and API.
   - https://garethcooke.com/anvil/architecture
6. `Ali-Haroon3/matchbook`. Reference for `GTC`/`IOC`/`FOK`/`PostOnly` semantics and events.
   - https://github.com/Ali-Haroon3/matchbook
7. `aozmekik/orderbook-cpp`. Reference for invariants and tests.
   - https://github.com/aozmekik/orderbook-cpp
