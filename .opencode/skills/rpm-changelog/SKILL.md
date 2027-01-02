---
name: RPM Spec Changelog
description: RPM spec changelog conventions — always active
metadata:
  imported-from: cursor-rule
  cursor-file: .cursor/rules/rpm-changelog.mdc
  cursor-always-apply: "true"
---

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

---

**Provenance** — converted from `.cursor/rules/rpm-changelog.mdc` on 2026-12-27 by
`mdc2skill.py`. Cursor applied this rule always.
