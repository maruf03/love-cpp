# 0003: Raw Typed Pointer Object Model

- **Status:** Accepted
- **Sources:** `docs/01-FEASIBILITY-REPORT.md` Finding 4, `docs/02-ARCHITECTURE-BLUEPRINT.md` §5, `docs/03-PUBLIC-API-SPEC.md` §1

## Context

LÖVE objects inherit from `love::internal::Object` (`src/common/Object.h:38-79`) with intrusive reference counting. Wrapping every object in a generational 64-bit slot-map handle table adds indirection, atomic RMW overhead, and deferred-release queue complexity on hot draw paths.

## Decision

Expose raw typed C pointers (`love_Texture *`, `love_Quad *`, `love_Font *`, `love_Shader *`, `love_SpriteBatch *`, `love_ImageData *`, `love_Source *`, `love_File *`, `love_FileData *`) backed directly by `static_cast<Object *>`-derived addresses (safe because `Object` is the primary base at offset 0). `love_retain(void *)` and `love_release(void *)` delegate directly to `Object::retain()` / `Object::release()`.

## Consequences

- Zero-overhead C/FFI object passing and refcounting.
- Callers must release all retained objects before `love_quit()`, release graphics/window objects on the owning thread, and never dereference after refcount reaches 0 (UB).
- Debug builds provide a live-object leak counter at `love_quit()` and `dynamic_cast<Drawable *>` checks.
