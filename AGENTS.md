# XView — agent instructions

Imported from Cursor on 2026-12-27. The sections below were Cursor
`alwaysApply: true` rules, so they are in force in this repository at all times.
Rule files that Cursor scoped to file patterns are available as skills
(see the table at the end and the `skill` tool).

## Build Workflow

## Hosts and Roles

| Host | Role | Notes |
|------|------|-------|
| **imladris** (VIP) | Source of truth | Cluster VIP; the node holding it replicates homes to the cluster |
| **daltigoth** | Development & testing | Usually holds the imladris VIP; Cursor runs here |
| **rh9x64** | RHEL 9 RPM builds (primary) | `build_rpms.sh` (32-bit, `linux32`) |
| **rh8x64** | RHEL 8 RPM builds (secondary) | Same scripts, older RHEL 8 target |

- All paths use `/net/imladris/...` because imladris is the cluster VIP
  that owns the canonical home directories and replicates them
- The paths resolve on every cluster node (each has a copy), but only
  the node holding the VIP is the replication source — edits made on a
  non-VIP node will be silently overwritten on the next sync
- daltigoth usually holds the VIP; verify before starting Cursor
- Source tree: `/net/imladris/export/home/raistlin/World/Vincent/Code/GIT/`
- All hosts see the same tree via NFS; edit and test-build on
  daltigoth only
- rh9x64 and rh8x64 are only used for **final release builds**, never
  for iterative development or test builds
- `build_rpms.sh` uses `--sign` which prompts for a GPG passphrase;
  must be run interactively (not via non-interactive SSH)

## Iterative Development (fast)

Edit source and build directly in the **git tree** on daltigoth.
The user runs `gmake` (or `make`) in the relevant subdirectory;
binaries land under `i386-Linux/` in each component's directory.

**Do NOT copy files to the RPM build tree for iterative work.**
Copying between trees is error-prone (wrong copy overwritten, stale
sources left behind). Only the git tree should be edited.

- daltigoth and rh9x64 run the same RHEL level — builds are
  interchangeable between them
- rh8x64 runs an older RHEL — it requires its own full rebuild
  via the RPM build tree and cannot reuse daltigoth object files

## Full RPM Build (release)

```bash
# On daltigoth only — creates the zip; rh9x64/rh8x64 consume it via NFS:
cd /export/home/raistlin/World/Vincent/Code/GIT/XView/scripts/
./build_zip.sh    # creates build/SOURCES/XView-3.2p1.4-YYYYMMDD.zip

# Then on each build VM (consumes the zip over NFS):
ssh rh9x64
cd /net/imladris/export/home/raistlin/World/Vincent/Code/GIT/XView/scripts/
./build_rpms.sh   # RHEL 9 RPMs

ssh rh8x64
cd /net/imladris/export/home/raistlin/World/Vincent/Code/GIT/XView/scripts/
./build_rpms.sh   # RHEL 8 RPMs
```

## Release Process

1. Iterate with `gmake` in the git source tree on daltigoth until clean
2. Run `build_zip.sh` on daltigoth (only), then `build_rpms.sh` on
   both rh9x64 and rh8x64 — they consume the zip over NFS
3. Install updated RPMs on daltigoth and test
4. Verify OWacomp tools still work
5. If all good, commit and tag a new release
6. Build OWacomp RPMs if its source was also changed

## No Trailing Whitespace

Every line in every file must have no trailing whitespace (spaces or tabs
after the last visible character).

- Strip trailing whitespace from any line you add or modify
- Do not introduce trailing whitespace in new files
- When editing an existing line, also remove any pre-existing trailing
  whitespace on that line
- Lines that contain only whitespace must be replaced with truly empty
  lines (zero characters before the newline)

## RPM Spec Changelog

## When to Update

Update `%changelog` in `scripts/XView.spec` whenever code changes are
made that will go into a release. Do not wait until release time.

## Format

```
* <DayOfWeek> <Mon> <DD> <YYYY> Vincent S. Cojot <openlook@NOSPAM.cojot.name> <Version>-<Release>
- Summary line for each change
```

## Rules

- **Day-of-week must match the calendar date** — rpmbuild validates this
  and will reject bogus dates (e.g., "Wed" when the date is a Thursday)
- Group entries by subsystem/client when applicable
- **One change per bullet, one line — two at most.** The changelog is what
  `rpm --changelog` and the release notes print, and it answers "what changed
  in this release". The reasoning, the measurements and the file lists belong
  in the commit message, which can be as long as it needs; keep the subsystem
  prefix so a reader can still see at a glance which area moved. If a bullet
  needs a third line to hold a claim, split it into two bullets.
- The `Release:` field is **manually controlled** — only bump it when
  the user explicitly says to create a new release
- `Version:` and `%define BaseRelease` are auto-updated by `build_zip.sh`

## XView Project — Hard Constraints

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

## Project skills (converted from `.cursor/rules/*.mdc`)

| Skill ID | Use when | Cursor trigger |
| --- | --- | --- |
| `build-workflow` | How to build XView and OWacomp RPMs | alwaysApply → also in AGENTS.md |
| `c-source-archaeology` | Archaeology and intent-discovery pass for XView C source files. Applies when working on files matching `**/*.c` | globs: `**/*.c` |
| `compiler-warning-cleanup` | Rules for cleaning up compiler warnings in XView C source. Applies when working on files matching `**/*.c` | globs: `**/*.c` |
| `function-refactor` | Controlled single-function refactoring rules for XView. Applies when working on files matching `**/*.c` | globs: `**/*.c` |
| `header-hygiene` | Header-hygiene rules for XView public and private headers. Applies when working on files matching `**/*.h` | globs: `**/*.h` |
| `no-trailing-whitespace` | No trailing whitespace on any line, no whitespace-only lines | alwaysApply → also in AGENTS.md |
| `rpm-changelog` | RPM spec changelog conventions — always active | alwaysApply → also in AGENTS.md |
| `ub-portability-audit` | Undefined-behavior and portability audit rules for XView. Applies when working on files matching `**/*.{c,h}` | globs: `**/*.{c,h}` |
| `xview-global` | Core constraints for the XView legacy C toolkit — always active | alwaysApply → also in AGENTS.md |

The original Cursor rules remain in `.cursor/rules/` (gitignored) and are no
longer read by OpenCode. Edit the skills under `.opencode/skills/` instead.
