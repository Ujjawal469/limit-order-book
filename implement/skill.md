---
name: implement
description: Implement an APPROVED SDD specification strictly according to its implementation plan without auto-committing or altering spec/tests dishonestly.
---

# Implement

Implement an **`APPROVED`** specification strictly according to its implementation plan (`plan.md`).

## Preconditions & Input Isolation

Locate and read:
- `<project_root>/claude.md`
- `<project_root>/project_memory_context.md`
- `<project_root>/specify/<topic_name>_spec.md`
- `<project_root>/specify/<topic_name>_subtasks.md`
- `<project_root>/plan/<topic_name>_plan.md`

**Strict Guardrail:** **NEVER** read from external `resources/` outside `<project_root>/`.

Confirm that `<topic_name>_spec.md` has:

```markdown
## Status
APPROVED
```

- **If the specification is not `APPROVED`, STOP.**
- **If `<topic_name>_plan.md` does not exist, STOP.**
- Do not implement without both prerequisites.

## Workflow

For each planned requirement (`R1`, `R2`, ...):
1. Read the exact requirement from `<topic_name>_spec.md`.
2. Read the corresponding section of `<topic_name>_plan.md`.
3. Read relevant existing source files before changing them.
4. Read relevant existing tests.
5. Implement the smallest change needed to satisfy the requirement.
6. Add or modify tests where required.
7. Run the relevant verification identified by the plan.
8. Inspect failures carefully.
9. Correct implementation when failures are caused by the current change.
10. Continue until all planned requirements have been addressed.

After finishing implementation, update `<project_root>/project_memory_context.md` with changed files and implementation summary.

## Change Discipline

Every implementation change must be explainable by:
- a requirement ID (`R#`);
- the approved specification (`<topic_name>_spec.md`);
- the implementation plan (`<topic_name>_plan.md`).

**Do not:**
- silently change requirements;
- modify the approved specification (`spec.md`);
- change a file merely because an improvement is possible;
- perform opportunistic cleanup;
- perform unrelated refactoring;
- modify unrelated files.

Preserve existing behavior unless the specification requires otherwise.

## Specification Protection

Do not modify `spec.md` during implementation.
If implementation reveals that the specification is wrong, incomplete, contradictory, or materially ambiguous:
1. **STOP.**
2. Explain the issue clearly.
3. Return the workflow to specification refinement (`/specify`, or `/prototype` if raw design must change).
4. Do not silently resolve the issue in code.

## Plan Deviations

If implementation requires a material change outside `plan.md`:
1. **STOP.**
2. Explain:
   - what was discovered;
   - why the existing plan is insufficient;
   - which requirement (`R#`) is affected.
3. Update `plan.md` (confirming via `AskQuestion` if a design decision is needed) before continuing implementation.

Small implementation details that do not alter scope or design intent do not require replanning.

## Testing

Run relevant tests after implementation. When tests fail:
1. Inspect the failure;
2. Determine whether the current implementation caused it;
3. Correct the implementation when appropriate;
4. Rerun the relevant verification.

**Do not modify tests merely to make an incorrect implementation pass.**

## Git

Do **not** automatically:
- commit;
- push;
- rewrite Git history;
- discard unrelated existing changes.

## Completion

Implementation completes when:
- every planned requirement has an implementation;
- planned tests have been added or updated;
- relevant verification has been executed;
- known failures are reported.

**Do not claim that requirements are `VERIFIED`.** Formal requirement verification belongs strictly to `/verify`.
