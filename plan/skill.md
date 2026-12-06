---
name: plan
description: Create an implementation plan mapped by requirement IDs (R1..Rn) and Sub-tasks (ST1..STp) from an APPROVED SDD specification.
---

# Plan

Create an implementation plan (`<project_root>/plan/<topic_name>_plan.md`) for an **`APPROVED`** specification.

## Preconditions & Input Isolation

Locate and read:
- `<project_root>/claude.md`
- `<project_root>/project_memory_context.md`
- `<project_root>/specify/<topic_name>_spec.md`
- `<project_root>/specify/<topic_name>_subtasks.md`
- Accepted `<project_root>/prototype/<topic_name>_prototype_v<N>.md` for architectural context

**Strict Guardrail:** **NEVER** read from external `resources/` outside `<project_root>/`.

Confirm that `<topic_name>_spec.md` contains:

```markdown
## Status
APPROVED
```

- **If the specification is not `APPROVED`, STOP.**
- Do not plan implementation from an unapproved (`DRAFT`) specification.

## Workflow

1. Read the complete approved specification (`<topic_name>_spec.md`) and grouped sub-tasks (`<topic_name>_subtasks.md`).
2. Identify every requirement (`R1..Rn`), acceptance criterion (`AC1..ACm`), and sub-task (`ST1..STp`).
3. Inspect the repository before deciding how the requirements should be implemented.
4. Read relevant existing implementation files.
5. Read relevant existing tests and benchmarks.
6. Determine the smallest implementation approach that satisfies the specification.
7. Identify files likely to change (or be created for a new component).
8. Identify tests/benchmarks likely to change or be added.
9. Identify appropriate verification commands.
10. Use **`AskQuestion`** only if a genuine implementation-level trade-off needs user selection (with `(Recommended)` first).
11. Create `<project_root>/plan/<topic_name>_plan.md`.
12. Update `<project_root>/project_memory_context.md` with the plan path and status.

## Required Plan Format

```markdown
# Implementation Plan: <Feature / Epic Name>

## Scope
- Specification: `specify/<topic_name>_spec.md`
- Sub-Tasks: `specify/<topic_name>_subtasks.md`

## R1 - <Requirement title> (Sub-Task: ST1)

### Files
- `<file>`

### Changes
- <planned change>

### Tests
- `<test change>`

### Verification
- `<command or verification activity>`

## R2 - <Requirement title>
...

## Final Verification
- `<command>`
- `<command>`
```

## Plan Rules

- Every requirement (`R1..Rn`) must have an explicit implementation path.
- Every planned implementation change must reference at least one requirement (`R#`).
- Tests and verification steps must be associated with relevant requirements.
- Prefer modifying existing implementation over introducing unnecessary new abstractions.
- The plan should describe intended changes, **not** contain raw implementation code.

## Restrictions

During planning:
- Do not modify implementation code.
- Do not modify tests.
- Do not modify `spec.md`.
- Do not silently reinterpret requirements.
- Do not perform unrelated refactoring.
- If repository inspection reveals that the approved specification cannot be implemented as written, **report the conflict rather than changing the requirement** (and route back to `/specify` or `/prototype` if design changes are needed).

## Completion

Before completing the plan, confirm:
- [ ] Every requirement (`R1..Rn`) is covered;
- [ ] Relevant files were inspected;
- [ ] Relevant tests were inspected;
- [ ] Verification commands/activities have been identified;
- [ ] No implementation changes were made.

Report the generated plan path (`<project_root>/plan/<topic_name>_plan.md`).
