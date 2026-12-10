# 0001: Standalone Repository with Pull-Only Upstream Sync

- **Status:** Accepted
- **Sources:** `docs/01-FEASIBILITY-REPORT.md` §1

## Context

`love-cpp` decouples LÖVE (`love2d/love` `main` / 12.0-dev, pinned at `bbd573c96`) from Lua/LuaJIT while continuing to track upstream bug fixes and backend improvements. Maintaining a GitHub fork risks accidental PRs or pushes to `love2d/love` and couples repository visibility to upstream fork settings.

## Decision

Host `love-cpp` as a standalone public GitHub repository (`maruf03/love-cpp`) with full history imported from `love2d/love` at `bbd573c96` on `main`. Configure `upstream` (`https://github.com/love2d/love.git`) as fetch-only (`--push` set to `DISABLED`), and sync `upstream/main` weekly via merge commits on a `sync/upstream-YYYY-MM-DD` branch.

## Consequences

- `main` history is never rebased; upstream merges remain auditable.
- All intentional edits to upstream files must be tracked in `UPSTREAM_PATCHES.md` to manage merge conflicts during weekly syncs.
- Accidental pushes to `love2d/love` are blocked locally.
