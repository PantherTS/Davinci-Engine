#include "assets/ShaderAsset.h"
#include "core/Framework.h"
#include "core/ModeManager.h"
#include "core/Timer.h"
#include "graphics/Graphic.h"
#include "graphics/Renderer.h"
#include "platform/Input.h"
#include "platform/LowLevelSystem.h"
#include "platform/Window.h"
#include "scene/Actor.h"
#include "scene/Camera.h"
#include "scene/Scene.h"
#include "scripting/LUAModule.h"
#include "SDL3/SDL.h"
#include "serialization/XmlSettings.h"
#include "ui/GUI.h"
#include <algorithm>
#include <cctype>
#include <glm/glm.hpp>

using namespace DavinciEngine;

namespace
{
	std::string ToLowerCopy(const std::string& input)
	{
		std::string out = input;
		std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		return out;
	}

	MouseButton ParseMouseButton(const sol::object& arg)
	{
		if (arg.is<int>())
		{
			int idx = arg.as<int>();
			if (idx >= 0 && idx < MOUSE_BUTTON_MAX)
			{
				return static_cast<MouseButton>(idx);
			}
			return MOUSE_BUTTON_UNDEFINED;
		}

		if (arg.is<std::string>())
		{
			std::string name = ToLowerCopy(arg.as<std::string>());
			if (name == "left" || name == "lmb") return MOUSE_BUTTON_LEFT;
			if (name == "middle" || name == "mmb") return MOUSE_BUTTON_MIDDLE;
			if (name == "right" || name == "rmb") return MOUSE_BUTTON_RIGHT;
		}

		return MOUSE_BUTTON_UNDEFINED;
	}

	SDL_Scancode ParseScancode(const sol::object& arg)
	{
		if (arg.is<int>())
		{
			return static_cast<SDL_Scancode>(arg.as<int>());
		}

		if (arg.is<std::string>())
		{
			return SDL_GetScancodeFromName(arg.as<std::string>().c_str());
		}

		return SDL_SCANCODE_UNKNOWN;
	}
}

LUAModule* LUAModule::m_pLUAModule = nullptr;

LUAModule::LUAModule()
{
	m_LUAState.open_libraries(
		sol::lib::base,
		sol::lib::package,
		sol::lib::string,
		sol::lib::math,
		sol::lib::table,
		sol::lib::os,
		sol::lib::debug);

	BindEngine();
}

LUAModule::~LUAModule()
{}

LUAModule* LUAModule::GetInstance()
{
	if (!m_pLUAModule) {
		m_pLUAModule = new LUAModule();
	}
	return m_pLUAModule;
}

void LUAModule::Destroy()
{
	if (m_pLUAModule) {
		delete m_pLUAModule;
		m_pLUAModule = nullptr;
	}
}

sol::state& LUAModule::GetLuaState() {
	return m_LUAState;
}

bool LUAModule::HasHook(const sol::environment& env, const char* hookName) const
{
	if (!env.valid())
	{
		return false;
	}
	sol::object obj = env[hookName];
	return obj.valid() && obj.get_type() == sol::type::function;
}

bool LUAModule::ExecuteInEnvironment(const std::string& resolvedScriptPath, sol::environment& env)
{
	if (!Verify_Exists(resolvedScriptPath.c_str(), false))
	{
		Error("Lua script not found: %s", resolvedScriptPath.c_str());
		return false;
	}

	sol::load_result script = m_LUAState.load_file(resolvedScriptPath);
	if (!script.valid())
	{
		sol::error err = script;
		Error("Lua Load Error (%s): %s", resolvedScriptPath.c_str(), err.what());
		return false;
	}

	env = sol::environment(m_LUAState, sol::create, m_LUAState.globals());
	sol::protected_function fn = script;
	sol::set_environment(env, fn);

	sol::protected_function_result result = fn();
	if (!result.valid())
	{
		sol::error err = result;
		Error("Lua Runtime Error (%s): %s", resolvedScriptPath.c_str(), err.what());
		return false;
	}

	return true;
}

void LUAModule::BindEngine()
{
	// Vec2 (glm::vec2)
	m_LUAState.new_usertype<glm::vec2>("Vec2",
		sol::constructors<glm::vec2(), glm::vec2(float, float)>(),
		"x", &glm::vec2::x,
		"y", &glm::vec2::y,
		sol::meta_function::addition, [](const glm::vec2& a, const glm::vec2& b) { return a + b; },
		sol::meta_function::subtraction, [](const glm::vec2& a, const glm::vec2& b) { return a - b; },
		sol::meta_function::multiplication, sol::overload(
			[](const glm::vec2& a, float s) { return a * s; },
			[](float s, const glm::vec2& a) { return s * a; }
		),
		"Length", [](const glm::vec2& v) { return glm::length(v); },
		"Distance", [](const glm::vec2& a, const glm::vec2& b) { return glm::distance(a, b); },
		"Normalize", [](const glm::vec2& v) {
			float len = glm::length(v);
			return len > 0.0f ? v / len : glm::vec2(0.0f);
		}
	);

	// OrthographicCamera
	m_LUAState.new_usertype<OrthographicCamera>("Camera",
		sol::no_constructor,
		"x", sol::property(
			[](const OrthographicCamera& c) { return c.position.x; },
			[](OrthographicCamera& c, float x) { c.position.x = x; }),
		"y", sol::property(
			[](const OrthographicCamera& c) { return c.position.y; },
			[](OrthographicCamera& c, float y) { c.position.y = y; }),
		"position", sol::property(
			[](const OrthographicCamera& c) { return c.position; },
			[](OrthographicCamera& c, const glm::vec2& p) { c.position = p; }),
		"rotation", &OrthographicCamera::rotation,
		"scale", &OrthographicCamera::scale,
		"SetPosition", [](OrthographicCamera& c, float x, float y) { c.position = glm::vec2(x, y); },
		"GetPosition", [](const OrthographicCamera& c) { return c.position; }
	);

	// ShaderAsset
	m_LUAState.new_usertype<ShaderAsset>("Shader",
		sol::no_constructor,
		"IsValid", &ShaderAsset::IsValid,
		"Reload", &ShaderAsset::Reload,
		"SetBool", [](ShaderAsset& s, const std::string& name, bool v) { s.Bind(); s.SetBool(name, v); },
		"SetInt", [](ShaderAsset& s, const std::string& name, int v) { s.Bind(); s.SetInt(name, v); },
		"SetFloat", [](ShaderAsset& s, const std::string& name, float v) { s.Bind(); s.SetFloat(name, v); },
		"SetVec2", [](ShaderAsset& s, const std::string& name, float x, float y) { s.Bind(); s.SetVec2(name, glm::vec2(x, y)); },
		"SetVec3", [](ShaderAsset& s, const std::string& name, float x, float y, float z) { s.Bind(); s.SetVec3(name, glm::vec3(x, y, z)); },
		"SetVec4", [](ShaderAsset& s, const std::string& name, float x, float y, float z, float w) { s.Bind(); s.SetVec4(name, glm::vec4(x, y, z, w)); }
	);

	// Actor (covers Transform, Object, Sprite/SpriteAnimation, Attributes, Shaders, Script hooks)
	m_LUAState.new_usertype<Actor>("Actor",
		sol::no_constructor,
		// Identity / lifecycle
		"GetName", &Actor::GetName,
		"GetType", &Actor::GetType,
		"Destroy", &Actor::Destroy,
		"IsEnabled", &Actor::IsEnabled,
		"Enable", &Actor::Enable,
		"Disable", &Actor::Disable,

		// Transform & layering
		"x", sol::property(
			[](const Actor& a) { return a.position.x; },
			[](Actor& a, float x) { a.position.x = x; }),
		"y", sol::property(
			[](const Actor& a) { return a.position.y; },
			[](Actor& a, float y) { a.position.y = y; }),
		"position", sol::property(
			[](const Actor& a) { return a.position; },
			[](Actor& a, const glm::vec2& p) { a.position = p; }),
		"rotation", &Actor::rotation,
		"scale", &Actor::scale,
		"layer", sol::property(
			[](const Actor& a) { return a.GetLayer(); },
			[](Actor& a, int l) { a.SetLayer(l); }),
		"depth", sol::property(
			[](const Actor& a) { return a.GetDepth(); },
			[](Actor& a, float d) { a.SetDepth(d); }),
		"visible", sol::property(
			[](const Actor& a) { return a.IsVisible(); },
			[](Actor& a, bool v) { a.SetVisible(v); }),
		"followCamera", sol::property(
			[](const Actor& a) { return a.GetFollowCamera(); },
			[](Actor& a, const glm::vec2& f) { a.SetFollowCamera(f); }),
		"SetPosition", [](Actor& a, float x, float y) { a.position = glm::vec2(x, y); },
		"GetPosition", [](const Actor& a) { return a.position; },
		"SetScale", [](Actor& a, float sx, float sy) { a.scale = glm::vec2(sx, sy); },
		"SetLayer", &Actor::SetLayer,
		"GetLayer", &Actor::GetLayer,
		"SetVisible", &Actor::SetVisible,
		"IsVisible", &Actor::IsVisible,
		"SetFollowCamera", [](Actor& a, float fx, float fy) { a.SetFollowCamera(glm::vec2(fx, fy)); },

		// Tags
		"HasTag", &Actor::HasTag,
		"AddTag", &Actor::AddTag,
		"RemoveTag", &Actor::RemoveTag,

		// Dynamic attributes
		"HasAttribute", &Actor::HasAttribute,
		"GetInt", &Actor::GetInt,
		"GetFloat", &Actor::GetFloat,
		"GetDouble", &Actor::GetDouble,
		"GetString", &Actor::GetString,
		"SetInt", &Actor::SetInt,
		"SetFloat", &Actor::SetFloat,
		"SetDouble", &Actor::SetDouble,
		"SetString", &Actor::SetString,

		// Movement & animation
		"MoveTo", &Actor::MoveTo,
		"StopMoving", &Actor::StopMoving,
		"IsMoving", &Actor::IsMoving,
		"SetSpeed", &Actor::SetSpeed,
		"GetSpeed", &Actor::GetSpeed,
		"PlayAnimation", &Actor::PlayAnimation,
		"SetFacing", &Actor::SetFacing,
		"GetFacing", &Actor::GetFacing,
		"SetAction", &Actor::SetAction,
		"GetAction", &Actor::GetAction,
		"GetCurrentAnimation", &Actor::GetCurrentAnimation,
		"GetAnimationNames", &Actor::GetAnimationNames,

		// Rendering & shaders
		"SetShader", &Actor::SetShader,
		"GetShader", [](Actor& a) -> ShaderAsset* {
			return a.GetGraphic() ? a.GetGraphic()->GetShader() : nullptr;
		},
		"SetBlendMode", sol::overload(
			[](Actor& a, int m) { a.SetBlendMode(m); },
			[](Actor& a, const std::string& m) { a.SetBlendModeByName(m); }
		),
		"SetShaderBool", [](Actor& a, const std::string& name, bool v) {
			if (ShaderAsset* s = a.GetGraphic() ? a.GetGraphic()->GetShader() : nullptr) { s->Bind(); s->SetBool(name, v); }
		},
		"SetShaderInt", [](Actor& a, const std::string& name, int v) {
			if (ShaderAsset* s = a.GetGraphic() ? a.GetGraphic()->GetShader() : nullptr) { s->Bind(); s->SetInt(name, v); }
		},
		"SetShaderFloat", [](Actor& a, const std::string& name, float v) {
			if (ShaderAsset* s = a.GetGraphic() ? a.GetGraphic()->GetShader() : nullptr) { s->Bind(); s->SetFloat(name, v); }
		},
		"SetShaderVec2", [](Actor& a, const std::string& name, float x, float y) {
			if (ShaderAsset* s = a.GetGraphic() ? a.GetGraphic()->GetShader() : nullptr) { s->Bind(); s->SetVec2(name, glm::vec2(x, y)); }
		},
		"SetShaderVec3", [](Actor& a, const std::string& name, float x, float y, float z) {
			if (ShaderAsset* s = a.GetGraphic() ? a.GetGraphic()->GetShader() : nullptr) { s->Bind(); s->SetVec3(name, glm::vec3(x, y, z)); }
		},
		"SetShaderVec4", [](Actor& a, const std::string& name, float x, float y, float z, float w) {
			if (ShaderAsset* s = a.GetGraphic() ? a.GetGraphic()->GetShader() : nullptr) { s->Bind(); s->SetVec4(name, glm::vec4(x, y, z, w)); }
		},

		// AI / Scripting
		"GetNearbyActors", &Actor::GetNearbyActors,
		"SetScript", &Actor::SetScript,
		"SetUseDefaultInput", &Actor::SetUseDefaultInput,
		"SetUseDefaultAI", &Actor::SetUseDefaultAI
	);

	// Engine table (binds directly to internal engine singletons)
	sol::table engineTable = m_LUAState.create_named_table("Engine");
	engineTable["GetGameMode"] = [](sol::object) {
		return ModeManager::GetInstance()->GetMode();
	};
	engineTable["SetGameMode"] = [](sol::object, int mode) {
		Log("Setting Game Mode to %d", mode);
		ModeManager::GetInstance()->SetMode(mode);
	};
	engineTable["LoadActor"] = [](sol::object, const std::string& type, glm::vec2 position) {
		if (Actor::LoadActor(type.c_str(), position))
		{
			return true;
		}
		Error("Unable to load Actor Type %s. Check Log.", type.c_str());
		return false;
	};
	engineTable["SpawnActor"] = sol::overload(
		[](sol::object, const std::string& type, glm::vec2 position) {
			return Actor::SpawnActor(type.c_str(), position, nullptr);
		},
		[](sol::object, const std::string& type, glm::vec2 position, const std::string& name) {
			return Actor::SpawnActor(type.c_str(), position, name.c_str());
		}
	);
	engineTable["GetActor"] = [](sol::object, const std::string& name) -> Actor* {
		return dynamic_cast<Actor*>(Scene::GetInstance()->FindObject(name));
	};
	engineTable["GetPlayer"] = [](sol::object) -> Actor* {
		return dynamic_cast<Actor*>(Scene::GetInstance()->GetPlayerPtr());
	};
	engineTable["GetActorsByTag"] = [](sol::object, const std::string& tag) {
		std::vector<Actor*> out;
		for (Object* obj : Scene::GetInstance()->GetObjectsByTag(tag))
		{
			if (Actor* a = dynamic_cast<Actor*>(obj)) out.push_back(a);
		}
		return out;
	};
	engineTable["GetAllActors"] = [](sol::object) {
		std::vector<Actor*> out;
		for (Object* obj : Scene::GetInstance()->GetAllObjects())
		{
			if (Actor* a = dynamic_cast<Actor*>(obj)) out.push_back(a);
		}
		return out;
	};
	engineTable["DestroyActor"] = sol::overload(
		[](sol::object, Actor* actor) {
			if (actor) actor->Destroy();
		},
		[](sol::object, const std::string& name) {
			if (Object* obj = Scene::GetInstance()->FindObject(name)) obj->Destroy();
		}
	);
	engineTable["ClearScene"] = [](sol::object) {
		Log("Destroying all objects.");
		Scene::GetInstance()->ClearScene();
	};
	engineTable["LoadScene"] = [](sol::object, const std::string& sceneNameOrPath) {
		Scene::GetInstance()->QueueSceneLoad(sceneNameOrPath);
		return true;
	};
	engineTable["SaveScene"] = [](sol::object, const std::string& scenePath) {
		return Scene::GetInstance()->SaveSceneXML(scenePath);
	};
	engineTable["RunScript"] = [](sol::object, const std::string& scriptFile) {
		Framework* fw = Framework::GetInstance();
		std::string scriptPath = fw->ResolveContentPath(scriptFile);
		if (!Verify_Exists(scriptPath.c_str(), false))
		{
			scriptPath = fw->ResolveContentPath("scripts/" + scriptFile);
		}
		return LUAModule::GetInstance()->RunScript(scriptPath.c_str());
	};
	engineTable["GetWindowWidth"] = [](sol::object) {
		return Window::GetInstance()->GetWidth();
	};
	engineTable["GetWindowHeight"] = [](sol::object) {
		return Window::GetInstance()->GetHeight();
	};
	engineTable["SetResolution"] = [](sol::object, int windowWidth, int windowHeight) {
		Log("Switching Resolution to %d x %d.", windowWidth, windowHeight);
		Timer::GetInstance()->Pause();
		GUI::GetInstance()->GrabTextures();
		Window::GetInstance()->SetSize(windowWidth, windowHeight, XmlSettings::GetInstance()->GetFS());
		GUI::GetInstance()->RestoreTextures();
		GUI::GetInstance()->SetDisplaySize(windowWidth, windowHeight);
		Timer::GetInstance()->Unpause();
	};
	engineTable["IsFullscreen"] = [](sol::object) {
		return XmlSettings::GetInstance()->GetFS();
	};
	engineTable["SetFullscreen"] = [](sol::object, bool fullscreen) {
		Log(fullscreen ? "Switching to Fullscreen Mode." : "Switching to Windowed Mode.");
		Timer::GetInstance()->Pause();
		GUI::GetInstance()->GrabTextures();
		Window::GetInstance()->SetSize(XmlSettings::GetInstance()->GetWidth(), XmlSettings::GetInstance()->GetHeight(), fullscreen);
		GUI::GetInstance()->RestoreTextures();
		GUI::GetInstance()->SetDisplaySize(XmlSettings::GetInstance()->GetWidth(), XmlSettings::GetInstance()->GetHeight());
		Timer::GetInstance()->Unpause();
	};
	engineTable["GetCamera"] = [](sol::object) -> OrthographicCamera* {
		return Scene::GetInstance()->GetCamera(0);
	};
	engineTable["GetDefaultShader"] = [](sol::object) -> ShaderAsset* {
		return Renderer::GetInstance()->GetDefaultShader();
	};
	engineTable["Log"] = [](sol::object, const std::string& msg) {
		Log("%s", msg.c_str());
	};
	engineTable["Warning"] = [](sol::object, const std::string& msg) {
		Warning("%s", msg.c_str());
	};
	engineTable["Error"] = [](sol::object, const std::string& msg) {
		Error("%s", msg.c_str());
	};

	// Input table
	sol::table inputTable = m_LUAState.create_named_table("Input");
	inputTable["GetMousePosition"] = []() {
		return Input::GetInstance()->GetMousePosition();
	};
	inputTable["IsMouseButtonPressed"] = [](const sol::object& btn) {
		MouseButton mb = ParseMouseButton(btn);
		return mb != MOUSE_BUTTON_UNDEFINED && Input::GetInstance()->IsMouseButtonPressed(mb);
	};
	inputTable["IsMouseButtonHeld"] = [](const sol::object& btn) {
		MouseButton mb = ParseMouseButton(btn);
		return mb != MOUSE_BUTTON_UNDEFINED && Input::GetInstance()->IsMouseButtonHeld(mb);
	};
	inputTable["IsMouseButtonReleased"] = [](const sol::object& btn) {
		MouseButton mb = ParseMouseButton(btn);
		return mb != MOUSE_BUTTON_UNDEFINED && Input::GetInstance()->IsMouseButtonReleased(mb);
	};
	inputTable["IsKeyPressed"] = [](const sol::object& key) {
		SDL_Scancode sc = ParseScancode(key);
		return sc != SDL_SCANCODE_UNKNOWN && Input::GetInstance()->IsScancodePressed(sc);
	};
	inputTable["IsKeyHeld"] = [](const sol::object& key) {
		SDL_Scancode sc = ParseScancode(key);
		return sc != SDL_SCANCODE_UNKNOWN && Input::GetInstance()->IsScancodeHeld(sc);
	};
	inputTable["IsKeyReleased"] = [](const sol::object& key) {
		SDL_Scancode sc = ParseScancode(key);
		return sc != SDL_SCANCODE_UNKNOWN && Input::GetInstance()->IsScancodeReleased(sc);
	};

	// Timer table
	sol::table timerTable = m_LUAState.create_named_table("Timer");
	timerTable["GetDeltaTime"] = []() { return Timer::GetInstance()->GetDeltaTime(); };
	timerTable["GetTicks"] = []() { return Timer::GetInstance()->GetTicks(); };
	timerTable["IsPaused"] = []() { return Timer::GetInstance()->IsPaused(); };
	timerTable["Pause"] = []() { Timer::GetInstance()->Pause(); };
	timerTable["Unpause"] = []() { Timer::GetInstance()->Unpause(); };
}

bool LUAModule::RunScript(const char* scriptFile)
{
	std::string path(scriptFile);
	if (!Verify_Exists(path.c_str(), false))
	{
		Error("Lua script not found: %s", path.c_str());
		return false;
	}

	sol::load_result script = m_LUAState.load_file(path);
	if (!script.valid())
	{
		sol::error err = script;
		Error("Lua Load Error: %s", err.what());
		return false;
	}

	sol::protected_function_result result = script();
	if (!result.valid())
	{
		sol::error err = result;
		Error("Lua Runtime Error: %s", err.what());
		return false;
	}

	return true;
}