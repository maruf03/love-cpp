# `love-cpp` Architecture Blueprint

This document defines the target repository layout, `love::internal` namespace isolation, layering boundaries, C++ initialization state machine (`boot.lua` → C++), unrolled `love.run` loop, and raw pointer lifetime contract for `love-cpp`.

---

## 1. Target Repository Directory Layout

`love-cpp` keeps all 17 pure-C++ modules in `src/modules/*` untouched (excluding `wrap_*` via CMake), with only a small, intentional 4-line `#ifndef LOVE_NO_VULKAN` / `LOVE_NO_METAL` guard in `src/common/config.h:126-132`, while gating `Channel.cpp`, `ThreadModule.*`, `LuaThread.*`, and `physics/box2d/*` behind `LOVE_ENABLE_LUA_LEGACY` until Milestone 5+.

```text
love-cpp/
├── CMakeLists.txt                  # Root build (C++17, LOVE_ENABLE_LUA_LEGACY=OFF, LOVE_BUILD_STATIC)
├── tools/
│   ├── gen_api.py                  # Generates enum/string headers & parity matrix from love-api + StringMaps
│   └── api_overrides.json          # 11.5 -> 12.0 Texture/API mappings & C-ABI deviations
├── include/
│   └── love/
│       ├── liblove_config.h        # LOVE_API visibility macro, LOVE_VERSION_*, LOVE_NO_SHORT_TYPES
│       ├── liblove_enums.h         # Generated C enums + _from_string/_to_string + C11 _Generic macros
│       ├── liblove.h               # Flat, ABI-stable 64-bit C99 public API (no bare `love` token!)
│       └── love.hpp                # Idiomatic C++17/20 header-only RAII + callback wrapper (namespace love)
├── src/
│   ├── common/                     # Upstream common/* (runtime.cpp, Reference.cpp gated; config.h has LOVE_NO_VULKAN/METAL)
│   ├── modules/                    # 17 pure C++ modules untouched; compiled with PRIVATE love=love::internal
│   │   ├── thread/                 # M0: threads.{h,cpp} + sdl/{Thread,threads}.* kept; ThreadModule/LuaThread/Channel gated
│   │   └── physics/box2d/          # Deferred to M5+ (gated behind LOVE_ENABLE_LUA_LEGACY)
│   ├── runtime/                    # NEW: Replaces src/love.cpp + modules/love/{boot,callbacks}.lua (PRIVATE love=love::internal)
│   │   ├── Engine.h / Engine.cpp   # Init state machine, restart/teardown, static state reset
│   │   ├── Factories.cpp           # Ported module factories + wrap-layer glue (newSource, newImage, etc.)
│   │   ├── Config.h                # C++ equivalent of conf.lua defaults
│   │   └── ErrorState.h / ErrorState.cpp # Per-thread error capture, latching, and love_ErrorCallback
│   ├── capi/                       # NEW: C99 ABI implementation (target: love_c / liblove_c; PRIVATE love=love::internal)
│   │   ├── capi_core.cpp           # love_init, love_quit, love_retain/release, love_get_error, debug leak counter
│   │   ├── capi_enums.cpp          # Generated enum <-> string & enum <-> upstream enum translation
│   │   ├── capi_events.cpp         # Message -> love_Event translation + Key/Scancode mapping + modal draw
│   │   ├── capi_window.cpp         # Window, Keyboard, Mouse
│   │   ├── capi_graphics.cpp       # Graphics, Texture (Image/Canvas), Font, Shader, Quad, Readback, Screenshot
│   │   ├── capi_audio.cpp          # Audio, Source
│   │   └── capi_filesystem.cpp     # Filesystem (mountFullPath), File, FileData
│   └── libraries/                  # Upstream 3p C/C++ libs (Lua-only 3p libs gated; NO love=love::internal macro)
├── tests/
│   ├── lsan.supp                   # LeakSanitizer suppressions for Mesa/SDL/OpenAL driver allocations
│   └── golden/
│       ├── expected/               # All 5 llvmpipe-regenerated PNGs (Quad-1, Image-1, Canvas-1, Font-1, Shader-1)
│       ├── golden_quad.c           # Pure C99 ABI test (Quad-1, Image-1)
│       └── golden_mvp.c            # Pure C99 ABI test (Canvas-1, Font-1, Shader-1, audio, fs)
└── examples/
    ├── c99_quad/                   # Pure C99 unrolled love.run smoke test
    ├── cpp_game/                   # Modern C++ love::Game + love::run<MyGame> smoke test
    ├── rust_ffi/                   # Rust bindgen/extern "C" smoke test (runs locally)
    ├── go_cgo/                     # Go cgo / purego binding smoke test
    ├── zig_cimport/                # Zig @cImport smoke test
    └── odin_ffi/                   # Odin foreign import smoke test
```

> **Target Naming, Visibility & Static Linkage:** Upstream `CMakeLists.txt:1909` defines `add_library(liblove SHARED ...)`. `love-cpp`'s target is **`love_c`** (`SHARED` by default, or `STATIC` when `LOVE_BUILD_STATIC=ON`), built with `C_VISIBILITY_PRESET hidden`, `CXX_VISIBILITY_PRESET hidden`, and `VISIBILITY_INLINES_HIDDEN ON` (`CMakeLists.txt:1920-1922`) so only `LOVE_API` symbols are exported. CMake installs `love_cTargets.cmake` and `love_c.pc` for transitive dependencies; **OpenAL-soft remains `SHARED`** even when `LOVE_BUILD_STATIC=ON` (LGPLv2).

---

## 2. Layering & Namespace Isolation (`love::internal` vs. `love::`)

```text
  [ User C++ App ] ──▶ include/love/love.hpp  (namespace love::, includes ONLY liblove.h)
                             │
  [ User C / FFI ] ──────────┴──▶ include/love/liblove.h  (C99 ABI, NO bare `love` token)
                                        │
  [ CAPI + Runtime ] ───────────────────┴──▶ src/capi/* + src/runtime/*  (PRIVATE love=love::internal)
                                                   │
  [ Engine Core ] ─────────────────────────────────┴──▶ src/modules/* + src/common/*  (PRIVATE love=love::internal)
```

### Namespace Macro Rules (`-Dlove=love::internal`)
1. `target_compile_definitions(<target> PRIVATE love=love::internal)` is applied **only** to engine targets (`love_common`, `love_<mod>_*`, `love_runtime`, `love_capi`).
2. It must **never** leak via `PUBLIC`/`INTERFACE` to `love.hpp`, `examples/`, `tests/`, `src/libraries/`, or `love_3p_*`.
3. Inside macro'd TUs (`src/runtime/*`, `src/capi/*`), always write `love::x`, **never** `love::internal::x`.
4. `include/love/liblove.h`, `liblove_enums.h`, and `liblove_config.h` are pure C99 headers and **must not contain any bare `love` identifier token**.

---

## 3. Error Latching, Exception Safety & Thread Affinity

- **Total Exception Barrier:** Every `LOVE_API` entry point wraps its body in `try { ... } catch (const std::exception &e) { ... } catch (...) { ... }` so **no C++ exception (including `std::bad_alloc`) ever unwinds across a C frame**.
- **Latch Clearing Rule (`errno`-like):**
  - `love_get_error()` returns `NULL` when no error is latched on the current thread.
  - Creators return `NULL` on failure; `void` calls latch the message into `thread_local` storage and invoke the registered `love_ErrorCallback` (`love_set_error_callback()`) synchronously on the throwing thread.
  - **Successful `love_*` calls do NOT clear `love_get_error()`** — callers must check `love_get_error()` right after a failure or call `love_clear_error()`. `love_graphics_present()` surfaces latched draw errors to `love_ErrorCallback` if not already cleared; `love_event_pump()` latches render-target-active errors (`sdl/Event.cpp:129, 247-252`) and rethrows deferred modal-draw exceptions (`sdl/Event.cpp:174-177`).
  - Upstream `bool`-returning `Filesystem` calls (`setSource`, `setIdentity`, `mountFullPath`; `Filesystem.h:144-168`) synthesize descriptive error messages and `love_init()` fails loudly if `setSource` or `setIdentity` fails.
- **Thread Affinity:**
  - `love_init()` checks `SDL_IsMainThread()` in **all builds**: on **macOS/iOS** it fails if off the main thread; on **Windows/Linux** it logs via `SDL_LogWarn` if `!SDL_IsMainThread()` (modal resize redraw disabled, `sdl/Event.cpp:102`).
  - Subsequent per-call owning-thread assertions are debug-only. `love_event_quit()` is **thread-safe**; `love_event_set_modal_draw()` is **owning-thread only**.

---

## 4. Initialization State Machine & Unrolled `love.run` Loop

*(Field names below match `love_Config` and `love_WindowSettings` in `03-PUBLIC-API-SPEC.md` 1:1).*

```text
[UNINITIALIZED]
   │
   ▼ love_init(&conf)  [NULL = defaults (800x600, "Untitled"); checks SDL_IsMainThread & module deps]
[1. PRE_INIT_STATICS]  (MUST run before module constructors)
   │  • graphics::setGammaCorrect(conf.gamma_correct)                      [boot.lua:275]
   │  • graphics::setLowPowerPreferred(conf.low_power_gpu)                 [boot.lua:279]
   │  • if (conf.renderers[0] != 0) graphics::setRenderers(conf.renderers) [boot.lua:326; 0 = upstream default]
   │  • touch::setTrackpadTouch(conf.trackpad_touch)                       [boot.lua:334]
   │  • audio::Audio::setMixWithSystem(!conf.disable_audio_mix_with_system)[boot.lua:339]
   │  • audio::Audio::requestRecordingPermission(conf.audio_mic)           [boot.lua:343]
   │
   ▼
[2. EARLY_SYSTEM_AND_FILESYSTEM]  [boot.lua:46-65, 94, 150]
   │  • Instantiate system::sdl::System (M_SYSTEM) & filesystem::physfs::Filesystem (M_FILESYSTEM)
   │  • fs->init(conf.argv0 ? conf.argv0 : "")  [M0 must verify PHYSFS_init("") across platforms]
   │  • fs->setFused(conf.fused)
   │  • if (conf.source_path) { if (!fs->setSource(conf.source_path)) FAIL; }
   │  • const char *ident = conf.identity ? conf.identity : "lovegame";    [boot.lua:146 fallback]
   │  • if (!fs->setIdentity(ident, true)) FAIL
   │
   ▼
[3. MODULE_INSTANTIATION]  (boot.lua:348-368, gated by conf.modules_mask)
   │  • Validate module dependencies BEFORE instantiating:
   │      - LOVE_MOD_GRAPHICS requires LOVE_MOD_WINDOW | LOVE_MOD_FONT | LOVE_MOD_IMAGE
   │      - LOVE_MOD_WINDOW requires LOVE_MOD_EVENT
   │      - Missing dependency -> FAIL love_init() with descriptive error message
   │  • Order: data -> [thread: M5+] -> timer -> event -> keyboard -> joystick -> mouse -> touch
   │           -> sound -> (system up) -> sensor -> audio -> image -> video -> font
   │             └─ Audio factory (wrap_Audio.cpp:683-712): try openal::Audio, fall back to null::Audio
   │                (logging via SDL_LogWarn / love_ErrorCallback, never std::cout); fail only if both fail.
   │           -> window::sdl::Window (M_WINDOW) -> graphics::Graphics (M_GRAPHICS) -> math -> [physics: M5+]
   │
   ▼
[4. WINDOW_AND_GPU_CONTEXT]  [boot.lua:399-446]
   │  • window->setIcon(...) -> window->setWindowTitle(conf.title ? conf.title : "Untitled")
   │  • window->setWindow(w, h, &WindowSettings{...})  // enums translated via capi_enums.cpp!
   │    └─ Calls graphics->setMode(context, backbufferSettings) [Window.cpp:673]
   │  • event->pump(); event->pump(); timer->step();
   │  • fs->setAndroidSaveExternal(conf.external_storage)
   │  • fs->setIdentity(ident, conf.append_identity)
   │
   ▼
[READY / UNROLLED LOOP]  (Matches callbacks.lua:168-210)
   │  • Caller loads assets, then calls love_timer_step() so frame 1 dt excludes load time.
   │  • Loop:
   │      love_event_pump();
   │      while (love_event_poll(&e)) { ... }
   │      double dt = love_timer_step();
   │      /* update(dt) */
   │      if (love_graphics_is_active()) {
   │          love_graphics_origin();
   │          love_graphics_clear();
   │          /* draw */
   │          love_graphics_present();
   │      }
   │      love_timer_sleep(0.001);  // Mandatory so minimized/inactive windows don't spin
   │
   ▼ love_quit()
[TEARDOWN]
   │  • Clear modal-draw callback; report debug live-object leaks if counter > 0
   │  • Destroy Module instances in REVERSE instantiation order
   │  • Reset Module::instances[M_MAX_ENUM] = nullptr & reset pre-init/backend statics
```

### Modal-Draw Semantics (`love_event_set_modal_draw`, `Event.h:58-80`, `sdl/Event.cpp:100-177, 237`)
- Fires **only inside `love_event_pump()`** (`insideEventPump`, `sdl/Event.cpp:237`), **only on the main thread**, on `SDL_EVENT_WINDOW_EXPOSED` with live-resize (`sdl/Event.cpp:100-103`).
- **Allowed inside callback:** `love_timer_step()`, user update, `love_graphics_*` / `present()`, `love_event_quit()`. **Forbidden:** `love_event_pump()` / `love_event_poll()`.
- **Userdata Lifetime:** `userdata` must remain valid for all `love_event_pump()` calls until `love_quit()` or `love_event_set_modal_draw(NULL, NULL)`.
- **Deferred Exceptions & Redraw Gating:** Exceptions thrown inside modal draw are deferred and rethrown from `love_event_pump()` (`sdl/Event.cpp:174-177`). Further modal draws are skipped after a deferred quit or exception (`Event.cpp:108-128`).
- **Restart Payload:** Upstream `src/love.cpp:247-250` forwards a `Variant` (`love.restart`); `love-cpp` **intentionally drops** it.

---

## 5. Raw Typed Pointer Lifetime Contract

`love-cpp` exposes **raw typed object pointers** (`love_Texture *`, `love_Quad *`, `love_Font *`, `love_Shader *`, `love_SpriteBatch *`, `love_ImageData *`, `love_Source *`, `love_File *`, `love_FileData *`) backed directly by `love::internal::Object` (`src/common/Object.h:38-79`):
- **Pointer Address Invariant:** `capi` **always** hands out `static_cast<Object *>`-derived addresses (safe because `Object` is the primary base at offset 0 for `Drawable`, `Texture`, `Font`, `Shader`, `Quad`, `Source`, `ImageData`, `File`, `FileData`).
- **`love_retain(void *obj)` / `love_release(void *obj)`:** Directly call `static_cast<Object *>(obj)->retain()` / `release()`.
- **Caller Obligations:** Release all retained objects **before** `love_quit()`, release on the **owning thread** for graphics/window objects (Go/Rust finalizers queue releases in the binding layer), and never dereference after refcount hits `0` (UB).
- **Debug-Build Safety Nets:** Atomic live-object counter logged at `love_quit()`; `dynamic_cast<love::internal::graphics::Drawable *>(static_cast<love::internal::Object *>(drawable))` validates polymorphic `void *drawable` arguments in debug builds.
