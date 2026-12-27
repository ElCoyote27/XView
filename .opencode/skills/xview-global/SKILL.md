---
name: XView Project — Hard Constraints
description: Core constraints for the XView legacy C toolkit — always active
metadata:
  imported-from: cursor-rule
  cursor-file: .cursor/rules/xview-global.mdc
  cursor-always-apply: "true"
---

You are maintaining the XView library, a legacy C codebase from the early 1990s
targeting the OPEN LOOK GUI on X11/Xlib.

## Immutable Rules

- Preserve ABI **and** API compatibility at all times
- Preserve behavior exactly unless the user explicitly says otherwise
- Do NOT change struct layouts, public symbols, or calling conventions
- Do NOT introduce new dependencies or abstractions
- Prefer C89/C90 style unless absolutely necessary
- Assume a single-threaded X11/Xlib event loop model
- This code historically relied on SunOS / early Unix behavior

## Project Goal

Make the code safer, more portable, and maintainable on modern RHEL/Fedora
toolchains (GCC/Clang) **without altering externally observable behavior**.

## Build System

- Imake-based (`Imakefiles`, `XView.cf`, `XView.tmpl`)
- Deps: libX11, libXext, libXt, libXpm, bison, flex, ncurses
- Target: RHEL/Fedora x86_64

## Code Layout

- `lib/libxview/` — core toolkit (~30 subsystems)
- `lib/libolgx/` — Open Look graphics
- `lib/pixrect/` — legacy SunOS pixrect shim
- `clients/` — olwm, olvwm, cmdtool, clock, textedit, props
- `contrib/examples/` — per-component demos
- `util/` — cpp, xgettext, msgfmt, soelim

---

**Provenance** — converted from `.cursor/rules/xview-global.mdc` on 2026-12-27 by
`mdc2skill.py`. Cursor applied this rule always.
