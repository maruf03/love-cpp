# 0005: Dual-Form Enums (`_enum`/`_str`) and C11 `_Generic`

- **Status:** Accepted
- **Sources:** `docs/03-PUBLIC-API-SPEC.md` §1-2, `docs/04-IMPLEMENTATION-ROADMAP.md` M0b & M4

## Context

LÖVE uses string options extensively (`"fill"`, `"alpha"`, `"nearest"`, key names), which are ergonomic in C/LÖVE but error-prone and slow in typed FFI bindings. Conversely, C enums alone can differ in size under `-fshort-enums` if placed directly in ABI structs.

## Decision

Generate `include/love/liblove_enums.h` and `src/capi/capi_enums.cpp` via `tools/gen_api.py` from upstream `StringMap`s:
- Provide typed `love_*` enums, `_enum` and `_str` function variants, and `from_string`/`to_string` helpers.
- Map base names (e.g., `love_graphics_rectangle`) to `_str` or `_enum` via C11 `_Generic`.
- Store `int32_t` for all enum fields inside ABI structs and forbid `-fshort-enums` (`_Static_assert(sizeof(love_Key) == 4)`).

## Consequences

- Type-safe, zero-allocation enum calls for FFI and C++ alongside familiar string-based calls in C11.
- New `love_EventType` values must be appended before `LOVE_EVENT_MAX_ENUM` to preserve ABI stability.
- Required mode enums use `0` (`*_UNKNOWN`) to latch `"Invalid enum value"`, while option enums use `0` (`*_DEFAULT`) for upstream defaults.
