---
name: No Trailing Whitespace
description: No trailing whitespace on any line, no whitespace-only lines
metadata:
  imported-from: cursor-rule
  cursor-file: .cursor/rules/no-trailing-whitespace.mdc
  cursor-always-apply: "true"
---

Every line in every file must have no trailing whitespace (spaces or tabs
after the last visible character).

- Strip trailing whitespace from any line you add or modify
- Do not introduce trailing whitespace in new files
- When editing an existing line, also remove any pre-existing trailing
  whitespace on that line
- Lines that contain only whitespace must be replaced with truly empty
  lines (zero characters before the newline)

---

**Provenance** — converted from `.cursor/rules/no-trailing-whitespace.mdc` on 2026-12-27 by
`mdc2skill.py`. Cursor applied this rule always.
