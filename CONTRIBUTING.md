# Contributing to `love-cpp`

## Build Instructions

Build system integration is **TBD (Milestone 0)**. See [docs/04-IMPLEMENTATION-ROADMAP.md](docs/04-IMPLEMENTATION-ROADMAP.md) for the planned CMake targets and verification commands.

## Branch Naming

- `feat/<short-name>` — new feature or milestone task
- `fix/<short-name>` — bug fix
- `docs/<short-name>` — documentation or ADR updates
- `ci/<short-name>` — CI/workflow or script changes
- `sync/upstream-YYYY-MM-DD` — weekly merge sync from `upstream/main`

## Commit Message Format

Follow upstream LÖVE style:

```text
area: lowercase imperative description
```

- Maximum 72 characters, no trailing period.
- Allowed areas: `capi`, `runtime`, `tools`, `tests`, `docs`, `CI`, `sync`, `build`, or an upstream module name (`graphics`, `window`, `audio`, etc.).
- Do **not** use Conventional Commits (`feat:`, `fix:`, `chore:`).
- Do **not** include attribution trailers (`Co-Authored-By`, "Generated with ...", etc.).

## Pull Request Checklist

- PRs merge to `main` via **merge commit** (squash and rebase merges are disabled).
- Include the relevant verification command from `docs/04-IMPLEMENTATION-ROADMAP.md` and its output.
- Update `docs/` if public APIs or architecture decisions change.
- Run `scripts/check-upstream-patches.sh`, `scripts/check-commit-style.sh`, and `scripts/check-no-attribution.sh` (all run automatically in `ci-fast`).

## Modifying Upstream Files

Upstream paths (`src/modules/**`, `src/common/**`, `src/libraries/**`, `CMakeLists.txt`, `platform/**`, `testing/**`, `extra/**`) are kept as clean as possible to minimize weekly merge conflicts.

If an edit to an upstream file is required:
1. Record the file, line range, reason, and upstreamability in [UPSTREAM_PATCHES.md](UPSTREAM_PATCHES.md) in the **same commit** as the edit.
2. Keep each upstream-file patch in its own focused commit.

## Proposing Fixes Upstream (`love2d/love`)

Upstream LÖVE requires contributors to confirm that PRs contain **no generative-AI/LLM-generated output**. Therefore, only **hand-written** fixes may ever be proposed to `love2d/love`:

1. Branch directly from `upstream/main` (never from `love-cpp`'s `main`).
2. Make one focused commit per fix in upstream's commit style.
3. Bring the fix into `love-cpp` using `git cherry-pick -x <sha>`.
4. Rebase the topic branch onto the latest `upstream/main` before opening a PR on `love2d/love`.

## License

`love-cpp` is licensed under the zlib/libpng license (see [license.txt](license.txt)). All contributions are accepted under the same license.
