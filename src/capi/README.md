# `src/capi/`

C99 ABI implementation (`love_c` target) bridging `include/love/liblove.h` to `love::internal::*` (coming in Milestone 0b / Milestone 1).

Compiled with `-Dlove=love::internal`. See [docs/02-ARCHITECTURE-BLUEPRINT.md](../../docs/02-ARCHITECTURE-BLUEPRINT.md) and [docs/03-PUBLIC-API-SPEC.md](../../docs/03-PUBLIC-API-SPEC.md).
