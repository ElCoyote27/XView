---
name: Archaeology / Intent Discovery
description: Archaeology and intent-discovery pass for XView C source files. Applies when working on files matching `**/*.c`
metadata:
  imported-from: cursor-rule
  cursor-file: .cursor/rules/c-source-archaeology.mdc
  cursor-globs: "**/*.c"
  cursor-always-apply: "false"
---

When asked to analyze or understand XView C source code, perform an
archaeology pass **before** proposing any changes.

## Checklist

1. Explain what the code is doing and why it is structured this way
2. Identify implicit assumptions common in early 1990s Unix/X11 code:
   - `sizeof(int) == sizeof(long) == sizeof(void *) == 4`
   - Signed overflow wraps; char is signed
   - `signal()` has BSD reset semantics
   - K&R-style function definitions
   - Pointer/int casts are lossless
3. Identify invariants: ownership, lifetimes, globals, static state
4. Note anything that is undefined behavior today but historically worked
   on SunOS/SPARC or early Linux

## Output

- Structured analysis, not a code dump
- Do NOT propose changes in an archaeology pass

---

**Provenance** — converted from `.cursor/rules/c-source-archaeology.mdc` on 2026-12-27 by
`mdc2skill.py`. Cursor applied this rule to `**/*.c`.
