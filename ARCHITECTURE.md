# Architecture — The Game (`DavinciEngine` + `MainGame`)

> Concise orientation doc for agents. Keep entries factual and update when classes, build rules, or runtime/data-loading paths change.

## Overview

A Windows-oriented C++23 2D game engine (`DavinciEngine`, built as a DLL) using SDL3, OpenGL 4.6 Core (via vendored GLAD), GLM, stb_image, tinyxml2, Lua 5.4, and sol2, paired with a minimal Lua-driven executable host (`MainGame`).

```
The Game/
├── CMakeLists.txt                  # Top-level build, C++23, routes outputs to out/runtime
├── CMakeSettings.json              # Visual Studio Ninja x64-Debug preset -> out/build/x64-Debug
├── DavinciEngine/
│   ├── CMakeLists.txt              # FetchContent deps, glad static lib, DavinciEngine SHARED DLL (/bigobj)
│   ├── src/                        # Headers and .cpp co-located by subsystem (include root: src/)
│   │   ├── assets/                 # Asset, AssetManager, ShaderAsset, TextureAsset
│   │   ├── core/                   # DavinciAPI, DavinciEngine, FileNode, Framework, ModeManager, SystemTypes, Timer, Utilities
│   │   ├── graphics/               # Graphic, Renderer, Sprite, SpriteAnimation, SpriteGraphic, TextureAtlas, Transform
│   │   ├── physics/                # Collider, Collision, CollisionData, RectangleCollider
│   │   ├── platform/               # Input, LowLevelSystem, LowLevelSystemSDL, Window
│   │   ├── scene/                  # Actor, AIType, Attribute, Background (orphaned), Camera, Object, Scene
│   │   ├── scripting/              # LUAModule (sol2 bindings & isolated environments)
│   │   ├── serialization/          # TXMLWrapper, XMLFileNode, XmlSettings
│   │   └── ui/                     # Button, CommandConsole, GUI, UIControl
│   └── thirdparty/glad/            # Vendored GLAD OpenGL 4.6 loader (gl.c, gl.h, khrplatform.h)
└── MainGame/
    ├── CMakeLists.txt              # Executable, links DavinciEngine, POST_BUILD cleanly copies DLLs/assets/scripts
    ├── include/
    │   ├── DavinciImports.h        # Manual __declspec(dllimport) mirror of DavinciEngine.h
    │   └── Game.h                  # Game singleton (guard: WITCHDOCTOR_H), defines dengine macro
    ├── src/
    │   ├── main.cpp                # Entry point: Engine_Init -> Game::Run -> Engine_Destroy
    │   └── Game.cpp                # Launches scripts/boot.lua, then calls Engine_Run()
    ├── scripts/
    │   ├── boot.lua                # Sets Mode 1 and loads main_menu scene
    │   ├── mainmenu.lua            # Mode 1 (Main Menu) scene script (Enter/Space -> gameplay, Esc -> quit)
    │   └── gameplay.lua            # Mode 2 (Gameplay) scene script (Esc -> main_menu, F5 -> save scene)
    └── assets/
        ├── actors/                 # player.xml, soldier1.xml
        ├── ai/                     # aitypes.xml
        ├── scenes/                 # main_menu.xml, gameplay.xml
        ├── shaders/                # textured_quad.vert, textured_quad.frag, arcane_glow.frag (GLSL 460 core)
        └── textures/               # actors/, mainmenu/, system/notexture.png
```

---

## Build & Packaging (CMake)

- **Generator / Config**: `CMakeSettings.json` defines `x64-Debug` using `Ninja` (`msvc_x64_x64`), building to `out/build/x64-Debug`.
- **Standard**: `CMAKE_CXX_STANDARD 23` (`REQUIRED ON`), CMake >= 3.20.
- **Startup project**: `MainGame` (`VS_STARTUP_PROJECT`).
- **Runtime output directory**: Root `CMakeLists.txt` sets `RUNTIME_OUTPUT_DIRECTORY` to `${CMAKE_SOURCE_DIR}/out/runtime` for **both** `MainGame` and `DavinciEngine`, and pre-creates `out/runtime/assets`, `out/runtime/assets/shaders`, and `out/runtime/scripts`.

### Targets & Dependencies

| Target | Type | Source Selection | Key Flags / Includes | Links |
|---|---|---|---|---|
| `glad` | `STATIC` | `GLOB_RECURSE CONFIGURE_DEPENDS thirdparty/*.{cpp,c}` | `PUBLIC thirdparty/glad/include` | — |
| `DavinciEngine` | `SHARED` (DLL) | `GLOB_RECURSE CONFIGURE_DEPENDS src/*.cpp`, `src/*.h` | `PRIVATE DAVINCIENGINE_EXPORTS`, MSVC `/bigobj` (required by `sol2`); `PUBLIC src`, `${stb_SOURCE_DIR}`, `${sol2_SOURCE_DIR}/include` | `PUBLIC SDL3::SDL3`, `tinyxml2`, `glm`, `glad`, `lua_static`, `sol2` |
| `MainGame` | `EXECUTABLE` | `GLOB_RECURSE CONFIGURE_DEPENDS src/*.cpp` | `PRIVATE MainGame/include` | `PRIVATE DavinciEngine` |

- `DavinciEngine/CMakeLists.txt` mirrors the folder hierarchy in Visual Studio using `source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/src" PREFIX "src" ...)`.
- Internal engine `#include` paths are relative to `DavinciEngine/src/` (e.g., `#include "core/Framework.h"`, `#include "scene/Scene.h"`).

### `FetchContent` Dependencies (declared in `DavinciEngine/CMakeLists.txt`)

- **SDL3** (`libsdl-org/SDL`, `release-3.4.4`) — tests/examples/install disabled.
- **tinyxml2** (`leethomason/tinyxml2`, `11.0.0`) — tests disabled (in-tree vendored copy removed).
- **stb** (`nothings/stb`, `master`) — header-only; `STB_IMAGE_IMPLEMENTATION` lives in `src/assets/TextureAsset.cpp`.
- **Lua** (`walterschell/Lua`, `v5.4.7`) — `BUILD_SHARED_LIBS OFF` set beforehand, `LUA_BUILD_BINARY OFF`, linked as `lua_static`.
- **sol2** (`ThePhD/sol2`, `v3.5.0`) — header-only Lua binding layer.
- **glm** (`g-truc/glm`, `1.0.3`) — math library.

### `MainGame` `POST_BUILD` Copies

All four copy into `$<TARGET_FILE_DIR:MainGame>` (`out/runtime`):
1. `DavinciEngine` DLL (`copy_if_different`)
2. `SDL3::SDL3` DLL (`copy_if_different`)
3. Removes `assets/`, then copies `MainGame/assets` -> `assets/` (`remove_directory` + `copy_directory`)
4. Removes `scripts/`, then copies `MainGame/scripts` -> `scripts/` (`remove_directory` + `copy_directory`)

> **Note**: Because `MainGame` and `DavinciEngine` use `GLOB_RECURSE ... CONFIGURE_DEPENDS`, adding/removing source files is picked up automatically by CMake. Pass `-DFETCHCONTENT_UPDATES_DISCONNECTED=ON` if reconfiguring offline (otherwise `stb` on `master` attempts a `git fetch`).

---

## DLL API Boundary

- `DavinciEngine/src/core/DavinciAPI.h` defines `DAVINCI_API` (`__declspec(dllexport)` when `DAVINCIENGINE_EXPORTS` is defined, else `dllimport`).
- Only `DavinciEngine::Davinci` (`DavinciEngine/src/core/DavinciEngine.h`) is exported, reduced to a **5-method host facade**:
  - `static Davinci* Engine_GetInstance()`
  - `bool Engine_Init()`
  - `void Engine_Run()` (owns the frame loop while `ModeManager::GetMode() != 0`)
  - `bool RunScript(const char* scriptFile)` (resolves via `Framework::ResolveContentPath`, checking direct path then `scripts/<scriptFile>`)
  - `void Engine_Destroy()`
- All gameplay, scene, mode, actor, input, timer, shader, window, and logging APIs live in `LUAModule` and are driven strictly through Lua.
- **Important**: `MainGame` does **not** include `core/DavinciEngine.h`. `MainGame/include/DavinciImports.h` manually mirrors `Davinci` with `__declspec(dllimport)`. **Keep both headers in sync when changing the facade.**
- `MainGame/include/Game.h` defines `#define dengine Davinci::Engine_GetInstance`.

---

## Runtime Lifecycle & Frame Loop

```
main() [MainGame/src/main.cpp]
 ├─ dengine()->Engine_Init() [DavinciEngine/src/core/DavinciEngine.cpp]
 │   1. Framework::GetInstance()
 │   2. AssetManager::GetInstance()       (sets contentPath = exe dir)
 │   3. ModeManager::GetInstance()        (initial gameMode = 1)
 │   4. XmlSettings::GetInstance()->LoadSettings()  (creates/reads settings.xml via ResolveContentPath)
 │   5. Timer::GetInstance()              (auto-calls Start())
 │   6. Window::NewWindow(...)            (SDL_Init + GL 4.6 Core context + GLAD + VSync)
 │   7. Renderer::GetInstance()->Init()   (default 2D GL state, textured_quad.{vert,frag}, unit quad VAO/VBO/EBO)
 │   8. LUAModule::GetInstance()          (opens Lua libs, binds Engine/Input/Timer/Vec2/Camera/Shader/Actor)
 │   9. Input::GetInstance()
 │  10. GUI::GetInstance()
 │  11. Scene::GetInstance()              (creates default OrthographicCamera at window size)
 │
 ├─ Game::GetInstance()->Run() [MainGame/src/Game.cpp]
 │   ├─ dengine()->RunScript("boot.lua")  -> sets Mode 1 & Engine:LoadScene("main_menu")
 │   └─ dengine()->Engine_Run()           -> loops while ModeManager::GetMode() != 0:
 │        1. Framework::Update()          (drains SDL events, updates key/mouse state, focus pause/unpause, quit->mode 0)
 │        2. Timer::Update()              (deltaTime clamped to MAX_DELTA_TIME = 1/30 s)
 │        3. Input::Update()              (snapshots prev/current keys & mouse buttons)
 │        4. Scene::Update()              (scene onUpdate(dt) -> enabled Objects::Update() -> ResolveObjectChanges() -> queued scene load)
 │        5. Renderer::BeginFrame()       (caches frame u_Time, glClear, resets bound GL state cache)
 │        6. Scene::Render()              (world pass by LayeredSceneObjects -> UIControls)
 │        7. GUI::GUI_Render()            (currently a no-op stub; runs before SwapWindow)
 │        8. Renderer::EndFrame()         (SDL_GL_SwapWindow)
 │        9. Timer::SetPreviousTicks()
 │
 └─ dengine()->Engine_Destroy()
     Scene -> Input -> GUI -> Renderer -> LUAModule -> ModeManager
     -> XmlSettings -> (Timer commented out) -> AssetManager (cleans up any remaining assets) -> Framework -> Window (destroys GL context/window + SDL_Quit) -> delete Davinci
```

### Game Modes (`ModeManager`)
- `0` — Exit (terminates `Engine_Run()` loop)
- `1` — Main Menu (`assets/scenes/main_menu.xml` + `scripts/mainmenu.lua`)
- `2` — Gameplay (`assets/scenes/gameplay.xml` + `scripts/gameplay.lua`)

---

## Class Hierarchies

```
Transform (graphics/Transform.h)         # position, rotation, scale, m_iLayer, GetModelMatrix, Save/Load(FileNode*)
 ├─ OrthographicCamera (scene/Camera.h)  # glm::ortho(0, w, h, 0, -100, 100), GetViewMatrix/GetViewProjection
 ├─ Object (scene/Object.h)              # scene entity: virtual ~Object, tags, inputs, Graphic*, Collider*, m_fDepth, m_vec2FollowCamera, m_sScriptPath
 │   └─ Actor (scene/Actor.h)            # XML-driven pawn: Attributes*, AIType*, SpriteAnimation*, TextureAtlas*, nearbyPawns, sol::environment
 └─ UIControl (ui/UIControl.h)           # screen-space UI base (shadows position!)
     └─ Button (ui/Button.h)             # stub implementation

Graphic (graphics/Graphic.h/.cpp)        # abstract: blend, position, SetShader/GetShader (ShaderAsset*), Render, GetSize, GetTextureID
 └─ SpriteGraphic (graphics/SpriteGraphic.h)      # quad graphic: textureID, size, uvOffset, uvScale, GetTextureID()
     └─ Sprite (graphics/Sprite.h)                # TextureAsset*, 8-dir movement (MoveTo/Move/StopMoving/Normalize)
         └─ SpriteAnimation (graphics/SpriteAnimation.h)  # TextureAtlas*, list<Animation>, frame stepping

Asset (assets/Asset.h)                   # ref-counted base (m_iRefCount, m_bIsCached, Reload/Unload)
 ├─ TextureAsset (assets/TextureAsset.h) # stb_image -> GL_TEXTURE_2D + mipmaps (stbi_image_free)
 └─ ShaderAsset (assets/ShaderAsset.h)   # GLSL vertex/fragment compile & link, Reload/Unload, cached uniform setters

Collider (physics/Collider.h)            # abstract: offset, Object*, Clone, Collide, LinesIntersect
 └─ RectangleCollider (physics/RectangleCollider.h)  # AABB, IntersectsPoint/Line, edge/corner getters

FileNode (core/FileNode.h)               # abstract attribute serializer
 └─ XMLFileNode (serialization/XMLFileNode.h)  # tinyxml2::XMLElement adapter
```

---

## Subsystem & File Map

Most engine classes are manual raw-pointer singletons (`GetInstance()` / `Destroy()`) held in file-scope globals inside `core/DavinciEngine.cpp`.

| Subsystem | Files (`DavinciEngine/src/`) | Role & Links |
|---|---|---|
| Facade | `core/DavinciAPI.h`, `core/DavinciEngine.{h,cpp}` | Owns subsystem startup/shutdown, frame loop (`Engine_Run`), and minimal 5-method DLL API for `MainGame`. |
| Core / Loop | `core/Framework.{h,cpp}`, `core/Timer.{h,cpp}`, `core/ModeManager.{h,cpp}`, `core/SystemTypes.h`, `core/Utilities.cpp`, `core/FileNode.h` | `Framework`: SDL events/input buffer + `GetDefaultContentPath()`/`ResolveContentPath()`. `Timer`: Win32 `timeGetTime()` / POSIX `gettimeofday()`, pause/unpause, `deltaTime`. `ModeManager`: static `int gameMode` (default `1`). `Utilities.cpp`: `stat()`-based `Verify_Exists`. |
| Platform | `platform/Window.{h,cpp}`, `platform/Input.{h,cpp}`, `platform/LowLevelSystem.h`, `platform/LowLevelSystemSDL.cpp` | `Window`: SDL3 window + GL 4.6 context + GLAD. `Input`: double-buffered key/mouse arrays (edge-triggered `Pressed`/`Released` + `Held` + scancode helpers). `LowLevelSystemSDL.cpp`: timestamped `printf` logging + `MessageBox` on `FatalError`. |
| Scripting | `scripting/LUAModule.{h,cpp}` | `sol::state` (base/package/string/math/table/os/debug). Binds `Engine` table directly to internal singletons (no `Davinci` userdata), plus `Input`, `Timer`, `Vec2`, `Camera`, `Shader`, and `Actor`. Supports isolated per-script `sol::environment` execution and safe `CallHook`. |
| Serialization | `serialization/XmlSettings.{h,cpp}`, `serialization/TXMLWrapper.{h,cpp}`, `serialization/XMLFileNode.{h,cpp}` | Window config (`settings.xml`, default `1024x768`, 32bpp, windowed) and `tinyxml2` (FetchContent) DOM helpers for scenes, actors, atlases, AI, attributes, colliders. |
| Assets | `assets/Asset.{h,cpp}`, `assets/AssetManager.{h,cpp}`, `assets/TextureAsset.{h,cpp}`, `assets/ShaderAsset.{h,cpp}` | Ref-counted `std::list<Asset*>` cache keyed by relative path (textures) or `vert\|frag` (shaders). `ShaderAsset` implements `Reload()`/`Unload()` and cached typed uniform setters (`SetBool`/`SetInt`/`SetFloat`/`SetVec2..4`/`SetMat4`). |
| Graphics | `graphics/Renderer.{h,cpp}`, `graphics/Graphic.{h,cpp}`, `graphics/SpriteGraphic.{h,cpp}`, `graphics/Sprite.{h,cpp}`, `graphics/SpriteAnimation.{h,cpp}`, `graphics/TextureAtlas.{h,cpp}`, `graphics/Transform.h` | `Renderer` singleton owns default 2D GL state, viewport/clear, `BeginFrame`/`EndFrame` (`SwapWindow`), unit quad (`-0.5..0.5`), default `textured_quad.{vert,frag}` shader, and per-frame blend/shader/texture/VAO state caching. Uniforms bound by name (`u_VP`, `u_Model`, `u_UVOffset`, `u_UVScale`, `u_Time`, `uTexture`=unit 0). `SpriteAnimation::UpdateFrame(dt)` advances frames and updates atlas UVs during `Update()`/`OnAdd()` rather than `Render()`. |
| Scene / Entities | `scene/Scene.{h,cpp}`, `scene/Object.{h,cpp}`, `scene/Actor.{h,cpp}`, `scene/Attribute.{h,cpp}`, `scene/AIType.{h,cpp}`, `scene/Camera.h` | `Scene` holds **static** containers (`SceneObjects`, `LayeredSceneObjects`, `toAdd`, `toRemove`, `cameras`, `tagMap`, `UIControls`), deferred add/remove & scene transitions, XML load/save, and scene script hooks. `Actor` loads XML once per type and duplicates via copy ctor thereafter. |
| Physics | `physics/Collider.{h,cpp}`, `physics/Collision.{h,cpp}`, `physics/CollisionData.{h,cpp}`, `physics/RectangleCollider.{h,cpp}` | Only `CT_RECT` (AABB-vs-AABB) is implemented. `Collision` singleton holds registered `Collider*` list queried by tag (`Collide("ACTOR")`). `CollisionData` is not yet populated by `CollideRectRect`. |
| UI / Console | `ui/GUI.{h,cpp}`, `ui/UIControl.{h,cpp}`, `ui/Button.{h,cpp}`, `ui/CommandConsole.{h,cpp}` | Legacy CEGUI code commented out; `GUI`, `Button`, `cCommandConsole` are currently stubs. `Scene::UIControls` is rendered in screen space but never populated. |
| Orphaned | `scene/Background.h` | Unused legacy header referencing old `GameEngine::EngineObjects`, `TextureManager.h`, `ObjectManager.h`, `MainObject`. |

---

## Data-Driven Flow

1. **Content Paths**: All engine XML, asset, and script lookups resolve through `Framework::ResolveContentPath()` (relative to `out/runtime/` exe dir).
2. **Host Bootstrap**: `MainGame` calls `Engine_Init()`, `RunScript("boot.lua")`, `Engine_Run()`, `Engine_Destroy()`. `boot.lua` sets Mode `1` and calls `Engine:LoadScene("main_menu")`.
3. **Declarative Scenes** (`MainGame/assets/scenes/<name>.xml`) & **Scene Scripts**:
   - `Engine:LoadScene(nameOrPath)` accepts `"main_menu"` / `"gameplay"` (`assets/scenes/<name>.xml`), an `.xml` path, or a `.lua` pure-script scene. Calls inside `Scene::Update()` are deferred via `QueueSceneLoad()`.
   - `Engine:SaveScene(path)` (`Scene::SaveSceneXML`) writes `<Scene>`, `<Camera>`, and `<Actor>` nodes back to XML for future editor round-tripping.
   - Scene scripts run in an isolated `sol::environment` with hooks: `onEnter()`, `onUpdate(dt)`, `onExit()`.
   - `main_menu.xml` (`scripts/mainmenu.lua`, Mode `1`): menu preview of `Actor_Player` (`defaultInput="false"`), Enter/Space -> `gameplay`, Esc -> quit (`mode 0`).
   - `gameplay.xml` (`scripts/gameplay.lua`, Mode `2`): `Actor_Player` + three `Soldier1` instances, Esc -> `main_menu`, F5 -> saves `assets/scenes/saved_gameplay.xml`.
4. **Actor XML** (`MainGame/assets/actors/<lowercase_type>.xml`):
   - Root element name becomes `m_sActorType`. Scene object ID (`m_sObjectName`) comes directly from `<Actor name="..."/>` in scene XML or the optional `name` argument to `Engine:SpawnActor(type, x, y, name)` (falling back to `m_sActorType` if omitted). `Scene::Add()` enforces unique object names with `IsNameInUse`/`MakeUniqueName` (warning and auto-suffixing `_1`, `_2`, ... on duplicates), and `Scene::GetPlayerPtr()` resolves via the `PLAYER` tag.
   - Child elements: `<Attributes>` (`type`: `0=INT`, `1=CHAR`, `2=FLOAT`, `3=DOUBLE`), `<Tags>` (must include `ACTOR`, and `PLAYER` for Player), `<TextureAtlas>` (sheet path + pixel rects), `<Animations>` (`default` + `name/start/end/speed`, optional `blend="alpha|additive|multiply|none"`), optional `<Shader vert="..." frag="..."/>`, optional `<Script file="scripts/..." defaultInput="true|false" defaultAI="true|false"/>`, `<Inputs>`, `<Collision>` (`type="0"` rect).
   - Non-`Player` actors load optional `aitype` attribute from `assets/ai/aitypes.xml` (`evil`, `harmless`).
   - Per-actor Lua scripts run in an isolated `sol::environment` with hooks: `onCreate(self)`, `onUpdate(self, dt)`, `onInput(self)`, `onCollide(self, other)`, `onDestroy(self)`.
   - Lua globals: `Engine` (colon calls: `GetGameMode`, `SetGameMode`, `LoadScene`, `SaveScene`, `ClearScene`, `SpawnActor`, `LoadActor`, `GetActor`, `GetPlayer`, `GetActorsByTag`, `GetAllActors`, `DestroyActor`, `GetCamera`, `GetDefaultShader`, `RunScript`, `Log`, `Warning`, `Error`, `GetWindowWidth`, `GetWindowHeight`, `SetResolution`, `IsFullscreen`, `SetFullscreen`), `Input` (dot calls: `GetMousePosition`, `IsMouseButtonPressed/Held/Released`, `IsKeyPressed/Held/Released` via SDL scancode names), `Timer` (dot calls: `GetDeltaTime`, `GetTicks`, `IsPaused`, `Pause`, `Unpause`), `Vec2`, `Camera`, `Shader`, and `Actor`.
5. **Shaders** (`MainGame/assets/shaders/`):
   - Default `textured_quad.{vert,frag}` (GLSL `#version 460 core`, discards `a < 0.1`). Example custom shader: `arcane_glow.frag` (used by `player.xml`).
   - Vertex attrs: `0=aPos (vec2)`, `1=aUV (vec2)`. Named uniforms bound by `Renderer`: `u_VP`, `u_Model`, `u_UVOffset`, `u_UVScale`, `u_Time` (seconds), `uTexture` (unit `0`).

---

## Known Quirks & Gotchas (Check Before Editing)

- **Duplicate API header**: `MainGame/include/DavinciImports.h` must match `DavinciEngine/src/core/DavinciEngine.h`.
- **Shared shader uniforms**: `Actor:SetShaderFloat`/`Vec2`/etc. write directly to the shared `ShaderAsset` program; actors sharing the same shader need a per-graphic uniform override map if they require distinct per-instance values.
- **Non-virtual `Object::GetModelMatrix()`**: Hides `Transform::GetModelMatrix()`; multiplies `scale` by `m_pGraphic->GetSize()` and applies `m_vec2FollowCamera` parallax + `m_fDepth`.
- **Shadowed member**: `UIControl` declares a private `glm::vec2 position` that shadows `Transform::position`.
- **Double `Timer` note**: `m_pTimer->Destroy()` is commented out in `Davinci::Engine_Destroy()`.
- **Offline CMake configure**: Pass `-DFETCHCONTENT_UPDATES_DISCONNECTED=ON` when reconfiguring without network access; MSVC debug builds require `/bigobj` (already configured in `DavinciEngine/CMakeLists.txt`).
- **Stubbed methods**: `TXMLWrapper::GetAttribute(int|string)`, `GUI::*`, `Button::*`, `cCommandConsole::*`, `Actor::MouseLeftClick`.
