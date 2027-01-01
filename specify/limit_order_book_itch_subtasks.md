# Sub-Tasks: E3-S1 ITCH Decoder, E3-S2 MoldUDP64 Sequence and Gaps, and E3-S3 Lock-Free SPSC

## Epic & Spec Reference
- Epic: `pre-prototype/limit_order_book_itch_epic.md`
- Spec: `specify/limit_order_book_itch_spec.md`

## Sub-Task Breakdown (Grouped Requirements)

### ST1 - Frame messages, skip, and report decoder failures
- **Parent Story:** S1
- **Grouped Requirements:** R1, R2, R3, R5, R6, R8, R9, R10, R16
- **Linked Acceptance Criteria:** AC1, AC2, AC5, AC6, AC7, AC8, AC9, AC18
- **Deliverable Summary:** `ItchDecoder` reads a file or a buffer, uses the type byte to find each message length, skips another symbol and a standard unnamed type, and reports `IoError`, `Truncated`, `UnknownType`, and `InvalidSide`. A truncated or unknown type stops that buffer. An invalid side continues.
- **Dependencies:** None

### ST2 - Translate named messages and apply them to PooledOrderBook
- **Parent Story:** S1
- **Grouped Requirements:** R4, R7, R11, R12, R13, R14
- **Linked Acceptance Criteria:** AC3, AC4, AC10, AC11, AC12, AC13, AC14, AC15
- **Deliverable Summary:** `A` and `F` become GTC adds. `D` becomes cancel. `X`, `E`, and `C` reduce remaining quantity or cancel. `U` modifies the original order id. A book reject keeps the book reason and is not a decoder failure.
- **Dependencies:** ST1

### ST3 - File input, oracle boundary, and the worked trace
- **Parent Story:** S1
- **Grouped Requirements:** R2, R14, R15
- **Linked Acceptance Criteria:** AC14, AC16, AC17
- **Deliverable Summary:** A file and a buffer of the same bytes produce the same result. The worked trace holds. `OrderBook` is not fed and is not modified.
- **Dependencies:** ST2

### ST4 - Frame MoldUDP64 packets and track the expected sequence
- **Parent Story:** S2
- **Grouped Requirements:** R17, R18, R20, R21, R26
- **Linked Acceptance Criteria:** AC19, AC21, AC26, AC30, AC31
- **Deliverable Summary:** `MoldUdp64Receiver` reads a packet file or buffer, checks the session, sequence, count, and length-prefixed messages, and passes each ITCH message to `ItchDecoder`. The first accepted packet sets the expected sequence. Count `0` applies no message. A different session is still applied by sequence.
- **Dependencies:** ST3

### ST5 - Record gaps, skip repeats, and reject bad packets
- **Parent Story:** S2
- **Grouped Requirements:** R22, R23, R24, R25
- **Linked Acceptance Criteria:** AC20, AC22, AC23, AC24, AC25
- **Deliverable Summary:** A gap records `Gap` and still applies later messages. A duplicate or older sequence is skipped. A bad packet is `BadPacket` and leaves the book and the expected sequence unchanged. A missing order after a gap keeps the book reject.
- **Dependencies:** ST4

### ST6 - Live UDP multicast and the S2 boundary
- **Parent Story:** S2
- **Grouped Requirements:** R19, R27, R28
- **Linked Acceptance Criteria:** AC27, AC28, AC29
- **Deliverable Summary:** Live receive binds the caller-supplied group, port, and interface, joins the multicast group, and applies one datagram with the same packet rules. `OrderBook` is not fed. The SPSC queue and core pin stay out.
- **Dependencies:** ST5

### ST7 - Create the ring and carry one translated command
- **Parent Story:** S3
- **Grouped Requirements:** R29, R30, R31, R33, R40
- **Linked Acceptance Criteria:** AC32, AC33, AC34, AC35, AC36, AC43
- **Deliverable Summary:** `SpscQueue` accepts a power-of-two capacity. Capacity `0` or a non-power-of-two creates no queue. A new queue is empty. One slot carries one add, cancel, or modify, and a take returns that command.
- **Dependencies:** None

### ST8 - Keep offer order and wait when the ring is full
- **Parent Story:** S3
- **Grouped Requirements:** R32, R34, R35, R36
- **Linked Acceptance Criteria:** AC37, AC38, AC39
- **Deliverable Summary:** Commands leave in offer order. Publication uses `release` and observation uses `acquire`. A full queue makes the producer wait and drops nothing. The worked trace holds on capacity `4`.
- **Dependencies:** ST7

### ST9 - Oracle boundary and the S3 boundary
- **Parent Story:** S3
- **Grouped Requirements:** R37, R38, R39
- **Linked Acceptance Criteria:** AC40, AC41, AC42
- **Deliverable Summary:** `OrderBook` is not fed and is not modified. S3 starts no pipeline thread and pins no core. The S1 and S2 tests still pass.
- **Dependencies:** ST8

### ST10 - Start, pin, and join the two threads
- **Parent Story:** S4
- **Grouped Requirements:** R41, R42, R49, R50, R51
- **Linked Acceptance Criteria:** AC44, AC50, AC51
- **Deliverable Summary:** `ItchPipeline` starts exactly two threads, pins each to the caller-chosen core, and joins both on stop. A bad capacity starts no pipeline.
- **Dependencies:** ST9

### ST11 - Translate on ingress and apply on the matcher
- **Parent Story:** S4
- **Grouped Requirements:** R43, R44, R45, R46, R47, R48, R54
- **Linked Acceptance Criteria:** AC45, AC46, AC47, AC48, AC49, AC55, AC56, AC57, AC58
- **Deliverable Summary:** Ingress reads a buffer or a file, applies the packet rules, and offers translated commands. The matcher applies them. A gap continues. A bad message leaves the book unchanged.
- **Dependencies:** ST10

### ST12 - Live UDP, oracle boundary, and the S4 boundary
- **Parent Story:** S4
- **Grouped Requirements:** R43, R52, R53
- **Linked Acceptance Criteria:** AC52, AC53, AC54
- **Deliverable Summary:** Live UDP uses the pipeline rules. `OrderBook` is not fed. The earlier Epic 3 tests still pass.
- **Dependencies:** ST11

### ST13 - Crafted pipeline gap and bad-message cases
- **Parent Story:** S5
- **Grouped Requirements:** R55, R56, R57, R64
- **Linked Acceptance Criteria:** AC59, AC60, AC61, AC68
- **Deliverable Summary:** The S5 suite crafts a pipeline add, a gap that continues, and a bad packet that leaves the book unchanged.
- **Dependencies:** ST12

### ST14 - Debug and sanitizer builds, and the S5 boundary
- **Parent Story:** S5
- **Grouped Requirements:** R58, R59, R60, R61, R62, R63
- **Linked Acceptance Criteria:** AC62, AC63, AC64, AC65, AC66, AC67
- **Deliverable Summary:** Debug and sanitizer builds both run the S5 suite and the earlier Epic 3 tests. No benchmark is added. The truncated failure in AC7 is not weakened. The discarded later-message sentence is not required. `OrderBook` is not modified.
- **Dependencies:** ST13

