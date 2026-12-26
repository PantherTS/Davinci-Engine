#include "Game.h"

using namespace DavinciEngine;

Game* Game::m_WitchDoctor = nullptr;

Game* Game::GetInstance(void)
{
    if (!m_WitchDoctor) {
        m_WitchDoctor = new Game();
    }
    return m_WitchDoctor;
}

void Game::Run()
{
    // Hand control completely to Lua (boot.lua loads main_menu scene, which transitions to gameplay).
    if (dengine()->RunScript("boot.lua")) {
        dengine()->Engine_Run();
    }

    delete m_WitchDoctor;
    m_WitchDoctor = nullptr;
}
