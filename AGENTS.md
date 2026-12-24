# Agent Instructions

Before exploring or editing the codebase, read [ARCHITECTURE.md](ARCHITECTURE.md) for the project layout, CMake build pipeline, DLL boundary, runtime lifecycle, subsystem map, and known quirks.

## Key Reminders
- **DLL boundary**: `MainGame/include/DavinciImports.h` manually mirrors `DavinciEngine/include/DavinciEngine.h` — update both when changing `Davinci`'s public API.
- **Runtime layout**: Builds target C++23 (`Ninja`, `x64-Debug`). Both targets output to `out/runtime/`, where `MainGame` copies DLLs, `assets/`, and `scripts/` post-build. Run from `out/runtime/` so CWD-relative XML loads succeed.
- **Keep docs current**: Update `ARCHITECTURE.md` when adding/removing classes, changing build rules, or modifying runtime/data-loading paths.

