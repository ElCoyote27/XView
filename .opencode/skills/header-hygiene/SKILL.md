---
name: Header Hygiene
description: Header-hygiene rules for XView public and private headers. Applies when working on files matching `**/*.h`
metadata:
  imported-from: cursor-rule
  cursor-file: .cursor/rules/header-hygiene.mdc
  cursor-globs: "**/*.h"
  cursor-always-apply: "false"
---

## Goals

- Improve safety and clarity without breaking ABI
- Reduce macro leakage where possible
- Add forward declarations where safe
- Improve const-correctness ONLY if it does not affect ABI
- Preserve all public types, macros, and symbol names

## Do NOT Change

- Public struct layouts (size, alignment, field order)
- Macro names or values used by downstream code
- Symbol visibility / linkage
- Include-guard naming conventions already in use

## Safe Improvements

- Add missing include guards
- Add `extern "C"` wrappers for C++ compatibility
- Replace bare `extern` function declarations with full prototypes
- Add `const` to pointer parameters in private (static) declarations only
- Use `#ifndef`/`#define` guards instead of `#pragma once` (portability)

## Output

- Call out anything that MUST NOT be changed and why
- Provide a unified diff for proposed changes

---

**Provenance** — converted from `.cursor/rules/header-hygiene.mdc` on 2026-12-27 by
`mdc2skill.py`. Cursor applied this rule to `**/*.h`.
