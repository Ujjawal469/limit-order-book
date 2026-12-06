---
name: verify
description: Verify implementation against an approved SDD specification using concrete evidence and record PASS/FAIL/UNVERIFIED status with full traceability.
---

# Verify

Verify the implementation against the approved specification (`<topic_name>_spec.md`) and record evidence in `<project_root>/verify/<topic_name>_verification.md`.

**Verification is evidence-driven.** Implementation existence alone is **not** evidence that a requirement is satisfied.

## Required Context & Input Isolation

Read:
- `<project_root>/claude.md`
- `<project_root>/project_memory_context.md`
- `<project_root>/specify/<topic_name>_spec.md`
- `<project_root>/specify/<topic_name>_subtasks.md`
- `<project_root>/plan/<topic_name>_plan.md`
- Relevant implementation files
- Relevant tests and verification suites

**Strict Guardrail:** **NEVER** read from external `resources/` outside `<project_root>/`.

Inspect current repository changes (`git status` / `git diff` if in a git repo) when useful.

## Workflow

For every requirement (`R1`, `R2`, ...):
1. Read the exact requirement in `spec.md`.
2. Identify its associated acceptance criteria (`AC#`) and Sub-task (`ST#`).
3. Identify the planned implementation in `plan.md`.
4. Inspect the actual implementation files.
5. Identify relevant tests, builds, static-analysis, runtime checks, or other verification methods.
6. Execute applicable verification commands.
7. Record concrete evidence (command, output/result summary).
8. Assign the requirement one of: `PASS`, `FAIL`, `UNVERIFIED`.

For every acceptance criterion (`AC1`, `AC2`, ...) assign: `PASS`, `FAIL`, `UNVERIFIED`.

## Status Definitions

- **`PASS`:** Use `PASS` **only** when available evidence demonstrates that the requirement or acceptance criterion is satisfied.
- **`FAIL`:** Use `FAIL` when evidence demonstrates that the implementation does not satisfy the requirement or acceptance criterion.
- **`UNVERIFIED`:** Use `UNVERIFIED` when sufficient evidence cannot be obtained. **Do not convert `UNVERIFIED` to `PASS` based on assumptions or implementation intent.**

## Verification Artifact Format

Create `<project_root>/verify/<topic_name>_verification.md`:

```markdown
# Verification: <Feature / Epic Name>

## R1 - <Requirement title> (Sub-Task: ST1)
Status: PASS

### Implementation
- `<file>`
- `<relevant implementation summary>`

### Evidence
- `<test, build, analysis, or inspection command>`
- `<concrete observed result>`

### Acceptance Criteria
- AC1: PASS
- AC2: PASS

## R2 - <Requirement title>
Status: UNVERIFIED

### Implementation
- ...

### Evidence
- Verification could not establish ...

### Acceptance Criteria
- AC3: UNVERIFIED

# Final Status
PASS | FAIL | UNVERIFIED

## Issues
- <remaining issue, or None>

## Traceability
For each requirement:
Requirement (R#) -> Sub-Task (ST#) -> Plan -> Implementation -> Evidence -> Acceptance Criteria (AC#) -> Verification Status
```

## Final Status Rules

Overall `PASS` requires **every** required requirement (`R1..Rn`) and acceptance criterion (`AC1..ACm`) to be `PASS`:
- If any requirement or required acceptance criterion is `FAIL` -> **Final Status: `FAIL`**
- Otherwise, if anything remains `UNVERIFIED` -> **Final Status: `UNVERIFIED`** (must **not** report complete)
- Otherwise -> **Final Status: `PASS`**

## Restrictions

Do **not**:
- mark something `PASS` without concrete evidence;
- modify `spec.md` to match the implementation;
- weaken acceptance criteria;
- hide failing tests;
- describe unexecuted tests as passed.

Verification may identify necessary implementation corrections. If corrections are required, report them and return to `/implement` rather than disguising them as successful verification.

## Completion

Update `<project_root>/project_memory_context.md` with the final verification status, and report:
- Final status (`PASS | FAIL | UNVERIFIED`);
- Requirements passed;
- Requirements failed;
- Requirements unverified;
- Acceptance criteria status;
- Verification artifact path (`<project_root>/verify/<topic_name>_verification.md`).
