---
name: Build Workflow
description: How to build XView and OWacomp RPMs
metadata:
  imported-from: cursor-rule
  cursor-file: .cursor/rules/build-workflow.mdc
  cursor-always-apply: "true"
---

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

---

**Provenance** — converted from `.cursor/rules/build-workflow.mdc` on 2026-12-27 by
`mdc2skill.py`. Cursor applied this rule always.
