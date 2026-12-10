# `love-cpp` Feasibility Report & Technical Audit

**Verdict: CONDITIONAL-GO (Strong Go on `main` / 12.0-dev via Dual-Build Phase 0 → Retire Oracle at M2)**

Decoupling LÖVE (`love2d/love`) from Lua/LuaJIT to expose a dual-layer **C++17/20 (`love.hpp` in `namespace love`) + C99 ABI (`liblove.h`, raw typed pointers)** engine is **highly feasible**. An audit of upstream `main` (12.0-dev, pinned at commit `bbd573c96`) shows **17 of 21 modules** (22 directories in `src/modules/*`: 21 modules + `love`) contain zero Lua headers or `lua_State` references outside `wrap_*.cpp`/`wrap_*.h`.

Key architectural findings:
1. **Fork from `main` (12.0-dev), not `11.5`**: `main` targets C++17 (`CMakeLists.txt:32`), SDL3 (`3.1.3+`, `CMakeLists.txt:178`), and OpenGL/Vulkan/Metal backends (`CMakeLists.txt:656-709`, `src/common/config.h:126-132`), and isolates `lovedep::Lua`.
2. **CMake & Factory Extraction**: `wrap_*` files sit inside module `add_library` lists (`CMakeLists.txt:278-1257`), `love_common` depends on `thread/threads.h` (`Data.cpp:23`, `deprecation.cpp:23`), and module factories/path glue live in `wrap_*.cpp` (`wrap_Audio.cpp:47-92, 687, 702`, `wrap_Window.cpp:833`, `wrap_Filesystem.cpp:1117`, `wrap_Event.cpp:265`). `Graphics::createInstance` (`Graphics.cpp:165`) is already non-wrap.
3. **Zero-Edit Namespace Isolation (`-Dlove=love::internal`)**: 392 engine files declare `namespace love`. Defining `PRIVATE love=love::internal` on engine targets moves all internal engine symbols into `love::internal::*` without editing upstream `.cpp`/`.h` files, freeing `namespace love::` for `love.hpp`.
4. **Raw Typed Pointer Model**: Trusting C developers (`Image *`, `love_retain`/`love_release`) eliminates handle tables, refcount RMWs, and deferred-release queues, at the cost of explicit caller-owned lifetime rules (release before `love_quit()`, owning-thread release, stale pointer = UB).
5. **Dual-Build ("Phase 0") Oracle**: Keeping `LOVE_ENABLE_LUA_LEGACY` toggleable through M1 (`megasource` `lua-5.1.5`, `LOVE_JIT=OFF`) preserves `_upstream/love/testing/` to generate all 5 `llvmpipe` golden baselines (`Quad-1`, `Image-1`, `Canvas-1`, `Font-1`, `Shader-1`) in M1 before retiring the oracle from CI at M2.

---

## 1. Branch Selection & Upstream Sync Policy

| Dimension | `11.5` Tag (`_upstream/love-11.5`) | `main` / 12.0-dev (`_upstream/love`) | Recommendation |
| :--- | :--- | :--- | :--- |
| **C++ Standard** | C++11 (`CMakeLists.txt:37`) | **C++17** (`CMakeLists.txt:32`) | **`main`** |
| **Window / Input** | SDL2 (`CMakeLists.txt:118`) | **SDL3** (`3.1.3+`, `CMakeLists.txt:178`) | **`main`** (matches `megasource` `LOVE_USE_SDL3 ON`) |
| **Graphics Backends** | OpenGL only | **OpenGL, Vulkan, Metal** (`CMakeLists.txt:656-709`, `config.h:126-132`) | **`main`** |
| **Object Model** | Separate `Image` & `Canvas`, `Text` | Unified `Texture` (`isRenderTarget()`, `Texture.h:278-282`), `TextBatch`, `Buffer`, `GraphicsReadback` | **`main`** (in C, `Image` and `Canvas` alias `love_Texture`) |
| **CMake Modularity** | Monolithic `LIBLOVE_SRC` | Per-module `love_<mod>_root` + backend libs + `lovedep::Lua` | **`main`** |

**Sync Policy:** Fork **`main` (12.0-dev)** pinned at **`bbd573c96`**, and cherry-pick/rebase upstream `main` monthly onto `love-cpp`.

---

## 2. Local Build Environment & `megasource` Audit

- **Build Tooling:** `cmake 4.2.3`, `ninja 1.13.2`, `g++ 15.2.0`, `clang++ 21.1.8`, `pkg-config 2.5.1`, `/usr/bin/xvfb-run` + `Xvfb` + Mesa `swrast`/`llvmpipe`.
- **FFI Toolchains:** `rustc` is installed locally (`/home/bs01623/.cargo/bin/rustc`); `zig`, `odin`, and a resolved `go` toolchain are not available in `PATH` (run in CI / install toolchains).
- **System Dev Packages (`pkg-config`):** `sdl3` (`3.4.2`, satisfies `>= 3.1.3`), `vulkan`, `freetype2`, `zlib`, `opengl`, `glesv2`, `egl`. No `luajit` or `lua5.1` dev package locally → M0–M1 Lua oracle uses `megasource`'s `libs/lua-5.1.5` (`LOVE_JIT=OFF`).
- **Missing from System (Provided by `megasource/libs`, ~298 MB populated):** `harfbuzz`, `openal-soft`, `libmodplug`, `libtheora`, `libvorbis`, `libogg`.
- **`megasource` CMake Friction:** `megasource/CMakeLists.txt:6` sets `cmake_minimum_required(VERSION 3.6)` vs. `love`'s `3.19` (`CMakeLists.txt:26`), and `megasource/CMakeLists.txt:252,337-401` builds `lua-5.1.5` / `LuaJIT`; guard both behind `if(LOVE_ENABLE_LUA_LEGACY)`.

---

## 3. Module-by-Module Lua Coupling Matrix (22 dirs: 21 Modules + `love`)

| Module | Category | Complexity | Evidence & Coupling Details |
| :--- | :--- | :--- | :--- |
| **`audio`** | Pure C++ Core | Low | Zero Lua in `Audio.*`, `Source.*`, `openal/*`, `null/*`. Factory (`wrap_Audio.cpp:687,702`) + `w_newSource` (`wrap_Audio.cpp:47-92`) ported to C++. |
| **`data`** | Pure C++ Core | Low | Pure C++ (`DataModule.*`, `ByteData.*`, `CompressedData.*`, `DataView.*`). Factory `wrap_DataModule.cpp:445`. |
| **`filesystem`** | Pure C++ Core | Low | Pure C++ (`Filesystem.*`, `physfs/*`). Factory `wrap_Filesystem.cpp:1117`. `mountFullPath` (`Filesystem.h:163`, `physfs/Filesystem.cpp:421`) exposes OS-path mounting. |
| **`font`** | Pure C++ Core | Low | Pure C++ (`Font.*`, `GlyphData.*`, `Rasterizer.*`, `freetype/*`). Factory `wrap_Font.cpp:256`. |
| **`graphics`** | Pure C++ Core | Low | Pure C++ (`Graphics.*`, `Texture.*`, `Shader.*`, `opengl/*`, `vulkan/*`, `metal/*`). `Graphics::createInstance` (`Graphics.cpp:165`) is already non-wrap; `w_newImage`/`w_newFont`/`w_newShader` glue ported. |
| **`image`** | Pure C++ Core | Low | Pure C++ (`Image.*`, `ImageData.*`, `magpie/*`). Factory `wrap_Image.cpp:158`. |
| **`joystick`** | Pure C++ Core | Low | Pure C++ (`JoystickModule.*`, `Joystick.*`, `sdl/*`). Factory `wrap_JoystickModule.cpp:206`. |
| **`keyboard`** | Pure C++ Core | Low | Pure C++ (`Keyboard.*`, `sdl/*`). Factory `wrap_Keyboard.cpp:230`. |
| **`math`** | Pure C++ Core | Low | Pure C++ (`MathModule.*`, `Transform.*`, `RandomGenerator.*`, `BezierCurve.*`). Factory `wrap_Math.cpp:471`. |
| **`mouse`** | Pure C++ Core | Low | Pure C++ (`Mouse.*`, `Cursor.*`, `sdl/*`). Factory `wrap_Mouse.cpp:304`. |
| **`sensor`** | Pure C++ Core | Low | Pure C++ (`Sensor.*`, `sdl/*`). Factory `wrap_Sensor.cpp:101`. |
| **`sound`** | Pure C++ Core | Low | Pure C++ (`Sound.*`, `SoundData.*`, `Decoder.*`). Factory `wrap_Sound.cpp:133`. |
| **`system`** | Pure C++ Core | Low | Pure C++ (`System.*`, `sdl/*`). Factory `wrap_System.cpp:141`. |
| **`timer`** | Pure C++ Core | Low | Pure C++ (`Timer.*`). Factory `wrap_Timer.cpp:82`. |
| **`touch`** | Pure C++ Core | Low | Pure C++ (`Touch.*`, `sdl/*`). Factory `wrap_Touch.cpp:138`. |
| **`video`** | Pure C++ Core | Low | Pure C++ (`Video.*`, `VideoStream.*`, `theora/*`). Factory `wrap_Video.cpp:66`. |
| **`window`** | Pure C++ Core | Low | Pure C++ (`Window.*`, `sdl/Window.*`). Factory `wrap_Window.cpp:833`. |
| **`event`** | Moderately Coupled | Medium | `Event.h:27` uses `Variant`; `Event.h:58-80` `ModalDrawCallback` takes `Variant *`. No `lua_State` in `Event.cpp`/`sdl/Event.cpp`. Factory `wrap_Event.cpp:265`. |
| **`thread`** | Moderately Coupled | **Medium-High** | **M0 split:** `love_common` (`Data.cpp:23`, `deprecation.cpp:23`) includes `thread/threads.h`, so `threads.{h,cpp}` + `sdl/{Thread,threads}.{h,cpp}` stay in core; `Channel.cpp`, `ThreadModule.*` (`ThreadModule.h:35`, `ThreadModule.cpp:33-35`), `LuaThread.*` (`LuaThread.cpp:62-103`) are gated behind `LOVE_ENABLE_LUA_LEGACY` until M5+. |
| **`physics`** (`box2d`) | Moderately Coupled | High | All 11 core wrapper files (`World.*`, `Body.*`, `Shape.*`, `Joint.*`, `Contact.*`, `Physics.cpp`, `PolygonShape.cpp`) use `runtime.h`/`Reference.h`/`luax_*`. Gated behind `LOVE_ENABLE_LUA_LEGACY` until M5+. |
| **`love` + `src/love.cpp`** | Tightly Coupled | High | `src/love.cpp:200-335`, `boot.lua` (524L), `callbacks.lua` (355L). Replaced by `src/runtime/` + `love.hpp`. |

---

## 4. Namespace-Macro Finding (`-Dlove=love::internal`)

To expose `namespace love` in `love.hpp` without editing 392 upstream files:
- Engine targets (`love_common`, `love_<mod>_*`, `love_runtime`, `love_capi`) compile with `target_compile_definitions(<target> PRIVATE love=love::internal)`.
- **Verified Spike Results:**
  - `g++ -std=c++17 -fsyntax-only -Dlove=love::internal` passed on **111/117** engine TUs (and `50/50` re-verified subset across `common/`, `graphics/`, `opengl/`, `window/`, `filesystem/`); the 6 failures were `audio/openal/*` due to missing local `alc.h`, resolved by `megasource`.
  - `nm -C Graphics.o` confirmed all 198 exported text symbols live under `love::internal::*`.
- **M0 Spike Still Required (see Unverified §8):** Metal `.mm` (8 files in `src/modules/graphics/metal/`), Vulkan backend, OpenAL TUs with `megasource` headers, MSVC (`/Dlove=love::internal` quoting), and full link of `love_c`.

---

## 5. Complete LÖVE API Parity Matrix (`love-api` 11.5 → `main`/12.0)

Status key: **`1:1`** (same name/semantics), **`Adapted`** (Lua-specific type/callback replaced by C pointer/callback/struct), **`N/A`** (Lua-only runtime/loader). *Generated from `love2d-community/love-api` Lua tables + `tools/api_overrides.json` (which explicitly maps 11.5 `Image`/`Canvas` methods to 12.0 `love_texture_*` and `love_graphics_set_render_targets`).*

| Module | `1:1` Coverage | `Adapted` APIs | `N/A` (Lua-Only) | 12.0 (`main`) Reconciliation | Target Milestone |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **`love`** (root) | `getVersion`, `hasDeprecationOutput`, `setDeprecationOutput` | `boot`/`init`/`run` → unrolled C loop / `love::run<Game>`; `Game::load(args, restarted)` adds `restarted` bool | `love.conf`, `love.errorhandler` (replaced by `love_Config` & `on_error`) | — | **M1** |
| **`window`** | `setMode`, `getMode`, `setTitle`, `getSize`, `getDPIScale`, `showMessageBox`, `setIcon`, `getDisplayCount` | `setMode` flags table → `love_WindowSettings*` | — | `usedpiscale` replaces `highdpi` (`Window.h:298`) | **M1** (core), **M5** (full) |
| **`keyboard`** | `isDown`, `isScancodeDown`, `setKeyRepeat`, `hasKeyRepeat`, `setTextInput`, `getKeyFromScancode`, `getScancodeFromKey` | `isDown(...)` varargs → `is_down_enum(key)` / `_str` + `_Generic` | — | `Key`/`Scancode` enums via `Keyboard.h:592-614` | **M1** |
| **`mouse`** | `isDown`, `getPosition`, `setPosition`, `getX/Y`, `setX/Y`, `setVisible`, `isVisible`, `setGrabbed`, `setRelativeMode`, `newCursor`, `setCursor`, `getSystemCursor` | 1-based `int` buttons (`LOVE_MOUSE_LEFT = 1`) | — | — | **M1** (core), **M5** (cursors) |
| **`event`** | `pump`, `poll`, `clear`, `wait`, `quit` | `push`/`poll` `Variant` → typed `love_Event` union; `_setDefaultModalDrawCallback` → `love_event_set_modal_draw`; intentional MVP omissions: `audiodisconnected` `sources` list, `wheelmoved` `px/py/dir`, `touch*` `t/m`, `joysticksensorupdated` (M5) | `handlers` table (C++ `love::Game` virtuals) | SDL3 drop/theme/audio-disconnect events | **M1** |
| **`timer`** | `step`, `getDelta`, `getAverageDelta`, `getFPS`, `getTime`, `sleep` | — | — | — | **M1** |
| **`graphics`** | `origin`, `clear`, `present`, `isActive`, `push`, `pop`, `translate`, `rotate`, `scale`, `setColor`, `getColor`, `setBackgroundColor`, `setBlendMode`, `setScissor`, `setDefaultFilter`, `setLineWidth`, `rectangle`, `circle`, `ellipse`, `arc`, `line`, `polygon`, `newImage`, `newQuad`, `newFont`, `setFont`, `print`, `newShader`, `setShader`, `newSpriteBatch`, `readbackTexture`, `captureScreenshot` | `draw`/`draw_ex`, `print`/`print_n`, `new_image_ex(settings*)`, `set_render_targets(desc*, n, depth, stencil)` | Deprecated `stencil()` Lua helper (`wrap_Graphics.lua:55`) | **`Image` + `Canvas` unified into `Texture`** (`isRenderTarget()`, `Texture.h:282`); `Text` → `TextBatch`; `Buffer`/`GraphicsReadback` added | **M1–M2** (MVP), **M5** (`Mesh`, `ParticleSystem`, `TextBatch`, `Buffer`, instancing) |
| **`image`** | `newImageData`, `newCompressedData`, `isCompressed` | `ImageData:mapPixel` → C callback + `userdata` or `getPointer` | LuaJIT FFI `wrap_ImageData.lua` | — | **M1–M2** (MVP), **M5** (compressed/encode) |
| **`font`** | `newRasterizer`, `newGlyphData`, `newBMFontRasterizer`, `newImageRasterizer` | — | — | HarfBuzz shaping support | **M2** (via `graphics.newFont`), **M5** (direct) |
| **`audio`** | `newSource`, `play`, `stop`, `pause`, `setVolume`, `getVolume`, `setPosition`, `getActiveSourceCount`, `getPlaybackDevices` | `Source` methods (`love_source_*`); `newSource(path, type)` | — | `openal-soft` 1.24.3 + recording devices | **M2** (MVP), **M5** (effects/filters/recording) |
| **`filesystem`** | `mountFullPath`, `unmount`, `read`, `write`, `append`, `getInfo`, `getDirectoryItems`, `setIdentity`, `getIdentity`, `setSource`, `getSource`, `getSaveDirectory`, `createDirectory`, `remove` | `mount` → `mountFullPath` with `love_MountPermissions` (`physfs/Filesystem.cpp:421`); `File` & `FileData` APIs | `load`, `lines`, `getRequirePath`, `setRequirePath`, `getCRequirePath` | `NativeFile` added | **M2** (MVP), **M5** (full) |
| **`sound`** | `newDecoder`, `newSoundData` | — | LuaJIT FFI `wrap_SoundData.lua` | — | **M5** |
| **`data`** | `newByteData`, `compress`, `decompress`, `encode`, `decode`, `hash` | `pack`/`unpack` → typed C helpers or omitted | LuaJIT FFI `wrap_Data.lua` | — | **M5** |
| **`math`** | `random`, `setRandomSeed`, `noise`, `triangulate`, `isConvex`, `newTransform`, `newBezierCurve`, `newRandomGenerator` | `gammaToLinear`/`linearToGamma` | LuaJIT FFI `wrap_Math.lua` | — | **M5** |
| **`system`** | `getOS`, `getProcessorCount`, `setClipboardText`, `getClipboardText`, `getPowerInfo`, `openURL`, `vibrate` | — | — | — | **M5** |
| **`video`** | `newVideo`, `newVideoStream` | `wrap_Video.lua` stream/audio wiring ported to C++ | — | — | **M5** |
| **`joystick` / `touch` / `sensor`** | `getJoysticks`, `getTouches`, `getData`, etc. | Events delivered in M1 (`love_Event`); device query APIs in M5 | — | SDL3 sensor/gamepad updates | **M1** (events), **M5** (devices) |
| **`thread`** | `newChannel`, `getChannel`, `Channel:push/pop/demand` | `newThread(code)` → `love_thread_new(fn, userdata)` (`Threadable` redesign) | `LuaThread` Lua-string execution | — | **M5+** |
| **`physics`** | `newWorld`, `newBody`, `newFixture`, `new*Shape`, `new*Joint` | Box2D `Reference*` callbacks → C function pointer + `userdata` | — | — | **M5+** |

---

## 6. Third-Party Licenses & LGPL Policy

*(Run an automated license scan such as `reuse` / `scancode` in CI before any binary release).*

| Dependency (`src/libraries` / `megasource/libs`) | License | Linkage & Obligations |
| :--- | :--- | :--- |
| **LÖVE (`love2d/love`)** | zlib/libpng | Permissive; retain copyright notice, mark altered versions clearly, avoid implying official endorsement. |
| **`openal-soft`** | **LGPLv2** (+ BSD-3 parts, `COPYING`) | **MUST be linked dynamically (`SHARED`) by default** even when `LOVE_BUILD_STATIC=ON`. Ship LGPLv2 notice + source offer/link. |
| **`freetype`** | FTL / GPLv2 dual | Use under FreeType License (FTL); credit FreeType in documentation. |
| **`harfbuzz`**, **`glad`**, **`ddsparse`** | MIT | Permissive. |
| **`SDL3`**, **`zlib`**, **`physfs`**, **`box2d`**, **`lodepng`**, **`wuff`** | zlib | Permissive. |
| **`libogg`**, **`libvorbis`**, **`libtheora`** | BSD-3 | Permissive. |
| **`lz4`**, **`xxhash`** | BSD-2 | Permissive. |
| **`libmodplug`**, **`noise1234`** | Public Domain | Permissive. |
| **`spirv_cross`**, **`glslang`** | Apache-2.0 / BSD-3 | Permissive. |

---

## 7. Risk Register

| Risk | Severity | Likelihood | Mitigation |
| :--- | :--- | :--- | :--- |
| **1. Raw Pointer Lifetime Contracts** | High | High | C caller must release all `love_*` objects before `love_quit()`, release on owning thread, and never use stale pointers (UB). Provide debug-build live-object leak counter at `love_quit()` + `dynamic_cast` drawable checks; Go/Rust finalizers must queue releases to owning thread in binding layer. |
| **2. `-Dlove=love::internal` & `config.h` Edit** | Medium | Medium | Verified 111/117 TUs on Linux GCC; run M0 spike for Metal `.mm` (8 files), Vulkan, OpenAL (`megasource` headers), MSVC `/Dlove=love::internal`, and full link. Suppressing Vulkan/Metal in M0 requires an intentional 4-line `#ifndef LOVE_NO_VULKAN`/`METAL` guard in `src/common/config.h:126-132` (tracked in monthly upstream sync). |
| **3. `boot.lua` Ordering & Restart Statics** | High | High | Replicate pre-init static calls, exact module order, `window.setIcon`/display/depth/stencil, 2x `pump()`, second `setIdentity`. Test `love_quit() → love_init()` under ASan (`Module::instances` + static flags). |
| **4. Headless CI OpenGL Context** | Medium | High | `SDL_VIDEODRIVER=offscreen` only wires `OFFSCREEN_GLES_CreateContext` (`SDL_offscreenvideo.c:91`) vs. Core profile (`Window.cpp:154`). Use **`xvfb-run -a` + Mesa `llvmpipe`** and regenerate all 5 baselines in M1 under `llvmpipe`. |
| **5. Schedule Overrun (Generator + Parity + Cross-Platform)** | Medium | High | **`13–20 weeks`** single-engineer floor for MVP (M0a: 2–3w, M0b: 2–3w, M1: 3–5w, M2: 2–3w, M3: 3–4w, M4: 1–2w); full parity (M5A–C) extends beyond MVP. |

---

## 8. Unverified Items (To Resolve in M0)
1. **Enum/String Generator Access:** `StringMap<T, MAX>::Entry *Entries[]` are `private` in `.cpp`/`.h` (`Source.h:140-143`, `Keyboard.cpp:36-80`); M0 must verify whether `tools/gen_api.py` parses `*Entries[]` from source or links a host tool calling public `getConstant(Enum, const char *&)`.
2. **`_Generic` String Literal Behavior on MSVC:** Verified on `gcc` (`-std=c11`) and `clang` (`-std=c11`); MSVC `/std:c11` `_Generic` with string literals / `char[]` decay (C11 DR481) is unverified locally.
3. **`PHYSFS_init("")` Across Platforms:** Upstream `love.cpp` passes `argv[0]` (`boot.lua:65`); whether `PHYSFS_init("")` (when `love_Config.argv0 == NULL`) succeeds on Windows/macOS/Android is unverified.
4. **Macro Spike Remaining Targets:** Metal `.mm`, Vulkan, OpenAL (`megasource`), MSVC quoting, and full `love_c` link.
