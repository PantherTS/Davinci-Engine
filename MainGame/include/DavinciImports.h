#ifndef DAVINCI_H
#define DAVINCI_H

namespace DavinciEngine{

	class __declspec(dllimport) Davinci
	{
	public:
		static Davinci *Engine_GetInstance(void);
		bool Engine_Init();
		void Engine_Run();
		bool RunScript(const char *scriptFile);
		void Engine_Destroy(void);
	};
}
#endif