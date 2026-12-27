---
name: Compiler-Warning Cleanup
description: Rules for cleaning up compiler warnings in XView C source. Applies when working on files matching `**/*.c`
metadata:
  imported-from: cursor-rule
  cursor-file: .cursor/rules/compiler-warning-cleanup.mdc
  cursor-globs: "**/*.c"
  cursor-always-apply: "false"
---

Goal: compile cleanly with `-Wall -Wextra` (and `-Wpedantic` if possible)
on modern GCC/Clang (RHEL/Fedora).

## Rules

- Preserve ABI and behavior — no struct layout or public interface changes
- Prefer minimal, local changes (add casts, prototypes, unused-attr)
- Do NOT refactor logic while fixing warnings
- One warning category per change where practical

## Common Fixes

- Missing prototypes → add `#include` or forward declaration
- Implicit int → explicit return type / parameter types
- Pointer/int size mismatch → use `(intptr_t)` or `(uintptr_t)` casts
- Unused parameters → `(void)param;` at function entry
- Sign comparison → cast to matching signedness if semantically safe

## Output

- A unified diff
- A brief explanation per change: why the warning occurs, why the fix is safe

---

**Provenance** — converted from `.cursor/rules/compiler-warning-cleanup.mdc` on 2026-12-27 by
`mdc2skill.py`. Cursor applied this rule to `**/*.c`.
