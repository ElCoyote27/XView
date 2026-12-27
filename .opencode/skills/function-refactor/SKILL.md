---
name: Minimal Function Refactor
description: Controlled single-function refactoring rules for XView. Applies when working on files matching `**/*.c`
metadata:
  imported-from: cursor-rule
  cursor-file: .cursor/rules/function-refactor.mdc
  cursor-globs: "**/*.c"
  cursor-always-apply: "false"
---

When asked to refactor a specific function:

## Rules

- Preserve **exact** behavior
- Preserve ABI — do not change the function signature
- Do not change surrounding code
- Do not introduce new helper functions unless strictly necessary
- Prefer clarity over cleverness
- Keep variable names consistent with the surrounding codebase style

## Explain

1. What was unclear or risky before
2. What the refactored version does differently (structurally)
3. Why the refactor is behavior-preserving (argue line by line if needed)

## Anti-Patterns to Avoid

- Renaming parameters (breaks `grep` workflows)
- Extracting tiny helpers that obscure flow
- Adding abstractions not present elsewhere in the codebase
- Changing control flow in ways that alter side-effect ordering

---

**Provenance** — converted from `.cursor/rules/function-refactor.mdc` on 2026-12-27 by
`mdc2skill.py`. Cursor applied this rule to `**/*.c`.
