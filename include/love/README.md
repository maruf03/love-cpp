# `include/love/`

Public headers for `love-cpp` (coming in Milestone 0b / Milestone 1):

- `liblove_config.h` — `LOVE_API` visibility macros, version macros, `LOVE_NO_SHORT_TYPES`
- `liblove_enums.h` — generated C enums, string conversion helpers, C11 `_Generic` dispatchers
- `liblove.h` — flat, ABI-stable C99 public API
- `love.hpp` — header-only C++17 RAII and callback wrapper (`namespace love`)

See [docs/03-PUBLIC-API-SPEC.md](../../docs/03-PUBLIC-API-SPEC.md) for the specification.
