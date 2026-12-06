# Spec-Driven Development & Enhanced SDLC Guide (`claude.md`)

This project uses a portable, project-agnostic **Enhanced Spec-Driven Development (SDLC)** workflow combining strict requirement traceability, evidence-driven verification, Epic/Story/Sub-task decomposition, mandatory anti-hallucination gate checklists, and versioned GitHub-gated prototyping.

> **Self-Contained Context Rule:** All pipeline rules, formats, gates, and state live inside this directory's `claude.md`, `project_memory_context.md`, stage `skill.md` files, and stage artifacts. Never rely on prior chat memory.

---

## 1. Core Principle & Input Isolation Guardrail

**Requirements are the source of truth.**

- **Strict Input Isolation (CRITICAL):**
  - Stages inside this project directory (`<project_root>/`) must **ONLY** read requirements from `<project_root>/requirements.md` (or crude requirement files/prompts explicitly provided or attached by the user in the active session).
  - Stages must **NEVER** read, copy, or infer requirements from any external `resources/` or personal reference folder outside `<project_root>/`. External `resources/` folders exist strictly for human study so they never contaminate or bias product requirements.
- **No Skipping & No Mixing Responsibilities:**
  - `pre-prototype/<topic_name>_epic.md` — formal **Epic** definition synthesized from user inputs.
  - `pre-prototype/<topic_name>_pre_prototype.md` — Decision Log (`D1..Dn` mapped to `G1..G9`) and refined Jira-style **Stories (`S1..Sk`)**.
  - `prototype/<topic_name>_prototype_v<N>.md` + `prototype/mockup/*_v<N>.*` — visual UI screens and/or non-UI `.svg`/`.drawio` architecture & flow diagrams mapped to `P1..P8`.
  - `specify/<topic_name>_spec.md` — defines **WHAT** must be true (`R1..Rn`, `AC1..ACm`, `Constraints`, `Out of Scope`, `Status: DRAFT | APPROVED`).
  - `specify/<topic_name>_subtasks.md` — groups cohesive subsets of `R#` + `AC#` under Stories (`S#`) into actionable engineering **Sub-tasks (`ST1..STp`)** (distinct from `spec.md`).
  - `plan/<topic_name>_plan.md` — defines **HOW** the approved specification will be implemented (`Files`, `Changes`, `Tests`, `Verification` per `R#` / `ST#`).
  - `verify/<topic_name>_verification.md` — records **EVIDENCE** proving whether implementation satisfies every `R#` and `AC#` (`PASS | FAIL | UNVERIFIED`).

---

## 2. Full Lifecycle & Open Back-Loops

```text
requirements.md / raw prompt
   |
   v
/pre-prototype  --->  /prototype [GitHub PR: approval-for-raw-design -> main]  --->  /specify [DRAFT -> user APPROVED]  --->  /plan  --->  /implement  --->  /verify
                          ^                                                               |                                      |             |
                          |______________ (Open back-loop if spec alters design) _________|                                      |             |
                                          ^                                                                                      |             |
                                          |________________ (Stop & return if spec wrong or ambiguous) __________________________|_____________|
```

**Mandatory Stage Chaining:**
1. Every stage **must** read `<project_root>/claude.md` and `<project_root>/project_memory_context.md` before taking action.
2. Every downstream stage **must** read all preceding stage outputs inside `<project_root>/` as mandatory context.
3. After completing or amending any stage, update `<project_root>/project_memory_context.md`.

---

## 3. Artifact Layout & Naming

All paths below are relative to the active `<project_root>/` directory:

| Stage | Command | Stage Skill File | Output Artifact(s) |
|---|---|---|---|
| 0. Raw Input | *(User-provided)* | — | `requirements.md` *(formal Epic or crude notes)* |
| 1. Pre-Prototype | `/pre-prototype` | `pre-prototype/skill.md` | `pre-prototype/<topic_name>_epic.md` + `pre-prototype/<topic_name>_pre_prototype.md` |
| 2. Prototype | `/prototype` | `prototype/skill.md` | `prototype/<topic_name>_prototype_v<N>.md` + `prototype/mockup/<topic_name>_*_v<N>.{svg,drawio,html}` |
| 3. Specify | `/specify` | `specify/skill.md` | `specify/<topic_name>_spec.md` + `specify/<topic_name>_subtasks.md` |
| 4. Plan | `/plan` | `plan/skill.md` | `plan/<topic_name>_plan.md` |
| 5. Implement | `/implement` | `implement/skill.md` | Repository source code & tests (mapped from `plan.md`) |
| 6. Verify | `/verify` | `verify/skill.md` | `verify/<topic_name>_verification.md` |

Use `<topic_name>` consistently in `snake_case` across all 6 stages for a feature/epic.

---

## 4. Epic -> Story -> Sub-Task & Stable Identifier Standard

1. **Epic (`<topic_name>_epic.md`):** Formalized during `/pre-prototype` from `requirements.md` (whether the user supplied a full Epic or crude notes).
2. **Stories (`S1`, `S2`, ...):** Created during `/pre-prototype` inside `<topic_name>_pre_prototype.md` as refined, non-overlapping Jira-style stories, then visualized in `/prototype`.
3. **Requirements (`R1`, `R2`, `R3`, ...):** Created during `/specify` inside `<topic_name>_spec.md` using sequential, stable IDs describing **WHAT** must be true. **Do not renumber existing requirements merely for presentation.**
4. **Acceptance Criteria (`AC1`, `AC2`, `AC3`, ...):** Created during `/specify` inside `<topic_name>_spec.md`. Every acceptance criterion uses a stable ID, defines an observable or testable condition (never vague phrases such as *"works correctly"*), and **must reference one or more Requirements (`R1`, `R2`, ...)**.
5. **Sub-Tasks (`ST1`, `ST2`, ...):** Created during `/specify` inside `<topic_name>_subtasks.md`. Each Sub-task groups a cohesive subset of requirements (`R#`) and acceptance criteria (`AC#`) under its parent Story (`S#`)—not a redundant 1-to-1 copy of every requirement—for clean engineering execution and GitHub issue synchronization.
6. **Decisions (`D1`, `D2`, `D3`, ...):** Ambiguities and architectural choices resolved during discovery/design.

---

## 5. Mandatory Gate Checklists, Question-Box & Domain Fallback

1. **Anti-Hallucination Gate Principle:** `/pre-prototype` and `/prototype` each enforce a mandatory stage-specific Gate Checklist defined in their `skill.md`. The agent must audit all inputs against every gate **first**, never silently invent unstated product scope, and ask unresolved gates + necessary context-specific questions.
2. **Interactive Question-Box (`AskQuestion` tool):**
   - Present queries via the structured **`AskQuestion` UI** rather than plain-text bullet lists.
   - Provide feasible discrete options for each question and place the best engineering option first with **`(Recommended)`** at the end of its label.
3. **Domain-Knowledge Fallback (when user declines/skips details):**
   - If the user indicates a question is optional/deferred or leaves engineering details open for the agent to decide, apply sound first-principles domain engineering practices and label those choices explicitly as `[Domain Best-Practice Default]` in the artifact so they remain transparent and reviewable.

---

## 6. Dual Approval Gates, GitHub Connector & Git MCP

Project MCP servers (`git` and `github`) are configured in `.cursor/mcp.json` to support branch operations, pushes, PR reviews, and Epic/Story/Sub-task issue synchronization.

1. **Gate 1 — Prototype Raw Design Gate (GitHub Branch PR):**
   - Prototype iterations are versioned (`_v1`, `_v2`, ...) with visual assets in `prototype/mockup/`.
   - Prototype versions are committed to branch **`approval-for-raw-design`** and pushed/PR'd on GitHub for review.
   - Only when `approval-for-raw-design` is approved and merged into `main` is that prototype version accepted for `/specify`. Otherwise, iterate to `_v(N+1)`.
   - **Open Back-Loop:** If `/specify` reveals that the design/UI/flow needs changes, reopen `/prototype`, produce `_v(N+1)`, re-submit on `approval-for-raw-design` for merge approval, and then resume `/specify`.
2. **Gate 2 — Specification Status Gate (`DRAFT` vs `APPROVED`):**
   - Every `<topic_name>_spec.md` starts with `## Status` = `DRAFT`.
   - **Only the user can approve a specification** (mark `APPROVED`). The agent must never mark `spec.md` as `APPROVED`.
   - **Do not plan or implement a `DRAFT` specification.** Both `/plan` and `/implement` must stop immediately if `spec.md` is not `APPROVED`.
3. **Git Restrictions in `/plan`, `/implement`, `/verify`:**
   - Do **not** automatically commit, push, rewrite Git history, or discard unrelated existing changes during `/implement` (or `/plan`/`/verify`).

---

## 7. Implementation, Verification & Traceability Rules

- **Implementation Discipline:** Smallest necessary change mapped to an `R#` / `ST#`, `APPROVED` `spec.md`, and `plan.md`. No opportunistic cleanup, unrelated refactoring, or unrelated file edits. Stop & report conflicts between `spec.md` and `plan.md`, or defects in `spec.md`.
- **Verification Discipline:** Implementation existence does **not** prove correctness. Every `R#` and `AC#` receives `PASS`, `FAIL`, or `UNVERIFIED` backed by concrete evidence (automated tests, build results, static analysis, benchmarks/runtime output, or direct inspection when automated verification is impractical). Never weaken tests/ACs or convert `UNVERIFIED` to `PASS` by assumption.
- **Final Status Rules:** If any required `R#` or `AC#` is `FAIL` -> overall `FAIL`; else if any remains `UNVERIFIED` -> overall `UNVERIFIED` (must not report complete); else -> `PASS`.
- **8-Point Traceability:** Every change must trace: `Requirement (R#) -> Sub-Task (ST#) -> Spec -> Plan -> Implementation -> Evidence -> Acceptance Criteria (AC#) -> Verification Status`.
