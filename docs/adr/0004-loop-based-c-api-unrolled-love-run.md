# 0004: Loop-Based C API with Unrolled `love.run`

- **Status:** Accepted
- **Sources:** `docs/02-ARCHITECTURE-BLUEPRINT.md` §3-4, `docs/03-PUBLIC-API-SPEC.md` §1

## Context

Upstream `src/modules/love/boot.lua` and `callbacks.lua` own initialization, event pumping, and the main loop. A callback-only C API (`love_run(callbacks)`) conflicts with caller-owned loops in C, Go, Zig, Rust, and Odin, and complicates FFI thread affinity.

## Decision

Replace `boot.lua` initialization and teardown with a deterministic C++17 state machine (`love::internal::runtime::Engine`) invoked by `love_init(&conf)` and `love_quit()`. Expose an unrolled caller-driven loop (`love_event_pump`, `love_event_poll`, `love_timer_step`, `love_graphics_is_active`, `love_graphics_present`, `love_timer_sleep`), plus `love_event_set_modal_draw()` for live-resize redraws during `love_event_pump()`. Provide `love::Game` + `love::run<T>()` in `love.hpp` as a C++ convenience wrapper.

## Consequences

- C and FFI callers retain full control of the main loop and thread affinity (`SDL_IsMainThread()`).
- Every `LOVE_API` function acts as a total C++ exception barrier, latching errors into `thread_local` storage (`love_get_error()`).
- `love.restart` payload forwarding (`src/love.cpp:247-250`) is intentionally dropped.
