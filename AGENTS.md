# Agent Instructions

Before exploring or editing the codebase, read [ARCHITECTURE.md](ARCHITECTURE.md) for the project layout, CMake build pipeline, DLL boundary, Lua scripting API, runtime lifecycle, subsystem map, and known quirks.

## Key Reminders
- **DLL boundary**: `MainGame/include/DavinciImports.h` manually mirrors the 5-method `Davinci` facade in `DavinciEngine/src/core/DavinciEngine.h` — keep both in sync. Gameplay/scene/input/shader/logging APIs belong in `DavinciEngine/src/scripting/LUAModule.cpp`, not on `Davinci`.
- **Engine folder layout**: Headers and `.cpp` files are co-located under `DavinciEngine/src/<subsystem>/` (`assets`, `core`, `graphics`, `physics`, `platform`, `scene`, `scripting`, `serialization`, `ui`); includes are relative to `DavinciEngine/src/`.
- **Runtime layout**: Builds target C++23 (`Ninja`, `x64-Debug`, MSVC `/bigobj`). Both targets output to `out/runtime/`, where `MainGame` cleanly replaces `assets/` and `scripts/` and copies DLLs post-build. All paths resolve relative to the exe directory via `Framework::ResolveContentPath()`.
- **Keep docs current**: Update `ARCHITECTURE.md` when adding/removing classes, changing build rules, or modifying runtime/data-loading paths.
