# `love-cpp` Implementation Roadmap

This roadmap defines an ordered execution plan using **Dual-Build Phase 0 → Retire Oracle at M2**, `-Dlove=love::internal` namespace isolation, generated enum/string headers (`tools/gen_api.py`), and raw typed pointers.

---

## Milestone 0a: Macro Spike, CMake Split & OpenGL-Only `love_c`
**Estimated Effort:** 2–3 weeks (1 engineer)  
**Goal:** Complete the `-Dlove=love::internal` spike across Metal `.mm`, Vulkan, OpenAL (`megasource`), and MSVC; split `wrap_*` and `thread` primitives in `CMakeLists.txt`; suppress upstream's default Vulkan/Metal backends (`CMakeLists.txt:656-709` + `src/common/config.h:126-132`) via `LOVE_ENABLE_VULKAN=OFF` / `LOVE_ENABLE_METAL=OFF` (`LOVE_NO_VULKAN` / `LOVE_NO_METAL`); compile `love_c` (OpenGL-only) with zero Lua symbols.

## Milestone 0b: Module Factories & Enum/String Generator
**Estimated Effort:** 2–3 weeks (1 engineer)  
**Goal:** Implement `tools/gen_api.py` (`liblove_enums.h` + `capi_enums.cpp` + `love.hpp` enums/wrappers) verified against engine `StringMap`s, and port ~17 MVP module factories + wrap-layer path glue into `src/runtime/Factories.cpp` (including `wrap_Audio.cpp:683-712` OpenAL → `null::Audio` fallback routed through `SDL_LogWarn`/`love_ErrorCallback`).

### Target Files
- `CMakeLists.txt` & `src/common/config.h`:
  - `option(LOVE_ENABLE_LUA_LEGACY "Build Lua bindings and legacy love target" OFF)`, `option(LOVE_BUILD_STATIC "..." OFF)`, `option(LOVE_ENABLE_VULKAN "..." OFF)`, `option(LOVE_ENABLE_METAL "..." OFF)`.
  - Guard `CMakeLists.txt:656-682` (`love_graphics_metal`) behind `if(APPLE AND LOVE_ENABLE_METAL)` and `CMakeLists.txt:683-709` (`love_graphics_vulkan`) behind `if(NOT APPLE AND LOVE_ENABLE_VULKAN)`, and add an intentional 4-line `#ifndef LOVE_NO_VULKAN` / `#ifndef LOVE_NO_METAL` guard in `src/common/config.h:126-132` (tracked in monthly sync).
  - Apply `target_compile_definitions(<target> PRIVATE love=love::internal)` on `love_common`, all `love_<mod>_*`, `love_runtime`, `love_capi` (never on `love_3p_*`, `tests/`, `examples/`).
  - Split each `love_<mod>_root` into core vs. `wrap_*` (`if(LOVE_ENABLE_LUA_LEGACY)`).
  - Split `love_thread_root`: keep `src/modules/thread/threads.{h,cpp}` + `src/modules/thread/sdl/{Thread,threads}.{h,cpp}` in core (`Data.cpp:23`, `deprecation.cpp:23`); gate `Channel.cpp`, `ThreadModule.*`, `LuaThread.*`, `wrap_*`.
  - Gate `love_physics`, `runtime.cpp`, `Reference.cpp`, `lovedep::Lua`, `love_3p_lua53/luasocket/enet/luahttps` behind `LOVE_ENABLE_LUA_LEGACY`.
  - Define **`love_c`** (`SHARED` default, or `STATIC` + `love_cTargets.cmake` + `love_c.pc`; `openal-soft` stays `SHARED`).
- `tools/gen_api.py` & `tools/api_overrides.json` → generates `include/love/liblove_enums.h`, `src/capi/capi_enums.cpp`.
- `megasource/CMakeLists.txt` (align CMake `3.6`/`3.19` policies, guard `lua-5.1.5`/`LuaJIT`).
- `src/runtime/Factories.cpp` (ports `wrap_Audio.cpp:47-92,687,702`, `wrap_Window.cpp:833`, `wrap_Filesystem.cpp:1117`, `wrap_Event.cpp:265`, `wrap_Graphics.cpp` `w_newImage`/`w_newFont`/`w_newShader`).

### Acceptance Criteria
- `-Dlove=love::internal` compiles cleanly on OpenAL (`megasource`), Metal `.mm`, Vulkan, and MSVC.
- `PHYSFS_init("")` (`argv0 == NULL`) tested on Linux, Windows, and macOS (or `argv0` made mandatory if any platform fails).
- `cmake -B build -G Ninja -DLOVE_ENABLE_LUA_LEGACY=OFF && ninja -C build love_c` builds with 0 Lua symbols.
- `cmake -B build-lua -G Ninja -DLOVE_ENABLE_LUA_LEGACY=ON -DLOVE_JIT=OFF && cmake --build build-lua --target love` builds legacy `love` for M1 baseline generation.

### Verification Command
```bash
python3 tools/gen_api.py --check --verify-engine-maps
cmake -B build -G Ninja -DLOVE_ENABLE_LUA_LEGACY=OFF
ninja -C build love_c
nm -u build/liblove_c*.so | grep -E '\blua(L?_)' || echo "PASS: No Lua symbols"
```

---

## Milestone 1: Unrolled `love.run` Primitives, Pointer API, `love::run` & ABI Golden Harness
**Estimated Effort:** 3–5 weeks  
**Goal:** Implement `love::internal::runtime::Engine` (`boot.lua` init + reverse teardown), raw pointer C99 API (`love_init`, `love_quit`, `love_retain/release`, `love_event_*`, `love_timer_*`, `love_graphics_*`, `love_window_*`, `love_keyboard_*`, `love_mouse_*`, `love_quad_set_viewport`, `love_texture_replace_pixels`, `love_graphics_readback_texture`), debug leak counter, `love.hpp` (`love::Game` + `love::run<T>`), restart test, and generate **all 5** `llvmpipe` baselines before oracle retirement.

### Target Files
- `include/love/{liblove_config,liblove_enums,liblove}.h`, `include/love/love.hpp`
- `src/runtime/{Engine,Config,ErrorState}.{h,cpp}`
- `src/capi/capi_{core,enums,events,window,graphics,filesystem}.cpp`
- `tests/lsan.supp`
- `tests/golden/golden_quad.c` (pure C99 ABI test; sets `source_path = "build-lua/testing-copy"`; window `360x240`, `depth=1`, `disable_dpiscale=1`, `resizable=1` matching `testing/conf.lua`; replicates `Quad-1` & `Image-1` via `love_graphics_readback_texture`)
- `examples/c99_quad/main.c` & `examples/cpp_game/main.cpp`

### Acceptance Criteria
- Scripted oracle baseline generation (checks the 5 target graphics tests specifically and copies **all 5** PNGs before M2 oracle retirement):
  ```bash
  rm -rf build-lua/testing-copy && cp -r _upstream/love/testing build-lua/testing-copy
  xvfb-run -a ./build-lua/love build-lua/testing-copy --console --modules graphics | tee build-lua/oracle.log
  for t in Quad Image Canvas Font Shader; do grep -qE "FAIL.*graphics\.$t" build-lua/oracle.log && exit 1; done
  cp build-lua/testing-copy/output/actual/love.test.graphics.{Quad-1,Image-1,Canvas-1,Font-1,Shader-1}.png \
     tests/golden/expected/
  ```
- `c99_quad` and `cpp_game` run with 0 leaks reported by the debug `love_quit()` leak counter and ASan/LSan (`tests/lsan.supp`).
- `love_quit() → love_init()` restart test passes under ASan/UBSan.
- `golden_quad` matches `tests/golden/expected/love.test.graphics.{Quad-1,Image-1}.png` within `<= 1` LSB/channel under `xvfb-run -a`.

### Verification Command
```bash
cmake -B build-asan -G Ninja -DLOVE_ENABLE_LUA_LEGACY=OFF \
  -DCMAKE_C_FLAGS="-fsanitize=address,undefined" \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined" \
  -DCMAKE_SHARED_LINKER_FLAGS="-fsanitize=address,undefined"
ninja -C build-asan c99_quad cpp_game golden_quad
ASAN_OPTIONS=detect_leaks=1 LSAN_OPTIONS=suppressions=tests/lsan.supp \
  xvfb-run -a ./build-asan/tests/golden/golden_quad
```

---

## Milestone 2: MVP Vertical Slice Completion (Lua Oracle Retired from CI)
**Estimated Effort:** 2–3 weeks  
**Goal:** Complete `Font` + metrics, `Shader`, `Canvas`/`RenderTarget` (`new_canvas_ex`, `set_render_targets`), `SpriteBatch` (`add_quad`, `set`, `set_color`, `flush`), OpenAL `Audio`/`Source`, PhysFS `Filesystem` (`mountFullPath`, `File`, `FileData`), and validate `golden_mvp.c` against the `Canvas-1`, `Font-1`, and `Shader-1` baselines generated in M1. Retire legacy Lua oracle from CI.

### Target Files
- `src/capi/capi_audio.cpp`, extended `src/capi/capi_{graphics,filesystem}.cpp`
- `tests/golden/golden_mvp.c`

### Verification Command
```bash
ninja -C build-asan
ALSOFT_DRIVERS=null LSAN_OPTIONS=suppressions=tests/lsan.supp xvfb-run -a \
  ctest --test-dir build-asan --output-on-failure
```

---

## Milestone 3: Vulkan, Metal & Cross-Platform CI (Windows / macOS)
**Estimated Effort:** 3–4 weeks  
**Goal:** Enable `LOVE_ENABLE_VULKAN=ON` and `LOVE_ENABLE_METAL=ON`, stand up Windows (`megasource` MSVC) and macOS (`love_common` `.mm` + Metal) CI builds + automated license scan (`reuse`).

### Target Files
- `CMakeLists.txt`, `.github/workflows/ci.yml`

### Verification Command
`ctest --test-dir build --output-on-failure` on Linux (OpenGL/Vulkan), Windows (MSVC), and macOS (Metal).

---

## Milestone 4: ABI Export & Enum-Size Audit + Multi-Language FFI Smoke Tests
**Estimated Effort:** 1–2 weeks  
**Goal:** Verify `liblove_c` exports only `love_*` C99 symbols (`love::internal::*` hidden), verify ABI enum sizes (`sizeof(love_Key) == 4`, `-fshort-enums` rejected), and run FFI smoke tests in **Rust** (local), **Go (`cgo`/`purego`)**, **Zig (`@cImport`)**, and **Odin** (CI).

### Target Files
- `examples/{rust_ffi,go_cgo,zig_cimport,odin_ffi}/`

### Verification Command
```bash
nm -D --defined-only build/liblove_c*.so | grep -v " T love_" | wc -l
(cd examples/rust_ffi && cargo run)
```

---

## Post-MVP Parity Milestones (Milestone 5+)

- **Milestone 5A — Complete Graphics & Media Parity:** `printf`, `points`, line state, color mask, stencil, shear, `Mesh`, `TextBatch`, `ParticleSystem`, `Buffer`, instancing, `Video`, `sound` (`Decoder`, `SoundData`), `image` (`CompressedImageData`, encode), `font` (`Rasterizer`, `GlyphData`).
- **Milestone 5B — Device, Math, Data & System Parity:** `joystick`, `touch`, `sensor` device query APIs, `math` (`Transform`, `BezierCurve`, `RandomGenerator`), `data` (`ByteData`, `compress`/`decompress`/`hash`), `system`, full `window` & `mouse` cursors.
- **Milestone 5C — `thread` & `physics`:** Redesign `ThreadModule` around `Threadable` + C callback; refactor `physics/box2d/*` callbacks off `Reference *` to C callback + `userdata`; expose `love_thread_*` and `love_physics_*`.
- **Milestone 5D — CI Optimization, Scheduled Tests & Tag-Based Releases:** Move the full cross-platform build & test matrix (Linux OpenGL/Vulkan, Windows MSVC, macOS Metal) to a daily schedule while keeping fast lint and license checks on PRs; add CI build caching (`ccache`/`sccache` and dependency caching) to optimize macOS build speed and resolve >15m runner timeouts; add a `v*` git tag-based release workflow publishing cross-platform artifacts (`liblove_c` shared/static libraries, headers, and `love_c.pc`).
