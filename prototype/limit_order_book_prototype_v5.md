# Prototype v5: S5 Build and Sanitizer Tests

## Status
In review. Pull request 7: https://github.com/Ujjawal469/limit-order-book/pull/7. This version covers **S5 only**. It does not replace v1, v2, v3, or v4. Not accepted until this version is merged to `main`.

## Epic Reference
`pre-prototype/limit_order_book_epic.md`

## Story Coverage
- **S1:** unchanged. Its accepted walkthrough is `prototype/limit_order_book_prototype_v1.md`.
- **S2:** unchanged. Its accepted walkthrough is `prototype/limit_order_book_prototype_v2.md`.
- **S3:** unchanged. Its accepted walkthrough is `prototype/limit_order_book_prototype_v3.md`.
- **S4:** unchanged. Its accepted walkthrough is `prototype/limit_order_book_prototype_v4.md`.
- **S5:** architecture, invariant flow, order states, ledger layout, and the worked trace below.

## Decisions Used
- **D9:** C++20, CMake, `include/`, `src/`, `tests/`, and `-Wall -Wextra -Wpedantic -Wshadow -Werror`.
- **D10:** GoogleTest. The required cases include `check_invariants()` after every step. AddressSanitizer and UndefinedBehaviorSanitizer must be clean.
- **D22:** `check_invariants()` returns `true` when all five checks hold, and `false` when any check fails. Tests assert `true` after each step.
- **D23:** Quantity accounting is kept for every accepted id, including a filled or cancelled order. `find_order` still returns empty when the id is not resting, and it still omits cancelled quantity.
- **D24:** The current Debug build stays without sanitizers. A separate build compiles the same tests with both sanitizers together.
- **D25 [P4]:** A map from each accepted `OrderId` to initial, remaining, filled, and cancelled. The resting index stays the lookup for resting orders only. User choice.
- **D26 [P7]:** A public const method `bool check_invariants() const` on `OrderBook`. It does not change the book or the sequence. User choice.
- **D27 [P2]:** The existing story tests and the S5 coverage call `check_invariants()` after every command. User choice.
- **D28 [P7]:** The sanitizer build is a separate directory beside the existing Debug `build/` in the open project folder. That Debug build stays in place. User choice. This prototype names that directory `build-san/`.

## Diagrams
- [Architecture](mockup/limit_order_book_arch_v5.svg) — P1, P5, P7
- [Invariant flow](mockup/limit_order_book_flow_v5.svg) — P2, P6
- [Resting, closed, and the check result](mockup/limit_order_book_state_v5.svg) — P3
- [Resting index and the accepted ledger](mockup/limit_order_book_memory_v5.svg) — P4
- [Worked trace](mockup/limit_order_book_trace_v5.svg) — P2, with the numbered commands below

## Gate Coverage

### P1 — Component boundaries
One `OrderBook` on the caller's thread. Commands, queries, and `check_invariants()` are methods on that book. The accepted-order ledger belongs to the book. There is no second book, no market-data module, and no network. The Debug build and the sanitizer build compile the same library and the same tests.

### P2 — Critical path
A command runs as it does in v1 through v4. The book updates the ledger when an order is accepted, filled, cancelled, or modified. The test then calls `check_invariants()` and asserts `true`.

The five checks are the ones in `requirements.md`:
1. The book is uncrossed.
2. Every resting order has remaining quantity greater than `0`, and every level has a positive count and a positive total.
3. Each level total equals the sum of its remaining quantities, and each level count equals the number of orders in it.
4. For every accepted id, filled plus remaining plus cancelled equals initial.
5. Every resting order is findable in the resting index, and the index holds no stale entry.

The existing story tests and the S5 coverage both make that call after every command. The same tests run in the Debug build and in the sanitizer build.

### P3 — States
- **Never accepted.** No ledger entry. `find_order` returns empty. A later valid add may use the id.
- **Resting.** The order is in a level, in the resting index, and in the ledger. Remaining quantity is greater than `0`.
- **Closed, still accepted.** The order has filled or been cancelled. Remaining quantity is `0`. It has left the level and the resting index. The ledger entry stays. `find_order` returns empty. A later add is `DuplicateOrderId`.
- **Check result.** `true` lets the test continue. `false` fails the test. The call does not repair the book.

### P4 — Memory
Bids stay ordered highest price first. Asks stay ordered lowest price first. Each price keeps a FIFO list. The resting index holds resting orders only. The accepted ledger holds one entry per accepted id, with initial, remaining, filled, and cancelled. A rejected id is not entered. A closed id stays in the ledger and leaves the resting index. `find_order` does not read the ledger. `check_invariants()` reads the levels, the resting index, and the ledger, and it changes none of them.

### P5 — Threading
The caller thread runs the command, then the check, to completion. There is no queue, lock, or second thread. The sanitizer build is the same single-threaded program.

### P6 — Rejects and failures
A rejected command leaves the book and the ledger unchanged. The rejected id is not entered in the ledger. The test still calls `check_invariants()` and asserts `true`.

If any invariant check fails, `check_invariants()` returns `false` and the test fails. A sanitizer report fails the sanitizer run. Neither result is weakened into a pass.

### P7 — API for S5
```text
check_invariants() const -> true when all five checks hold, otherwise false
```

The call takes no sequence and emits no event. It returns a `bool` by value. `find_order` stays the S4 lookup.

The Debug build stays in `build/` in the open project folder, without sanitizers. The sanitizer build is `build-san/` beside it. Both builds use the same warning flags. The sanitizer build enables AddressSanitizer and UndefinedBehaviorSanitizer together.

### P8 — Traceability
S5 is mapped by the five files in `prototype/mockup/` named `limit_order_book_*_v5.svg`. S1 stays on the v1 files. S2 stays on the v2 files. S3 stays on the v3 files. S4 stays on the v4 files.

## Worked Trace
The picture is `mockup/limit_order_book_trace_v5.svg`. One fresh book. Ledger quantities are initial, remaining, filled, and cancelled.

| Step | Call | Result |
|---|---|---|
| 0 | Empty book | The ledger is empty. `check_invariants()` is `true`. The next sequence is `1`. |
| 1 | Buy `#1`, `100 x 50`, `GTC` | Sequence `1`. `Accepted`. `#1` rests. Ledger `#1` is `50, 50, 0, 0`. The check is `true`. |
| 2 | Buy `#2`, `100 x 30`, `GTC` | Sequence `2`. `Accepted`. Level `100` is `#1` then `#2`. Ledger `#2` is `30, 30, 0, 0`. The check is `true`. |
| 3 | Cancel `#1` | Sequence `3`. `Cancelled(#1, 50)`. `find_order` of `#1` is empty. Ledger `#1` is `50, 0, 0, 50`. `#2` still rests. The check is `true`. |
| 4 | Sell `#3`, `100 x 30`, `GTC` | Sequence `4`. `Accepted`, then one `Trade` of `30` at `100` against `#2`. The book is empty. Ledger `#2` and `#3` are each `30, 0, 30, 0`. The check is `true`. |
| 5 | Buy `#1` again, `100 x 10`, `GTC` | Sequence `5`. Only `DuplicateOrderId`. The ledger is unchanged. `find_order` of `#1` stays empty. The check is `true`. |
| 6 | Buy `#4`, quantity `0` | Sequence `6`. Only `InvalidQuantity`. `#4` is not in the ledger. The check is `true`. |

The next command is sequence `7`. The same commands on the sanitizer build produce the same events, the same ledger, and the same check results.
