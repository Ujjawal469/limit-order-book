---
name: prototype
description: Create versioned UI mockups or non-UI architecture/flow diagrams in prototype/mockup/ covering the mandatory 8-Gate Prototype Checklist, gated by GitHub branch approval-for-raw-design.
---

# Prototype

Translate the formal Epic (`<topic_name>_epic.md`) and refined Stories (`<topic_name>_pre_prototype.md`) into concrete visual prototypes (UI screens and/or `.svg`/`.drawio` system architecture, data-layout, and flow diagrams) and versioned walkthroughs, iterating until approved via GitHub merge into `main`.

## Mandatory Context & Input Isolation

Read before taking action:
- `<project_root>/claude.md`
- `<project_root>/project_memory_context.md`
- `<project_root>/pre-prototype/<topic_name>_epic.md`
- `<project_root>/pre-prototype/<topic_name>_pre_prototype.md`
- Prior prototype version (`<project_root>/prototype/<topic_name>_prototype_v<N-1>.md`) and `mockup/` assets if iterating or looping back from `/specify`

**Strict Guardrail:** **NEVER** read from external `resources/` outside `<project_root>/`.

## Mandatory 8-Gate Prototype & Design Checklist (Anti-Hallucination Standard)

Before finalizing `_v<N>` prototype artifacts, verify all **8 mandatory prototype gates** below. If any visual, structural, or boundary detail is unspecified, ask via **`AskQuestion`** (with feasible options + `(Recommended)` first; apply `[Domain Best-Practice Default]` only if user defers):

1. **P1 — Component & Module Boundaries:** Are subsystem boundaries, responsibilities, and ownership clearly separated in the diagram/mockup?
2. **P2 — End-to-End Critical-Path & Data Flow:** Is the happy-path sequence from input ingress through core processing to outputs/events visually traced?
3. **P3 — State Lifecycle & Transition Diagram:** Are all entity/system states, valid transitions, and terminal states explicitly mapped?
4. **P4 — Core Data Structures & Memory / Storage Layout:** For non-UI systems, are primary data structures, indexing/lookup paths, and memory/storage boundaries visualized?
5. **P5 — Concurrency, Threading & Synchronization Boundaries:** Are thread/process ownership, queues/atomics/locks, single-writer boundaries, or contention points explicitly shown?
6. **P6 — Error, Rejection & Edge-Case Flows:** Are invalid inputs, boundary rejections, backpressure, and failure paths visually represented?
7. **P7 — Interface / UI / CLI / API Contracts:** Are UI wireframes/screens (if UI-bearing) or exact command, message, and callback shapes (if headless/library) drafted cleanly?
8. **P8 — Story Traceability & GitHub Approval Readiness:** Is every Story (`S1..Sk`) mapped to at least one diagram/mockup in `prototype/mockup/`, versioned `_v<N>`, and ready for `approval-for-raw-design` branch review?

## Folder & Versioning Rules

- **Prototype Walkthroughs:** `<project_root>/prototype/<topic_name>_prototype_v<N>.md` (`_v1`, `_v2`, `_v3`, ...).
- **Visual Mockups & Diagrams Folder:** `<project_root>/prototype/mockup/`
  - **UI-related stories:** Interactive HTML/CSS wireframes or SVG screen mockups (`<topic_name>_ui_<screen>_v<N>.html` or `.svg`).
  - **Non-UI / systems stories:** Clean `.svg` or `.drawio` diagrams (`<topic_name>_arch_v<N>.svg` / `.drawio`, `<topic_name>_flow_v<N>.svg`, `<topic_name>_memory_v<N>.svg`).
- Never mix raw diagram/mockup assets into text folders outside `prototype/mockup/`.

## Workflow

1. **Load Pre-Prototype & Prior Versions:** Verify Epic, `S1..Sk` stories, and `D1..Dn` decisions. If entering from a `/specify` back-loop or reviewer feedback, increment `N` to `_v(N+1)`.
2. **Audit Gates P1–P8 & Resolve Design Choices:** Ask unresolved design gates + domain-specific questions via **`AskQuestion`** with feasible options and `(Recommended)` markers.
3. **Create Mockups / Diagrams:** Generate self-contained visual files in `<project_root>/prototype/mockup/` tagged `_v<N>`.
4. **Write Prototype Walkthrough:** Create `<project_root>/prototype/<topic_name>_prototype_v<N>.md` linking all `mockup/` files and explicitly showing coverage of Gates `P1..P8` and Stories `S1..Sk`.
5. **GitHub Raw-Design Approval Branch Gate:**
   - Stage and commit `_v<N>` prototype doc + `prototype/mockup/` files onto branch **`approval-for-raw-design`** and push/open a PR targeting `main` via Git/GitHub MCP (confirming remote/auth if needed).
   - **If approved & merged into `main`:** Record `Accepted Prototype: _v<N>` in `<project_root>/project_memory_context.md` and proceed to `/specify`.
   - **If changes/amendments are requested (or `/specify` loops back):** Stay in `/prototype`, iterate to `_v(N+1)`, and re-submit on `approval-for-raw-design`.

## Restrictions

During `/prototype`:
- Do **not** read external `resources/` outside `<project_root>/`.
- Do **not** write production implementation code or mark `spec.md` as `APPROVED`.
- Do **not** overwrite prior `_v<N-1>` files when creating `_v<N>` (preserve version history unless user requests cleanup).

## Output Targets

- `<project_root>/prototype/<topic_name>_prototype_v<N>.md`
- `<project_root>/prototype/mockup/<topic_name>_*_v<N>.{svg,drawio,html}`
