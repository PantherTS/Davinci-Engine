#include "Game.h"

using namespace DavinciEngine;

Game* Game::m_WitchDoctor = nullptr;

Game* Game::GetInstance(void)
{
    if (!m_WitchDoctor) {
        m_WitchDoctor = new Game();
        m_WitchDoctor->m_menuLoaded = false;
    }
    return m_WitchDoctor;
}

void Game::Run()
{
    // Main Game Loop
    while (dengine()->GetGameMode() != 0) {
        if (dengine()->GetGameMode() == 1) {
            if (LoadMainMenu()) {
                dengine()->Engine_Update();
            }
            else {
                dengine()->SetGameMode(0);
            }
        }
        else if (dengine()->GetGameMode() == 2) {
            dengine()->Engine_Update();
        }
    }
    delete m_WitchDoctor;
    m_WitchDoctor = nullptr;
}

bool Game::LoadMainMenu()
{
    if (m_menuLoaded) {
        return true;
    }

    if (!dengine()->LoadScene("main_menu")) {
        dengine()->Engine_Log("Main Menu Scene Failed to Load!");
        m_menuLoaded = false;
        return false;
    }

    dengine()->Engine_Log("Main Menu Scene Loaded Successfully.");
    m_menuLoaded = true;
    return true;
}
