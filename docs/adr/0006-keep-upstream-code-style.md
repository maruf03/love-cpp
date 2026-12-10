# 0006: Keep Upstream LÖVE Code Style

- **Status:** Accepted
- **Sources:** `docs/01-FEASIBILITY-REPORT.md` §1, upstream `src/` sources

## Context

`love-cpp` maintains a long-lived relationship with `love2d/love` via weekly merges and shared C++ subsystems. Introducing a different formatting style or running a repo-wide formatter would create noisy diffs and unnecessary merge conflicts.

## Decision

Match existing LÖVE formatting in all new C++ code (`src/runtime/`, `src/capi/`, `include/love/`): tabs for indentation, Allman-style braces, and upstream naming conventions where applicable. Do not add a `.clang-format` configuration that reformats upstream files; restrict any CI style checks to `love-cpp`-owned directories, never `src/modules/**`, `src/common/**`, or `src/libraries/**`.

## Consequences

- Diffs across `src/runtime/`, `src/capi/`, and upstream `src/` remain visually consistent and minimal.
- `.editorconfig` enforces tabs for C/C++/headers/CMake and 2-space indentation for YAML, Markdown, and JSON.
