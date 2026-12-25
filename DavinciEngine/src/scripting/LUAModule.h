#ifndef LUAMODULE_H
#define LUAMODULE_H

#include "platform/LowLevelSystem.h"
#include <lua.hpp>
#include <sol/sol.hpp>
#include <string>

namespace DavinciEngine{

	////////////////////////////////////////////////////////////////////////////////////////////////////
	/// <summary> Singleton LUA state class. </summary>
	////////////////////////////////////////////////////////////////////////////////////////////////////
	class LUAModule{
	public:
		static LUAModule *GetInstance();
		void Destroy();

		sol::state& GetLuaState();

		bool RunScript(const char* scriptFile);

		bool ExecuteInEnvironment(const std::string& resolvedScriptPath, sol::environment& env);

		template <typename... Args>
		bool CallHook(sol::environment& env, const char* hookName, Args&&... args)
		{
			if (!env.valid())
			{
				return false;
			}

			sol::object obj = env[hookName];
			if (!obj.valid() || obj.get_type() != sol::type::function)
			{
				return false;
			}

			sol::protected_function fn = obj.as<sol::protected_function>();
			sol::protected_function_result result = fn(std::forward<Args>(args)...);
			if (!result.valid())
			{
				sol::error err = result;
				Error("Lua Hook '%s' Error: %s", hookName, err.what());
				return false;
			}
			return true;
		}

		bool HasHook(const sol::environment& env, const char* hookName) const;

	private:
		LUAModule();
		~LUAModule();

		void BindEngine();

		static LUAModule* m_pLUAModule;
		sol::state m_LUAState;
	};
}
#endif
