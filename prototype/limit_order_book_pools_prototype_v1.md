# Prototype v1: E2-S1 Pre-allocated Order Pools

## Status
In review. Pull request: https://github.com/Ujjawal469/limit-order-book/pull/10. This version covers **Epic 2 S1 only**. It does not replace Epic 1 prototype v1 through v5.

## Epic Reference
`pre-prototype/limit_order_book_pools_epic.md`

## Story Coverage
- **S1:** architecture, pool flow, slot states, slab layout, and the worked trace below.
- **S2:** not in this version. Intrusive FIFO lists come later.
- **S3:** not in this version. The price window and the ladder kind come later.
- **S4:** not in this version. The open-addressing id table comes later. S1 only allocates the accepted-id slab.
- **S5:** not in this version. Allocation checks and oracle comparison come later.

## Decisions Used
- **D1:** Keep `OrderBook` unchanged as the oracle, and add a second book.
- **D3:** Construction takes the maximum resting orders and the maximum accepted ids. The pools are allocated then.
- **D7:** A full pool rejects the command and leaves the book unchanged.
- **D13:** `[Domain Best-Practice Default]` The full-pool reason is shown as `CapacityExhausted`. `/specify` confirms the name.
- **D14 [P7]:** The second book type is `PooledOrderBook`. User choice.
- **D15 [P4]:** Each pool is one contiguous slab, allocated at creation and addressed by a 32-bit index. User choice.
- **D16 [P4]:** S1 allocates two slabs: resting-order slots, and accepted-id records. User choice.
- **D17 [P7]:** S1 creation takes only the two maxima. The price window and the ladder kind arrive in S3. User choice.
- **D18 [P1]:** The pools stay internal. Callers create the book and use add, cancel, and modify. User choice.
- **D19 [P6]:** Creation with either maximum equal to 0 returns no book. User choice.
- **D20 [P7]:** Creation is a factory. A successful create allocates both slabs. User choice.

## Diagrams
- [Architecture](mockup/limit_order_book_pools_arch_v1.svg) — P1, P5, P7
- [Pool flow](mockup/limit_order_book_pools_flow_v1.svg) — P2, P6
- [Slot states](mockup/limit_order_book_pools_state_v1.svg) — P3
- [Slab layout](mockup/limit_order_book_pools_memory_v1.svg) — P4
- [Worked trace](mockup/limit_order_book_pools_trace_v1.svg) — P2, with the numbered steps below

## Gate Coverage

### P1 — Component boundaries
The caller talks to `PooledOrderBook`. That book owns the resting slab and the accepted-id slab. The pools are not a public type. `OrderBook` stays beside it and is not modified. There is no network module and no second thread.

### P2 — Critical path
`PooledOrderBook::create(max_resting, max_accepted)` returns a book only when both maxima are greater than 0. A command that needs a new resting order takes one resting index and, for a newly accepted id, one accepted-id index. When the order stops resting, the resting index returns to its free stack. The accepted-id record stays.

### P3 — State lifecycle
A resting slot is free or in use. In use returns to free. An accepted-id record is free or kept. Kept is terminal for that index. A live book starts with both free counts equal to the maxima. A full slab does not destroy the book.

### P4 — Memory layout
Each slab is contiguous and fixed at create. A free-index stack, also allocated at create, names the free slots. Take and return move 32-bit indices. They do not allocate. The resting slab may reuse an index. The accepted-id slab does not reuse a kept index.

### P5 — Concurrency
One caller thread. No lock, queue, or second writer. Create and each command run to completion before the caller continues.

### P6 — Error paths
If either maximum is 0, the factory returns no book. If a command needs a slot and that slab has no free index, the command is rejected, no index is taken, and the book is unchanged. The diagram uses `CapacityExhausted` as the default name. A never-accepted rejected id does not consume an accepted-id slot.

### P7 — Interface
The factory is `PooledOrderBook::create` with the maximum resting-order count and the maximum accepted-id count. It returns no book when either count is 0. After a successful create, the caller uses the same add, cancel, and modify commands as `OrderBook`. The price window and the ladder kind are not S1 arguments.

### P8 — Traceability
S1 is covered by the five diagrams and the trace. S2 through S5 are named as later versions. This prototype is submitted on `approval-for-raw-design` for merge review into `main`.

## Worked Trace
1. `create(0, 3)` returns no book. `create(2, 0)` returns no book.
2. `create(2, 3)` returns a book. Resting free 2. Accepted free 3.
3. Add `#1`, which rests. Resting free 1. Accepted free 2.
4. Add `#2`, which rests. Resting free 0. Accepted free 1.
5. Add `#3`, which would rest. The resting slab is full. Reject. Counts stay 0 and 1.
6. Cancel `#1`. Resting free 1. Accepted free stays 1. `#1` stays accepted.
7. Add `#3`, which rests. Resting free 0. Accepted free 0.
8. Cancel `#2`. Resting free 1. Accepted free stays 0.
9. Add `#4`, which would rest. The accepted-id slab is full. Reject. Counts stay 1 and 0.
10. Add `#1` again. The id is already accepted. This is the existing duplicate reject, and it takes no new slot.

Steps 3, 4, and 7 assume the order rests. A fill that never rests is later matching behaviour. S1 requires that a resting order holds a resting slot, and that every accepted id holds an accepted record.

## Out of Scope for this version
- Changing `OrderBook`.
- Intrusive FIFO links, the price ladder, the occupancy bitset, and the open-addressing table.
- Oracle comparison and the zero-allocation test harness.
- The reject order relative to the existing add and modify checks.
