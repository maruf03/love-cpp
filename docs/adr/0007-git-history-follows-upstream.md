# 0007: Git History and Contribution Workflow Follow Upstream

- **Status:** Accepted
- **Sources:** Project repository policy (aligned with `love2d/love` commit history and PR policy)

## Context

`love-cpp` tracks `love2d/love` via weekly merges and may occasionally propose bug fixes upstream. Upstream uses `area: lowercase description` subjects, preserves small focused commits via merge commits, and requires PR authors to confirm their submission contains no generative-AI/LLM output.

## Decision

- Merge all PRs into `main` using merge commits (`allow_merge_commit=true`, `allow_squash_merge=false`, `allow_rebase_merge=false`); never rebase `main` or rewrite published history.
- Format commit subjects as `area: lowercase imperative description` (<= 72 chars, no trailing period, no Conventional Commits prefixes like `feat:`/`fix:`/`chore:`), with no agent attribution lines.
- Sync `upstream/main` weekly via merge commits on `sync/upstream-YYYY-MM-DD`.
- Keep all agent-written code local to `love-cpp`; only hand-written fixes may be proposed upstream to `love2d/love` (branched from `upstream/main`, one focused commit per fix, brought to `love-cpp` via `git cherry-pick -x`).

## Consequences

- Commit history stays consistent with upstream LÖVE and CI enforces subject style and zero attribution.
- Upstreamable fixes remain cleanly separated from `love-cpp`-specific changes and respect upstream's no-AI PR policy.
