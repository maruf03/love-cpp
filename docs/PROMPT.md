# Role & Objective
You are a Principal C++ Systems Architect conducting a **strictly preliminary feasibility audit and architectural blueprint** for a new project called **`love-cpp`**.

The goal of `love-cpp` is to fork the **LÖVE (`love2d/love`)** 2D game engine, decouple its C++ subsystems from Lua/LuaJIT (either via a clean-room strip now or a phased abstraction if total removal has high hidden friction), and expose a dual-layer public interface:
1. An idiomatic **Modern C++ (C++17/C++20)** API (`love.hpp`).
2. A flat, ABI-stable **C99** API (`liblove.h`) engineered specifically for both native C developers and clean FFI bindings in **Go, Zig, Rust, and Odin**.

**CRITICAL CONSTRAINT — NO IMPLEMENTATION YET:**
You are starting in an empty workspace. Do **not** modify upstream source files or begin coding the engine. Your sole deliverable is a comprehensive, evidence-backed feasibility verdict and architectural handoff package that a separate engineering agent can execute against from scratch.

---

# Phase 1: Workspace Setup & Source Acquisition
1. Create a `./_upstream/` directory in the current workspace and clone:
   - `https://github.com/love2d/love.git` (inspect both `main` — the 12.0 development branch — and the latest stable release tag such as `11.5`).
   - `https://github.com/love2d/megasource.git` (shallow clone `--depth 1` is sufficient to inspect dependency wiring).
2. Inspect the local build environment (`cmake`, `ninja`, C++ compiler versions, installed system dev headers) so build recommendations match real local tooling.

---

# Phase 2: Deep Technical Audit (Evidence Required)
Inspect the actual source files in `./_upstream/love` and `./_upstream/megasource`—cite exact file paths, class names, and line ranges for every finding:

1. **Branch Selection Analysis (`main` / 12.0 vs. `11.5`):**
   - Compare backend capabilities (SDL2 vs. SDL3, OpenGL vs. Vulkan/Metal rendering backends), C++ standard requirements, and structural differences between `main` and `11.5`. Recommend which branch `love-cpp` should fork from and explain why.
2. **Lua Coupling & Dependency Matrix:**
   - Audit `src/love.cpp`, `src/modules/love/boot.lua`, `src/modules/love/callbacks.lua`, `src/common/runtime.cpp`, `src/common/Variant.h`, and `src/common/Object.h`.
   - Categorize every module in `src/modules/*` into:
     - **Pure C++ Core:** Directly usable once `wrap_*.cpp` is excluded.
     - **Moderately Coupled:** Uses `Variant`, `Proxy`, or `luax_*` utilities internally (e.g., `thread`, `event`, `data`, `filesystem`).
     - **Tightly Coupled / Lua-Owned:** Lifecycle, error handling, or bootstrapping logic currently executed inside Lua scripts.
3. **Bootstrap & Main-Loop Reconstruction (`boot.lua` → C++):**
   - Trace the exact initialization sequence in `boot.lua` (PhysFS mounting, config parsing, `Window` + `Graphics` context creation, `Timer` & `Event` polling).
   - Identify every hidden invariant (e.g., module registration order, default shader compilation, `love.event.quit("restart")` teardown behavior).
4. **Build System & Dependency Graph (`CMakeLists.txt` & `megasource`):**
   - Trace how `liblove` is built in `CMakeLists.txt`.
   - Identify every CMake target, compiler flag, and third-party dependency tied to LuaJIT or `lua-https`, and verify whether `megasource` can cleanly build without LuaJIT.
5. **Go / Zig / C FFI Ergonomics & ABI Constraints:**
   - Evaluate how LÖVE's internal C++ idioms (`love::StrongRef<T>`, `love::Exception`, `std::vector`, overloaded methods, thread-local graphics state) must be translated across the C99 boundary:
     - Handle strategy (opaque pointers vs. 64-bit generational slot-map handles).
     - Error model (`love::Exception` → thread-local error strings + return codes).
     - Threading rules (OpenGL/Vulkan/Metal context affinity vs. Go goroutine scheduling / `runtime.LockOSThread()`).
     - Loop ownership (callback-driven `love_run()` vs. caller-driven `love_init()` / `love_step()` / `love_shutdown()`).

---

# Phase 3: Deliverables (Write to `./docs/`)
Create a `./docs/` directory and write four clean, self-contained Markdown files:

1. **`./docs/01-FEASIBILITY-REPORT.md`**
   - Executive Go / Conditional-Go / Phased-Go verdict.
   - Module-by-module coupling table with complexity ratings (Low / Medium / High) and exact file/line citations.
   - Decision matrix: **Full Lua Strip Upfront** vs. **Phased Decoupling** (keeping a minimal internal VM stub initially while building the C/C++ facade, then deleting Lua).
   - Risk register (build system friction, upstream merge drift, cross-platform window/GPU context edge cases).

2. **`./docs/02-ARCHITECTURE-BLUEPRINT.md`**
   - Target repository directory layout for `love-cpp`.
   - Layering boundaries (`src/modules/*` core → `love::runtime` C++17 engine layer → `include/love/liblove.h` C99 ABI → `include/love/love.hpp` C++17 RAII wrapper).
   - Exact C++ initialization state machine replacing `boot.lua`.
   - Memory/lifetime model (`StrongRef<T>` bridge, generational handle table, `Variant` replacement using `std::variant`).

3. **`./docs/03-PUBLIC-API-SPEC.md`**
   - Concrete header prototypes (`liblove.h` and `love.hpp`) covering a complete MVP vertical slice:
     - Lifecycle & Configuration (`love_config_t`, `love_run`, `love_step`)
     - Window & Input (`window`, `keyboard`, `mouse`)
     - 2D Graphics (`graphics`, `Image`, `Font`, `Shader`, `Canvas`, transform stack, batching)
     - Audio & Filesystem (`audio`, `Source`, `filesystem`)
   - Explicit FFI design notes for **Go (`cgo` / `purego`)** and **Zig (`@cImport`)** (calling conventions, zero-allocation hot-path draw calls, string slice conventions, thread affinity).

4. **`./docs/04-IMPLEMENTATION-ROADMAP.md`**
   - Ordered, milestone-by-milestone execution plan (Milestone 0: CMake/Megasource headless compile → Milestone 1: Window + Input + 2D Quad → Milestone 2: Text, Audio, Shaders, Canvas → Milestone 3: Complete C/C++ API + Go/Zig FFI smoke tests).
   - Each milestone must include exact target files, acceptance criteria, and verification commands so the next coding agent can execute without guesswork.

---

# Operating Rules
- Keep all cloned repositories inside `./_upstream/` so the root workspace remains clean for `./docs/`.
- Do not fabricate file names, CMake options, or API signatures—verify everything directly against `./_upstream/love` and `./_upstream/megasource`.
- Be candid about engineering trade-offs: highlight where LÖVE's internals are unexpectedly clean and where hidden coupling will consume the most engineering hours.
