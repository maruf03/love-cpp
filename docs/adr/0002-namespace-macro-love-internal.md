# 0002: Namespace Macro Isolation via `love=love::internal`

- **Status:** Accepted
- **Sources:** `docs/01-FEASIBILITY-REPORT.md` §4, `docs/02-ARCHITECTURE-BLUEPRINT.md` §2

## Context

The public C++17 wrapper (`include/love/love.hpp`) needs `namespace love` for idiomatic user APIs, but 392 upstream engine files already declare `namespace love`. Renaming `namespace love` across upstream sources would create massive merge conflicts on every upstream sync.

## Decision

Compile internal engine targets (`love_common`, `love_<mod>_*`, `love_runtime`, `love_capi`) with `target_compile_definitions(<target> PRIVATE love=love::internal)`. Never propagate this definition via `PUBLIC`/`INTERFACE` to `love.hpp`, `src/libraries/`, `tests/`, or `examples/`. Inside macro'd translation units (`src/runtime/*`, `src/capi/*`), write `love::x`, never `love::internal::x`. Keep any bare `love` token out of C99 public headers (`include/love/liblove*.h`).

## Consequences

- Upstream `.cpp`/`.h` files require zero namespace edits, keeping weekly upstream merges clean.
- Symbols in `liblove_c` internalize under `love::internal::*` and are hidden via `-fvisibility=hidden`.
- Milestone 0a must verify `-Dlove=love::internal` across Metal `.mm`, Vulkan, OpenAL (`megasource`), and MSVC.
