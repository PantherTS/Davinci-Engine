#include "core/Framework.h"
#include "core/ModeManager.h"
#include "core/Timer.h"
#include "platform/Window.h"
#include <filesystem>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace DavinciEngine;

Framework* Framework::m_pFramework;

Framework::Framework()
{
	//m_pCommandConsole = NULL;
}

Framework::~Framework()
{
	//if(m_pCommandConsole){
	//	m_pCommandConsole->Destroy();
	//}
}

Framework* Framework::GetInstance() {
	if (!m_pFramework) {
		m_pFramework = new Framework();
	}
	return m_pFramework;
}

void Framework::Destroy() {
	if (m_pFramework) {
		delete m_pFramework;
		m_pFramework = nullptr;
	}
}

std::string Framework::GetDefaultContentPath() noexcept
{
#ifdef _WIN32
	char buffer[MAX_PATH];
	GetModuleFileNameA(NULL, buffer, MAX_PATH);

	return (std::filesystem::path(buffer).parent_path() / "./").string();
#else
	return "./";
#endif
}

std::string Framework::ResolveContentPath(const std::string& relativePath) const noexcept
{
	if (relativePath.empty())
	{
		return "";
	}

	std::filesystem::path p(relativePath);
	if (p.is_absolute())
	{
		return p.string();
	}

	return (std::filesystem::path(const_cast<Framework*>(this)->GetDefaultContentPath()) / p).lexically_normal().string();
}

void Framework::Update() {

	//if(!m_pCommandConsole){
	//	m_pCommandConsole = cCommandConsole::GetInstance();
	//}

	SDL_Event event;
	while (SDL_PollEvent(&event))
	{
		switch (event.type)
		{
		case SDL_EVENT_WINDOW_FOCUS_GAINED: {
			// We've regained focus of the game window so we unpause the engine.
			Timer::GetInstance()->Unpause();
			break;
		}
		case SDL_EVENT_WINDOW_FOCUS_LOST: {
			// We've lost focus of the game window so we pause the engine.
			Timer::GetInstance()->Pause();
			break;
		}
		case SDL_EVENT_QUIT: {
			// User has clicked close on the game window. Shutdown gracefully.
			ModeManager::GetInstance()->SetMode(0);
			break;
		}
		case SDL_EVENT_KEY_DOWN: {
			if (event.key.key == 96)
			{
				// Command console toggle key has been pressed. Toggle the command console.
			}
			break;
		}
		case SDL_EVENT_KEY_UP: {
			break;
		}
		}
	}

	float x = 0;
	float y = 0;

	Uint32 uiMouseState = SDL_GetMouseState(&x, &y);
	m_v2dMousePosition.x = x;
	m_v2dMousePosition.y = y;

	m_bMouseButtons[MOUSE_BUTTON_LEFT] = (uiMouseState & SDL_BUTTON_MASK(SDL_BUTTON_LEFT)) != 0;
	m_bMouseButtons[MOUSE_BUTTON_MIDDLE] = (uiMouseState & SDL_BUTTON_MASK(SDL_BUTTON_MIDDLE)) != 0;
	m_bMouseButtons[MOUSE_BUTTON_RIGHT] = (uiMouseState & SDL_BUTTON_MASK(SDL_BUTTON_RIGHT)) != 0;

	int numKeys = 0;
	const bool* keyState = SDL_GetKeyboardState(&numKeys);
	if (keyState != nullptr)
	{
		const int copyCount = (numKeys < KEY_MAX) ? numKeys : KEY_MAX;
		memcpy(m_bKeys, keyState, static_cast<size_t>(copyCount));
	}
}