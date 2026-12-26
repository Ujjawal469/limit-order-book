# Pre-Prototype: Binary Market Data Protocol and Lock-Free SPSC Pipeline

## Epic Reference
`pre-prototype/limit_order_book_itch_epic.md`

## Gate Coverage & Decision Log (G1–G9)
- **D1 [G1] - ITCH role:** Translate ITCH messages into the existing add, cancel, and modify commands and run the matcher. — User choice. Book reconstruction without the matcher was not chosen.
- **D2 [G1] - Scope:** The Epic 3 row, plus live UDP multicast receive. SBE and FIX were not selected and stay out of this epic. — User choice.
- **D3 [G1] - Book:** `PooledOrderBook` from Epic 2. `OrderBook` stays the unchanged oracle. — User choice.
- **D4 [G2] - Input source:** Both file or buffer input and live UDP multicast. — User choice.
- **D5 [G2] - Named ITCH messages:** Add Order `A`/`F`, Order Executed `E`/`C`, Order Cancel `X`, Order Delete `D`, and Order Replace `U`, as named in the sources section of `requirements.md`. — Stated in `requirements.md`. The mapping of each type onto add, cancel, or modify is not chosen.
- **D6 [G3] - Numeric types:** `Price` stays `int64_t` ticks. `Quantity` stays `uint64_t`. `OrderId` stays `uint64_t`. ITCH integer prices are the precedent named in `requirements.md`. — From `requirements.md` and the existing books. Price scale and field widths are not chosen.
- **D7 [G4] - Threading and the SPSC ring:** Two threads: ingress and matcher, joined by one SPSC queue, each pinned to a caller-chosen core. The SPSC ring uses `acquire` and `release`. This epic sets no latency or throughput target. — User choice for the topology. `acquire` and `release` are stated in the Epic 3 row of `requirements.md`. No latency target follows the verification choice.
- **D8 [G5] - Gap policy:** Record the gap and continue applying later messages. — User choice. Stopping until the missing sequence is present was not chosen.
- **D9 [G5] - Bad message:** Report the error, do not apply that message, and leave the book unchanged. — User choice.
- **D10 [G6] - Interfaces:** File or buffer bytes and live UDP multicast come in. Decoded messages become matcher commands on `PooledOrderBook`. Public type names and the UDP bind shape are not chosen. — User choice for the inputs. The interface shape is left for `/prototype`.
- **D11 [G7] - Build:** `[Domain Best-Practice Default]` ISO C++20, the existing CMake layout, and the existing warning flags. UDP multicast, two threads, and core pinning use OS-specific calls, which Epic 1 excluded and this epic now requires. The exact APIs are not chosen. No new third-party library is named.
- **D12 [G8] - Verification:** GoogleTest with crafted binary messages, gap cases, and the existing sanitizer builds. No benchmark. Historical ITCH replay stays in Epic 5. — User choice.
- **D13 [G9] - Story split:** Five stories, all required. S1 ITCH decoder. S2 MoldUDP64 sequence and gaps. S3 lock-free SPSC. S4 core-pinned pipeline. S5 tests. — User choice.

## Refined Stories

### S1 - ITCH decoder
- **Priority:** P0
- **Actor / Context:** The caller supplies ITCH bytes from a file or buffer.
- **Description / Scope:** Decode the ITCH 5.0 messages named in `requirements.md`: Add Order `A`/`F`, Order Executed `E`/`C`, Order Cancel `X`, Order Delete `D`, and Order Replace `U`. Translate a decoded message into an existing add, cancel, or modify command and run the matcher on `PooledOrderBook`. A truncated, unknown, or otherwise undecodable message is reported, is not applied, and leaves the book unchanged. `OrderBook` is not modified.
- **Key Constraints:** Integer prices and quantities only. The exact mapping from each message type onto add, cancel, or modify is not chosen in this pre-prototype. No live socket is required for this story. No latency target.
- **Dependencies:** None

### S2 - MoldUDP64 sequence and gaps
- **Priority:** P0
- **Actor / Context:** The caller supplies MoldUDP64 bytes from a file or buffer, or the process receives live UDP multicast.
- **Description / Scope:** Track the MoldUDP64 sequence. When a sequence gap is detected, record the gap and continue applying later messages. A truncated or otherwise undecodable packet is reported, is not applied, and leaves the book unchanged. File or buffer input and live UDP multicast are both in this story.
- **Key Constraints:** A recorded gap does not stop later messages. The UDP bind shape is not chosen in this pre-prototype. SBE and FIX stay out.
- **Dependencies:** S1

### S3 - Lock-free SPSC
- **Priority:** P0
- **Actor / Context:** One producer thread and one consumer thread hand work across a ring.
- **Description / Scope:** A lock-free single-producer single-consumer ring buffer uses `acquire` and `release`. The producer is the only writer. The consumer is the only reader. The queue is the handoff named by the Epic 3 row.
- **Key Constraints:** One producer and one consumer. Queue capacity, and what happens when the queue is full, are not chosen in this pre-prototype. No latency target.
- **Dependencies:** None

### S4 - Core-pinned pipeline
- **Priority:** P0
- **Actor / Context:** The caller chooses one core for ingress and one core for the matcher.
- **Description / Scope:** Two threads run the pipeline. The ingress thread receives or reads bytes, applies MoldUDP64 sequence and gap tracking, and decodes ITCH. The matcher thread applies the translated add, cancel, and modify commands on `PooledOrderBook`. One SPSC queue joins the two threads. Each thread is pinned to the caller-chosen core.
- **Key Constraints:** Exactly two threads. `OrderBook` stays the unchanged oracle. The exact pinning API is not chosen in this pre-prototype.
- **Dependencies:** S1, S2, S3

### S5 - Tests
- **Priority:** P0
- **Actor / Context:** The developer builds and runs the suite.
- **Description / Scope:** GoogleTest uses crafted binary messages, gap cases, and bad-message cases. A gap is recorded and later messages continue. A bad message is reported, is not applied, and leaves the book unchanged. The Debug build and the existing sanitizer builds both run these tests. No benchmark is added. Historical ITCH replay stays in Epic 5.
- **Key Constraints:** Tests must not weaken a check to obtain a pass. `OrderBook` stays the oracle and is not modified.
- **Dependencies:** S1, S2, S3, S4

## Story Close-Out
When a story has finished every stage through `/verify` and the verification record is `PASS`, the completed story code must not stay only on the local machine. Commit that story's spec, plan, implementation, tests, and verification if they are still uncommitted, push the branch, and either merge the work to `main` or open a pull request of the code targeting `main`. This close-out happens after the story is done. It does not authorize a commit during `/plan`, `/implement`, or `/verify` before the story is finished. Epic 1 story S5 is still `UNVERIFIED`, so that close-out has not started. Epic 2 pools verification is `PASS`, and that completed code merged to `main` in pull request 16 at `91692fc`.

## Open Risks & Ambiguities (if any)
- The mapping of `A`/`F`, `E`/`C`, `X`, `D`, and `U` onto add, cancel, and modify is not chosen. `E`/`C` is an execution, and the current matcher has no public execute command. `/prototype` or `/specify` should fix the mapping and keep the user's matcher-command choice.
- The time-in-force used for a translated add is not chosen.
- The symbol filter for this single-instrument book is not chosen.
- The ITCH price scale relative to the book's integer ticks is not chosen.
- The UDP multicast bind, interface, and group are not chosen.
- The error names for a bad message and for a recorded gap are not chosen.
- The SPSC capacity, and what happens when the queue is full, are not chosen.
- Duplicate or out-of-order MoldUDP64 sequences, other than a gap, are not chosen.
- The OS APIs for multicast receive and core pinning are not chosen.
- The user chose to record a gap and continue applying later messages. Whether a later message that refers to an order whose earlier message was missing is still applied is not chosen.
- Pull request 16 merged to `main` at `91692fc`. This pre-prototype does not change that merge.
- Epic 1 `/verify` ST17 on 20 Dec 2026 remains `UNVERIFIED`. Starting Epic 3 does not verify those leftover Epic 1 criteria.
