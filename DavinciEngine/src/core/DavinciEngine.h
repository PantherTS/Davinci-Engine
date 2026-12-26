#ifndef DAVINCI_H
#define DAVINCI_H

#pragma once
#include "core/DavinciAPI.h"

namespace DavinciEngine{

	////////////////////////////////////////////////////////////////////////////////////////////////////
	/// <summary> Minimal host facade for DavinciEngine. All gameplay, scene, input, shader,
	///           and window APIs are exposed to Lua via LUAModule. </summary>
	////////////////////////////////////////////////////////////////////////////////////////////////////
	class DAVINCI_API Davinci
	{
	private:
		Davinci();
		~Davinci();

		static Davinci *m_pDavinci;

	public:
		static Davinci *Engine_GetInstance(void);
		bool Engine_Init();
		void Engine_Run();
		bool RunScript(const char *scriptFile);
		void Engine_Destroy(void);
	};
}
#endif
