---
name: UB & Portability Audit
description: Undefined-behavior and portability audit rules for XView. Applies when working on files matching `**/*.{c,h}`
metadata:
  imported-from: cursor-rule
  cursor-file: .cursor/rules/ub-portability-audit.mdc
  cursor-globs: "**/*.{c,h}"
  cursor-always-apply: "false"
---

## What to Look For

- Pointer aliasing violations (strict-aliasing, type-punning)
- Signed integer overflow (undefined in C, wraps on old SPARC/x86)
- Assumptions about `sizeof(int)`, `sizeof(long)`, pointer sizes
- Use of uninitialized data
- Order-of-evaluation dependencies (`a[i] = i++`)
- Old `signal()` semantics or `setjmp`/`longjmp` hazards
- Assumptions about `char` signedness
- Pointer/integer casts that lose bits on LP64

## Per-Issue Format

1. **Why it is undefined or risky today** (cite C standard section if helpful)
2. **Why it historically worked** (SunOS, ILP32, SPARC alignment, etc.)
3. **Minimal ABI-safe fix** (cast, temp variable, explicit size type)

## Constraints

- Do NOT change behavior unless explicitly unavoidable
- Do NOT widen the scope of a fix beyond the immediate issue
- Prefer `stdint.h` types (`intptr_t`, `uint32_t`) for size-sensitive code

---

**Provenance** — converted from `.cursor/rules/ub-portability-audit.mdc` on 2026-12-27 by
`mdc2skill.py`. Cursor applied this rule to `**/*.{c,h}`.
