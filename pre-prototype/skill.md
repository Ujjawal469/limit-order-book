---
name: pre-prototype
description: Transform user Epic or crude requirements into a formal Epic (<topic_name>_epic.md), Decisions (D1..Dn) via the 9-Gate Architect Checklist, and refined Stories (<topic_name>_pre_prototype.md).
---

# Pre-Prototype

Transform the user's Epic or crude requirements (`<project_root>/requirements.md` and user-attached files/prompts) into two structured artifacts:
1. `<project_root>/pre-prototype/<topic_name>_epic.md` (formal Epic specification)
2. `<project_root>/pre-prototype/<topic_name>_pre_prototype.md` (Decision Log `D1..Dn` + refined Jira-style Stories `S1..Sk`)

## Mandatory Context & Input Isolation

Read before taking action:
- `<project_root>/claude.md`
- `<project_root>/project_memory_context.md`
- `<project_root>/requirements.md` (if present) and any files/text explicitly provided by the user in the active session
- Relevant existing code inside `<project_root>/` (only if extending an existing codebase)

**Strict Guardrail:** **NEVER** read from any external `resources/` or reference folder outside `<project_root>/`.

## Mandatory 9-Gate Architect Checklist (Anti-Hallucination Standard)

Before writing final Stories (`S1..Sk`), audit the user's inputs against **all 9 architectural gates** below. For every gate not clearly answered in `requirements.md` or the prompt, raise a Decision query (`D1`, `D2`, ...) via `AskQuestion` (plus any additional project-specific questions needed):

1. **G1 — Problem Scope, Actors & Boundaries:** Who/what are the primary actors or callers, what capabilities are in-scope for this Epic, and what is explicitly out-of-scope?
2. **G2 — Core Functional Flows & Business Rules:** What primary operations, workflows, state transitions, and priority/ordering rules govern behavior?
3. **G3 — Data Model, Types & Precision:** What are the core entities, identifier rules, schemas, numeric precision/units, and persistence expectations?
4. **G4 — Performance, Latency & Scale Targets:** What are the expected throughput targets, latency SLAs, capacity bounds, and concurrency/threading expectations?
5. **G5 — Failure Modes, Error Handling & Invariants:** How should invalid inputs, boundary conditions, capacity exhaustion, rejections, and core invariants behave?
6. **G6 — Interfaces, Protocols & Integration Contracts:** What exact external interfaces are exposed (UI screens, APIs, CLI, wire/message formats, callbacks/events)?
7. **G7 — Environment, Platform & Build Constraints:** Target OS/runtime, language/standard versions, toolchain/compiler constraints, and allowed vs disallowed dependencies?
8. **G8 — Observability, Testing & Benchmark Strategy:** Required verification rigor (unit/integration/differential tests, sanitizers, logging/metrics, performance harnesses)?
9. **G9 — Story Sizing, Priority & Epic Decomposition:** How should the Epic split into independently deliverable, non-overlapping Stories (`S1..Sk`), MVP vs stretch priority, and GitHub tracking?

## Workflow

1. **Ingest & Learn:** Read all user-provided inputs (`requirements.md`, attached context, existing `<project_root>/` files) thoroughly before asking anything.
2. **Audit Gates G1–G9:** Identify what is explicitly known vs missing/ambiguous across `G1..G9` plus any domain-specific gaps.
3. **Ask Decisions via `AskQuestion` (with Domain-Knowledge Fallback):**
   - Ask unresolved gate decisions (`D1`, `D2`, ...) using the **`AskQuestion` question-box UI**, giving feasible concrete options with the strongest choice first marked `(Recommended)`.
   - If the user answers, record their exact choice. If the user defers/skips or leaves technical choices open, apply sound **domain engineering best practices** and explicitly tag them `[Domain Best-Practice Default]` in both outputs.
4. **Create `<topic_name>_epic.md`:** Formalize the Epic from the raw/crude input using the Epic Format below.
5. **Create `<topic_name>_pre_prototype.md`:** Document the `G1..G9` Decision Log (`D1..Dn`) and break the Epic into refined Jira-style Stories (`S1..Sk`) using the Pre-Prototype Format below.
6. **Update Memory:** Update `<project_root>/project_memory_context.md` with the Epic link, active `<topic_name>`, Stories (`S1..Sk`), and Decisions (`D1..Dn`).
7. **Story close-out:** When a story has finished every stage through `/verify` and the verification record is `PASS`, do not leave that story's code only on the local machine. Commit the completed story files if they are still uncommitted, push the branch, and either merge that work to `main` or open a pull request of the code targeting `main`. This close-out is required after the story is done. It does not authorize a commit during `/plan`, `/implement`, or `/verify` before the story is finished. S3 and S4 both finished every stage while their code was still local, so that completed work is submitted as pull request 8: https://github.com/Ujjawal469/limit-order-book/pull/8.

## Required Format 1: `<project_root>/pre-prototype/<topic_name>_epic.md`

```markdown
# Epic: <Epic Title>

## Epic ID / Topic
`<topic_name>`

## Problem Statement & Vision
<Synthesized from user's Epic or crude requirements: why this is needed and target outcome>

## Target Actors & Consumers
- <Actor / Caller / Subsystem 1>
- <Actor / Caller / Subsystem 2>

## Goals & Success Criteria
- <Measurable engineering or product goal 1>
- <Measurable engineering or product goal 2>

## Scope
### In Scope
- <Included capability>

### Out of Scope
- <Explicitly excluded capability>

## Key Constraints & Assumptions
- <Platform, performance, compatibility, or domain constraints>

## Story Index
- **S1:** <Story title>
- **S2:** <Story title>
```

## Required Format 2: `<project_root>/pre-prototype/<topic_name>_pre_prototype.md`

```markdown
# Pre-Prototype: <Epic Title>

## Epic Reference
`pre-prototype/<topic_name>_epic.md`

## Gate Coverage & Decision Log (G1–G9)
- **D1 [G#] - <Decision topic>:** <Chosen option or `[Domain Best-Practice Default]`> — <Rationale>
- **D2 [G#] - <Decision topic>:** <Chosen option or `[Domain Best-Practice Default]`> — <Rationale>

## Refined Stories

### S1 - <Story title>
- **Priority:** <P0 / P1 / P2>
- **Actor / Context:** <Who or which subsystem triggers this>
- **Description / Scope:** <Clear, self-contained behavioral scope>
- **Key Constraints:** <Performance, error-handling, or interface bounds>
- **Dependencies:** <None or prior Story IDs>

### S2 - <Story title>
...

## Open Risks & Ambiguities (if any)
- <Items needing validation during `/prototype` or `/specify`>
```

## Restrictions

During `/pre-prototype`:
- Do **not** read external `resources/` outside `<project_root>/`.
- Do **not** modify implementation code or tests.
- Do **not** generate `spec.md`, `subtasks.md`, `plan.md`, or mockups yet.

## Output Targets

- `<project_root>/pre-prototype/<topic_name>_epic.md`
- `<project_root>/pre-prototype/<topic_name>_pre_prototype.md`
