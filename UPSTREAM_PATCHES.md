# Upstream Patches Registry

Every intentional modification to upstream `love2d/love` files (`src/modules/**`, `src/common/**`, `src/libraries/**`, `CMakeLists.txt`, `platform/**`, `testing/**`, `extra/**`) must be recorded here in the **same commit** as the change.

| Path | Lines | Reason | Status | Added in (commit) | Upstream-sync risk | Upstreamable? |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `.gitignore` | `78-83` | Append `/build*/`, `.tokensave/`, `.claude/settings.local.json`, and `compile_commands.json` | `APPLIED` | `efddfd4dc` | Low | `no` |
| `.github/pull_request_template.md` | `1-20` | Replace upstream Lua/AI-check PR template with `love-cpp` verification checklist | `APPLIED` | `89f0394c5` | Low | `no` |
| `.github/workflows/ci.yml` | `1-271` | Replace upstream workflow with `love-cpp` daily Linux/Windows CI and `ffi-smoke` job | `APPLIED` | `this commit` | Low | `no` |
| `CMakeLists.txt` | `113-222`, `275-295`, `1383-1646`, `1909-1980` | Add `LOVE_ENABLE_LUA_LEGACY` and `LOVE_BUILD_STATIC` options; gate `lovedep::Lua`, `LOVE_JIT` status, `runtime.cpp`, `Reference.cpp`, and Lua 3p libs; define `love_c` target (with empty-source stub fallback) | `APPLIED` | `this commit` | Medium | `no` |
| `CMakeLists.txt` | `278-1257` | Split `wrap_*` sources from `love_<mod>_root` behind `LOVE_ENABLE_LUA_LEGACY`; gate `love_physics` (`900-1002`); split `love_thread_root` (`1116-1135`) keeping `threads.{h,cpp}` and `sdl/{Thread,threads}.{h,cpp}`; add `PRIVATE love=love::internal` | `APPLIED` | `this commit` | Medium | `no` |
| `CMakeLists.txt` | `656-709` | Add `LOVE_ENABLE_METAL` (`656-682`) and `LOVE_ENABLE_VULKAN` (`683-709`) options | `APPLIED` | `this commit` | Low | `no` |
| `CMakeLists.txt` | `2169-2259` | Wrap `love_c` static dependencies in `$<LINK_GROUP:RESCAN,...>` and add guarded `c99_quad`, `cpp_game`, and `golden_quad` targets | `APPLIED` | `this commit` | Low | `no` |
| `CMakeLists.txt` | `2259-2272` | Add guarded `golden_mvp` C99 test target and `ctest` registration under `NOT LOVE_ENABLE_LUA_LEGACY` | `APPLIED` | `this commit` | Low | `no` |
| `CMakeLists.txt` | `97-102`, `323-350`, `738`, `2173` | Match `LOVE_NO_VULKAN`/`LOVE_NO_METAL` guards to platform, enable `-fobjc-arc` on Apple `.mm` targets, and gate `LINK_GROUP:RESCAN` on `CMAKE_LINK_GROUP_USING_RESCAN_SUPPORTED` | `APPLIED` | `this commit` | Low | `no` |
| `CMakeLists.txt` | `2397-2437` | Update `post_step_move_dll` to target `$<TARGET_FILE_DIR:...>`, guard `post_step_move_dll(love ...)` with `if(TARGET love)`, and copy runtime DLLs (including `love_c`) to `love_c`/test/example targets when `NOT LOVE_ENABLE_LUA_LEGACY` | `APPLIED` | `this commit` | Low | `no` |
| `CMakeLists.txt` | `2210-2220`, `2288-2302`, `2446`, `2456` | Restrict ELF `love_c` exports to `love_*` via generated `love_c.map` version script and `-Wl,--exclude-libs,ALL`; add guarded `abi_audit` C11 test target and `ctest` registration | `APPLIED` | `this commit` | Low | `no` |
| `CMakeLists.txt` | `1440-1446`, `2215-2234`, `2318-2427` | Set hidden visibility on internal `love_*` engine targets when `NOT LOVE_ENABLE_LUA_LEGACY`; exclude `love_internal_*` in `love_c.map` and macOS `love_c_exports.txt`; add `abi_exports` CTest export audit | `APPLIED` | `this commit` | Low | `no` |
| `src/common/config.h` | `126-136` | Guard `LOVE_GRAPHICS_VULKAN` with `#ifndef LOVE_NO_VULKAN` and `LOVE_GRAPHICS_METAL` with `#ifndef LOVE_NO_METAL` | `APPLIED` | `this commit` | Low | `no` |
