# Architecture — The Game (`DavinciEngine` + `MainGame`)

> Concise orientation doc for agents. Keep entries factual and update when classes, build rules, or runtime paths change.

## Overview

A Windows-oriented C++23 2D game engine (`DavinciEngine`, built as a DLL) using SDL3, OpenGL 4.6 Core (via vendored GLAD), GLM, stb_image, tinyxml2, Lua 5.4, and sol2, paired with a thin executable host (`MainGame`).

```
The Game/
├── CMakeLists.txt              # Top-level build, C++23, routes outputs to out/runtime
├── CMakeSettings.json          # Visual Studio Ninja x64-Debug preset -> out/build/x64-Debug
├── DavinciEngine/
│   ├── CMakeLists.txt          # FetchContent deps, glad static lib, DavinciEngine SHARED DLL
│   ├── include/                # Engine headers (+ vendored tinyxml2.h, unused Background.h)
│   ├── src/                    # Engine .cpp implementations (+ vendored tinyxml2.cpp)
│   └── thirdparty/glad/        # Vendored GLAD OpenGL 4.6 loader (gl.c, gl.h, khrplatform.h)
└── MainGame/
    ├── CMakeLists.txt          # Executable, links DavinciEngine, POST_BUILD copies DLLs/assets/scripts
    ├── include/
    │   ├── DavinciImports.h    # Manual __declspec(dllimport) mirror of DavinciEngine.h
    │   └── Game.h              # Game singleton (guard: WITCHDOCTOR_H), defines dengine macro
    ├── src/
    │   ├── main.cpp            # Entry point: Engine_Init -> Game::Run -> Engine_Destroy
    │   └── Game.cpp            # Mode loop (0=quit, 1=menu, 2=gameplay) + Lua menu bootstrap
    ├── scripts/                # gui_init.lua (commented CEGUI), gui_mainmenu.lua (scene lifecycle script)
    └── assets/
        ├── actors/             # player.xml, soldier1.xml
        ├── ai/                 # aitypes.xml
        ├── scenes/             # main_menu.xml (declarative Scene XML)
        ├── shaders/            # textured_quad.vert, textured_quad.frag (GLSL 460 core)
        └── textures/           # actors/, mainmenu/, system/notexture.png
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
| `glad` | `STATIC` | `GLOB_RECURSE thirdparty/*.{cpp,c}` | `PUBLIC thirdparty/glad/include` | — |
| `DavinciEngine` | `SHARED` (DLL) | `GLOB_RECURSE CONFIGURE_DEPENDS src/*.cpp`, `include/*.h` | `PRIVATE DAVINCIENGINE_EXPORTS`; `PUBLIC include`, `${stb_SOURCE_DIR}`, `${sol2_SOURCE_DIR}/include` | `PUBLIC SDL3::SDL3`, `tinyxml2`, `glm`, `glad`, `lua_static`, `sol2` |
| `MainGame` | `EXECUTABLE` | `GLOB_RECURSE CONFIGURE_DEPENDS src/*.cpp` | `PRIVATE MainGame/include` | `PRIVATE DavinciEngine` |

### `FetchContent` Dependencies (declared in `DavinciEngine/CMakeLists.txt`)

- **SDL3** (`libsdl-org/SDL`, `release-3.4.4`) — tests/examples/install disabled.
- **tinyxml2** (`leethomason/tinyxml2`, `11.0.0`) — tests disabled.
- **stb** (`nothings/stb`, `master`) — header-only; `STB_IMAGE_IMPLEMENTATION` lives in `TextureAsset.cpp`.
- **Lua** (`walterschell/Lua`, `v5.4.7`) — `BUILD_SHARED_LIBS OFF` set beforehand, `LUA_BUILD_BINARY OFF`, linked as `lua_static`.
- **sol2** (`ThePhD/sol2`, `v3.5.0`) — header-only Lua binding layer.
- **glm** (`g-truc/glm`, `1.0.3`) — math library.

### `MainGame` `POST_BUILD` Copies

All four copy into `$<TARGET_FILE_DIR:MainGame>` (`out/runtime`):
1. `DavinciEngine` DLL (`copy_if_different`)
2. `SDL3::SDL3` DLL (`copy_if_different`)
3. `MainGame/assets` -> `assets/` (`copy_directory`)
4. `MainGame/scripts` -> `scripts/` (`copy_directory`)

> **Note**: Because `DavinciEngine/CMakeLists.txt` uses `GLOB_RECURSE ... CONFIGURE_DEPENDS`, adding new `.cpp`/`.h` files under `DavinciEngine/{src,include}` or `MainGame/src` is picked up automatically by CMake. Also note that `DavinciEngine/{include,src}/tinyxml2.{h,cpp}` are vendored in-tree *and* `tinyxml2` is fetched/linked via `FetchContent`.

---

## DLL API Boundary

- `DavinciEngine/include/DavinciAPI.h` defines `DAVINCI_API` (`__declspec(dllexport)` when `DAVINCIENGINE_EXPORTS` is defined, else `dllimport`).
- Only `DavinciEngine::Davinci` (`DavinciEngine/include/DavinciEngine.h`) is exported. All other engine classes are internal to the DLL.
- **Important**: `MainGame` does **not** include `DavinciEngine.h`. Instead, `MainGame/include/DavinciImports.h` manually redeclares `Davinci` with `__declspec(dllimport)`. **Any change to `Davinci`'s public methods or ABI must be updated in both headers.**
- `MainGame/include/Game.h` defines `#define dengine Davinci::Engine_GetInstance`.

### Exported `Davinci` Facade

- Lifecycle: `Engine_GetInstance()`, `Engine_Destroy()`, `Engine_Init()`, `Engine_Update()`
- Timer: `TimerStart()`, `TimerPause()`, `TimerGetTicks()`
- Mode: `GetGameMode()`, `SetGameMode(int)` (`0`=Exit, `1`=Main Menu, `2`=Gameplay)
- Scripting: `RunScript(const char* scriptFile)`
- Graphics/Window: `SetResolution(int, int)`, `SetFullscreen(bool)`, `IsFullscreen()`, `GetWindowWidth()`, `GetWindowHeight()`
- Logging: `Engine_Log/Warning/Error/FatalError(const char*)`
- Scene helpers: `ClearScene()`, `LoadScene(const char* sceneNameOrPath)`, `SaveScene(const char* scenePath)`, `LoadActor(const char* type, float xPos, float yPos)`

---

## Runtime Lifecycle & Frame Loop

```
main() [MainGame/src/main.cpp]
 ├─ dengine()->Engine_Init() [DavinciEngine/src/DavinciEngine.cpp]
 │   1. Framework::GetInstance()
 │   2. AssetManager::GetInstance()       (sets contentPath = exe dir)
 │   3. ModeManager::GetInstance()        (initial gameMode = 1)
 │   4. XmlSettings::GetInstance()->LoadSettings()  (creates/reads settings.xml)
 │   5. Timer::GetInstance()              (auto-calls Start())
 │   6. Window::NewWindow(...)            (SDL_Init + GL 4.6 Core context + GLAD + VSync)
 │   7. QuadRenderer::Init()              (loads textured_quad.{vert,frag}, builds VAO/VBO/EBO)
 │   8. LUAModule::GetInstance()          (opens Lua libs, binds Engine usertype)
 │   9. Input::GetInstance()
 │  10. GUI::GetInstance()
 │  11. Scene::GetInstance()              (creates default OrthographicCamera at window size)
 │
 ├─ Game::GetInstance()->Run() [MainGame/src/Game.cpp]
 │   while (GetGameMode() != 0):
 │     mode 1: LoadMainMenu() once -> LoadScene("main_menu") (assets/scenes/main_menu.xml + scripts/gui_mainmenu.lua)
 │             -> Engine_Update()
 │     mode 2: Engine_Update()
 │
 │   Engine_Update() per frame:
 │     1. Framework::Update()             (drains SDL events, updates key/mouse state, focus pause/unpause, quit->mode 0)
 │     2. Timer::Update()                 (deltaTime clamped to MAX_DELTA_TIME = 1/30 s)
 │     3. Input::Update()                 (snapshots prev/current keys & mouse buttons)
 │     4. Scene::Update()                 (scene onUpdate(dt) -> enabled Objects::Update() -> ResolveObjectChanges() -> queued scene load)
 │     5. Scene::Render()                 (glClear -> world pass by LayeredSceneObjects -> UIControls -> SwapWindow)
 │     6. GUI::GUI_Render()               (currently a no-op stub)
 │     7. Timer::SetPreviousTicks()
 │
 └─ dengine()->Engine_Destroy()
     Scene -> Input -> GUI -> QuadRenderer::Shutdown -> LUAModule -> ModeManager
     -> XmlSettings -> (Timer commented out) -> AssetManager -> Framework -> Window -> delete Davinci
```

---

## Class Hierarchies

```
Transform (Transform.h)                  # position, rotation, scale, m_iLayer, GetModelMatrix, Save/Load(FileNode*)
 ├─ OrthographicCamera (Camera.h)        # glm::ortho(0, w, h, 0, -100, 100), GetViewMatrix/GetViewProjection
 ├─ Object (Object.h)                    # scene entity: tags, inputs, Graphic*, Collider*, m_fDepth, m_vec2FollowCamera
 │   └─ Actor (Actor.h)                  # XML-driven pawn: Attributes*, AIType*, SpriteAnimation*, TextureAtlas*, nearbyPawns
 └─ UIControl (UIControl.h)              # screen-space UI base (shadows position!)
     └─ Button (Button.h)                # stub implementation

Graphic (Graphic.h/.cpp)                # abstract: blend, position, SetShader/GetShader (ShaderAsset*), Render, GetSize, GetTextureID
 └─ SpriteGraphic (SpriteGraphic.h)      # quad graphic: textureID, size, uvOffset, uvScale, GetTextureID()
     └─ Sprite (Sprite.h)                # TextureAsset*, 8-dir movement (MoveTo/Move/Normalize)
         └─ SpriteAnimation (SpriteAnimation.h)  # TextureAtlas*, list<Animation>, frame stepping

Asset (Asset.h)                          # ref-counted base (m_iRefCount, m_bIsCached, Reload/Unload)
 ├─ TextureAsset (TextureAsset.h)        # stb_image -> GL_TEXTURE_2D + mipmaps (stbi_image_free)
 └─ ShaderAsset (ShaderAsset.h)          # GLSL vertex/fragment compile & link, Reload/Unload, cached uniform setters

Collider (Collider.h)                    # abstract: offset, Object*, Clone, Collide, LinesIntersect
 └─ RectangleCollider (RectangleCollider.h)  # AABB, IntersectsPoint/Line, edge/corner getters

FileNode (FileNode.h)                    # abstract attribute serializer
 └─ XMLFileNode (XMLFileNode.h)          # tinyxml2::XMLElement adapter
```

---

## Subsystem & File Map

Most engine classes are manual raw-pointer singletons (`GetInstance()` / `Destroy()`) held in file-scope globals inside `DavinciEngine.cpp`.

| Subsystem | Files (`DavinciEngine/`) | Role & Links |
|---|---|---|
| Facade | `DavinciAPI.h`, `DavinciEngine.{h,cpp}` | Owns subsystem startup/shutdown, exposes DLL API to `MainGame` and `LUAModule` |
| Platform / Loop | `Framework.{h,cpp}`, `Window.{h,cpp}`, `SystemTypes.h`, `LowLevelSystem.h`, `LowLevelSystemSDL.cpp`, `Utilities.cpp` | `Framework`: SDL events/input buffer + `GetDefaultContentPath()` (Win32 `GetModuleFileNameA`). `Window`: SDL3 window + GL 4.6 context + GLAD. `LowLevelSystemSDL.cpp`: timestamped `printf` logging + `MessageBox` on `FatalError`. `Utilities.cpp`: `stat()`-based `Verify_Exists`. |
| Time / State | `Timer.{h,cpp}`, `ModeManager.{h,cpp}` | `Timer`: Win32 `timeGetTime()` / POSIX `gettimeofday()`, pause/unpause, `deltaTime`. `ModeManager`: static `int gameMode` (default `1`). |
| Input | `Input.{h,cpp}` | Double-buffered key/mouse arrays copied from `Framework` each frame. |
| Scripting | `LUAModule.{h,cpp}` | `sol::state` with base/package/string/math/table/os/debug libs. Binds `Vec2`, `Camera`, `Shader`, `Actor`, `Engine`, `Input`, and `Timer`. Supports isolated per-script `sol::environment` execution and safe `CallHook` lifecycle dispatch. |
| Settings / XML | `XmlSettings.{h,cpp}`, `TXMLWrapper.{h,cpp}`, `FileNode.h`, `XMLFileNode.{h,cpp}`, `tinyxml2.{h,cpp}` | Window config (`settings.xml`, default `1024x768`, 32bpp, windowed) and XML DOM helpers for actors, atlases, AI, attributes, colliders. |
| Assets | `Asset.{h,cpp}`, `AssetManager.{h,cpp}`, `TextureAsset.{h,cpp}`, `ShaderAsset.{h,cpp}`, `TextureAtlas.{h,cpp}` | Ref-counted `std::list<Asset*>` cache keyed by relative path (textures) or `vert\|frag` (shaders). `ShaderAsset` implements `Reload()`/`Unload()` and cached typed uniform setters (`SetBool`/`SetInt`/`SetFloat`/`SetVec2..4`/`SetMat4`). `TextureAtlas` is separately ref-counted and maps frame names to UV offset/scale. |
| Rendering | `QuadRenderer.{h,cpp}`, `Graphic.{h,cpp}`, `SpriteGraphic.{h,cpp}`, `Sprite.{h,cpp}`, `SpriteAnimation.{h,cpp}`, `Camera.h` | Single unit quad (`-0.5..0.5`) drawn via `QuadRenderer::DrawQuad(..., shader, blend)` defaulting to `assets/shaders/textured_quad.{vert,frag}` (alpha discard `< 0.1`). Uniforms are bound by name (`u_VP`, `u_Model`, `u_UVOffset`, `u_UVScale`, `uTexture`=unit 0), and `Graphic::blend` modes are applied per draw. `Graphic` owns optional ref-counted `ShaderAsset*` via `SetShader`/`GetShader`. |
| Scene / Entities | `Scene.{h,cpp}`, `Object.{h,cpp}`, `Actor.{h,cpp}`, `Attribute.{h,cpp}`, `AIType.{h,cpp}` | `Scene` holds **static** containers (`SceneObjects`, `LayeredSceneObjects`, `toAdd`, `toRemove`, `cameras`, `tagMap`, `UIControls`). Deferred add/remove happens at end of `Scene::Update()`. `Actor` loads XML once per type and duplicates via copy ctor thereafter. |
| Collision | `Collider.{h,cpp}`, `Collision.{h,cpp}`, `CollisionData.{h,cpp}`, `RectangleCollider.{h,cpp}` | Only `CT_RECT` (AABB-vs-AABB) is implemented. `Collision` singleton holds registered `Collider*` list queried by tag (`Collide("ACTOR")`). `CollisionData` is not yet populated by `CollideRectRect`. |
| UI / Console | `GUI.{h,cpp}`, `UIControl.{h,cpp}`, `Button.{h,cpp}`, `CommandConsole.{h,cpp}` | Legacy CEGUI code commented out; `GUI`, `Button`, `cCommandConsole` are currently stubs. `Scene::UIControls` is rendered in screen space but never populated. |
| Orphaned | `Background.h` | Unused legacy header referencing old `GameEngine::EngineObjects`, `TextureManager.h`, `ObjectManager.h`, `MainObject`. |

---

## Data-Driven Flow

1. **Content Paths**: All engine XML, asset, and script lookups resolve through `Framework::ResolveContentPath()` (relative to the executable directory `out/runtime/`).
2. **Declarative Scenes** (`MainGame/assets/scenes/<name>.xml`) & **Scene Scripts**:
   - `Engine:LoadScene(nameOrPath)` accepts `"main_menu"` (`assets/scenes/main_menu.xml`), an `.xml` path, or a `.lua` pure-script scene. Calls inside `Scene::Update()` are safely deferred via `QueueSceneLoad()`.
   - `Scene::SaveSceneXML(path)` writes the current `<Scene>`, `<Camera>`, and `<Actor>` list back to XML for future editor round-tripping.
   - Scene scripts run in an isolated `sol::environment` with hooks: `onEnter()`, `onUpdate(dt)`, `onExit()`.
   - `MainGame/assets/scenes/main_menu.xml` spawns `Actor_Player` + three `Soldier1` instances and attaches `scripts/gui_mainmenu.lua`.
3. **Actor XML** (`MainGame/assets/actors/<lowercase_type>.xml`):
   - Root element name becomes `m_sActorType` (if `"Player"` case-insensitively, default object ID is `"Actor_Player"`; otherwise `<type>_<n>`, overridable via scene XML or `Engine:SpawnActor(type, x, y, name)`).
   - Child elements: `<Attributes>` (`type`: `0=INT`, `1=CHAR`, `2=FLOAT`, `3=DOUBLE`), `<Tags>` (must include `ACTOR`, and `PLAYER` for Player), `<TextureAtlas>` (sheet path + pixel rects), `<Animations>` (`default` + `name/start/end/speed`, optional `blend="alpha|additive|multiply|none"`), optional `<Shader vert="..." frag="..."/>`, optional `<Script file="scripts/..." defaultInput="true|false" defaultAI="true|false"/>`, `<Inputs>`, `<Collision>` (`type="0"` rect).
   - Non-`Player` actors load optional `aitype` attribute from `assets/ai/aitypes.xml` (`evil`, `harmless`).
   - Per-actor Lua scripts run in their own isolated `sol::environment` with hooks: `onCreate(self)`, `onUpdate(self, dt)`, `onInput(self)`, `onCollide(self, other)`, `onDestroy(self)`.
   - Lua globals available: `Engine` (`LoadScene`, `SaveScene`, `ClearScene`, `SpawnActor`, `LoadActor`, `GetActor`, `GetPlayer`, `GetActorsByTag`, `GetAllActors`, `DestroyActor`, `GetCamera`, `GetDefaultShader`, `RunScript`, `Log/Warning/Error`, window/mode helpers), `Input` (`GetMousePosition`, `IsMouseButtonPressed/Held/Released`, `IsKeyPressed/Held/Released` via SDL scancode names), `Timer` (`GetDeltaTime`, `GetTicks`, `IsPaused`, `Pause`, `Unpause`), `Vec2`, `Camera`, `Shader`, and `Actor` (transform, layer/depth/visibility, tags, attributes, movement, animation, shaders, blend mode, script flags).
4. **Shaders** (`MainGame/assets/shaders/`):
   - Default `textured_quad.{vert,frag}` (GLSL `#version 460 core`, discards `a < 0.1`). Example custom shader: `arcane_glow.frag` (used by `player.xml`).
   - Vertex attrs: `0=aPos (vec2)`, `1=aUV (vec2)`. Named uniforms bound by `QuadRenderer`: `u_VP`, `u_Model`, `u_UVOffset`, `u_UVScale`, `u_Time` (seconds), `uTexture` (unit `0`).

---

## Known Quirks & Gotchas (Check Before Editing)

- **Duplicate API header**: `MainGame/include/DavinciImports.h` must match `DavinciEngine/include/DavinciEngine.h`.
- **Duplicate tinyxml2**: Both in-tree `DavinciEngine/{include,src}/tinyxml2.{h,cpp}` and `FetchContent` `tinyxml2` `11.0.0` are present in the build.
- **Non-virtual `Object::GetModelMatrix()`**: Hides `Transform::GetModelMatrix()`; multiplies `scale` by `m_pGraphic->GetSize()` and applies `m_vec2FollowCamera` parallax + `m_fDepth`.
- **Rendering mutates animation**: `SpriteAnimation::Render()` advances `animation->frame` and updates `uvOffset`/`uvScale` during the render pass.
- **`Window::SetSize` re-inits SDL/GL**: Calls `SDLInit()` and `OGLInit()` again instead of resizing the existing `SDL_Window`.
- **Shadowed member**: `UIControl` declares a private `glm::vec2 position` that shadows `Transform::position`.
- **Double `Timer` note**: `m_pTimer->Destroy()` is commented out in `Davinci::Engine_Destroy()`.
- **Stubbed methods**: `TXMLWrapper::GetAttribute(int|string)`, `GUI::*`, `Button::*`, `cCommandConsole::*`, `Actor::MouseLeftClick`.

