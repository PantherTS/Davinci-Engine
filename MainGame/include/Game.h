#ifndef WITCHDOCTOR_H
#define WITCHDOCTOR_H

#define dengine Davinci::Engine_GetInstance

#include "DavinciImports.h"

class Game
{
public:
	static Game *GetInstance();
	void Run();
private:
	Game(void){};
	~Game(void){};
	static Game *m_WitchDoctor;
};
#endif