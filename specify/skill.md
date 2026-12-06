---
name: specify
description: Create or refine an implementation-ready specification (spec.md with R1..Rn and AC1..ACm) plus a distinct grouped engineering Sub-tasks breakdown (subtasks.md) from refined Stories and accepted Prototype.
---

# Specify

Create or refine two complementary, strictly separated deliverables:
1. `<project_root>/specify/<topic_name>_spec.md` — Formal Specification (**WHAT** must be true: `R1..Rn`, `AC1..ACm`, `Constraints`, `Out of Scope`, `Status: DRAFT | APPROVED`).
2. `<project_root>/specify/<topic_name>_subtasks.md` — Actionable **Sub-Tasks (`ST1..STp`)** grouping cohesive subsets of Requirements (`R#`) and Acceptance Criteria (`AC#`) under Stories (`S1..Sk`) for planning and GitHub issue sync.

## Mandatory Context & Input Isolation

Read before taking action:
- `<project_root>/claude.md`
- `<project_root>/project_memory_context.md`
- `<project_root>/requirements.md` (and user-attached files if present)
- `<project_root>/pre-prototype/<topic_name>_epic.md`
- `<project_root>/pre-prototype/<topic_name>_pre_prototype.md`
- Accepted `<project_root>/prototype/<topic_name>_prototype_v<N>.md` and assets in `<project_root>/prototype/mockup/`
- Relevant existing repository files inside `<project_root>/` when needed

**Strict Guardrail:** **NEVER** read from external `resources/` outside `<project_root>/`.

## Workflow

1. **Confirm Prototype Acceptance & Open Back-Loop:** Verify the active prototype version is accepted/merged from `approval-for-raw-design`. If specification analysis reveals that the prototype/mockup itself needs design changes, **reopen `/prototype`** (`_v(N+1)` -> `approval-for-raw-design` re-approval) before finalizing the spec.
2. **Author Requirements (`R1..Rn`) & Acceptance Criteria (`AC1..ACm`):** Convert refined Stories (`S1..Sk`) into sequential, stable, independently understandable requirement statements and observable/testable acceptance criteria.
3. **Identify & Surface Ambiguities:**
   - Do **not** silently convert materially ambiguous requirements into expected behavior.
   - Ask clarifying queries via **`AskQuestion`** with feasible options and `(Recommended)` markers.
   - Any ambiguity still requiring user resolution before implementation-readiness must be listed explicitly in `spec.md`.
4. **Create `<topic_name>_spec.md`:** Write using the Specification Format below (initial `## Status` is always `DRAFT`).
5. **Create `<topic_name>_subtasks.md`:** Group cohesive subsets of `R#` + `AC#` belonging to each Story (`S#`) into distinct engineering **Sub-tasks (`ST1`, `ST2`, ...)**—do **not** duplicate `spec.md` 1-to-1 per single requirement; instead group related requirements that form a logical unit of implementation and verification.
6. **Validate Logically:** Check internal consistency across `Intent`, `Requirements`, `Acceptance Criteria`, `Sub-Tasks`, `Constraints`, and `Out of Scope`.
7. **Update Memory:** Record `S# -> ST# -> R# -> AC#` mapping and `Status: DRAFT` in `<project_root>/project_memory_context.md`.

## Required Format 1: `<project_root>/specify/<topic_name>_spec.md`

```markdown
# Specification: <Feature / Epic Name>

## Status
DRAFT

## Intent
Describe why the change is required and the outcome it must provide.

## Story Coverage
- **S1 (<Story title>):** R1, R2
- **S2 (<Story title>):** R3, R4

## Requirements

### R1 - <Requirement title>
<Requirement statement>

### R2 - <Requirement title>
<Requirement statement>

## Acceptance Criteria

### AC1 - <Acceptance criterion title>
Requirements: R1
<Observable or testable condition>

### AC2 - <Acceptance criterion title>
Requirements: R1, R2
<Observable or testable condition>

## Constraints
- <Constraint>

## Out of Scope
- <Explicitly excluded behavior>

## Unresolved Ambiguities (if any)
- <Explicitly listed ambiguity blocking APPROVED status>
```

## Required Format 2: `<project_root>/specify/<topic_name>_subtasks.md`

```markdown
# Sub-Tasks: <Feature / Epic Name>

## Epic & Spec Reference
- Epic: `pre-prototype/<topic_name>_epic.md`
- Spec: `specify/<topic_name>_spec.md`

## Sub-Task Breakdown (Grouped Requirements)

### ST1 - <Cohesive Sub-task Title>
- **Parent Story:** S1
- **Grouped Requirements:** R1, R2
- **Linked Acceptance Criteria:** AC1, AC2
- **Deliverable Summary:** <What cohesive unit this sub-task delivers>
- **Dependencies:** <None or prior ST#>

### ST2 - <Cohesive Sub-task Title>
- **Parent Story:** S1 / S2
- **Grouped Requirements:** R3, R4
- **Linked Acceptance Criteria:** AC3, AC4
- **Deliverable Summary:** <What cohesive unit this sub-task delivers>
- **Dependencies:** ST1
```

## Requirement & Acceptance-Criteria Rules

**Requirements must:**
- Use sequential stable IDs (`R1`, `R2`, `R3`, ...); **do not renumber existing requirements merely for presentation**.
- Describe required behavior without prematurely deciding implementation internals.
- Be independently understandable.

**Acceptance criteria must:**
- Use stable IDs (`AC1`, `AC2`, `AC3`, ...).
- Describe observable or testable outcomes (avoid vague conditions such as *"works correctly"*).
- Reference applicable requirements (`Requirements: R1, R2`).

## Restrictions

During `/specify`:
- Do **not** read external `resources/` outside `<project_root>/`.
- Do **not** modify implementation code or tests.
- Do **not** create an implementation plan (`plan.md`).
- Do **not** implement the requirement.
- **Do not mark the specification `APPROVED` yourself** (only the user can change `DRAFT` -> `APPROVED`).

## Completion

Present:
- Specification path (`<project_root>/specify/<topic_name>_spec.md`) and Sub-tasks path (`<project_root>/specify/<topic_name>_subtasks.md`);
- Summary (`R1..Rn`, `AC1..ACm`, `ST1..STp`);
- Unresolved ambiguities, if any;
- Whether any prototype adjustment is needed (open back-loop to `/prototype`);
- Readiness for user review (`Status` remains `DRAFT` until explicitly approved by the user).
