#include "glad/gl.h"
#include "graphics/Renderer.h"
#include "platform/Window.h"
#include "serialization/XmlSettings.h"
#include <memory>

using namespace DavinciEngine;

Window* Window::m_pWindow = nullptr;

Window::Window(const std::string& title, int width, int height, int bpp, bool fullscreen) :
	m_sTitle(title), m_iWidth(width), m_iHeight(height), m_iBpp(bpp), m_bFullscreen(fullscreen)
{}

Window::~Window()
{}

void Window::Destroy()
{
	if (!m_pWindow)
	{
		return;
	}

	if (m_pWindow->m_GLContext)
	{
		SDL_GL_DestroyContext(m_pWindow->m_GLContext);
		m_pWindow->m_GLContext = nullptr;
	}
	if (m_pWindow->m_pScreen)
	{
		SDL_DestroyWindow(m_pWindow->m_pScreen);
		m_pWindow->m_pScreen = nullptr;
	}

	delete m_pWindow;
	m_pWindow = nullptr;
	SDL_Quit();
}

Window* Window::NewWindow(const std::string& title, int width, int height, int bpp, bool fullscreen)
{
	if (!m_pWindow) {
		m_pWindow = new Window(title, width, height, bpp, fullscreen);

		if (!m_pWindow->SDLInit() || !m_pWindow->OGLInit()) {
			m_pWindow->Destroy();
			return nullptr;
		}
	}

	return m_pWindow;
}

Window* Window::GetInstance()
{
	if (!m_pWindow) {
		return nullptr;
	}
	return m_pWindow;
}

bool Window::SDLInit() {
	if (SDL_Init(SDL_INIT_VIDEO) == false)
	{
		Error("SDL could not be intialized! SDL Error: %s", SDL_GetError());
		return false;
	}

	// All values are "at least"!	
	SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 5);
	SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 5);
	SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 5);
	SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 5);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

	if (m_bFullscreen)
	{
		m_iFlags |= SDL_WINDOW_FULLSCREEN;
	}

	// Create the window
	m_pScreen = SDL_CreateWindow(m_sTitle.c_str(), m_iWidth, m_iHeight, m_iFlags);

	if (m_pScreen == nullptr)
	{
		Error("Window could not be created! SDL Error: %s", SDL_GetError());
		return false;
	}

	// Create the SDL OpenGL Context
	m_GLContext = SDL_GL_CreateContext(m_pScreen);

	if (m_GLContext == nullptr)
	{
		Error("OpenGL context could not be created! SDL Error: %s", SDL_GetError());
		return false;
	}

	// Activate Vsync - Will probably make this a menu setting later.
	if (SDL_GL_SetSwapInterval(1) == false)
	{
		Warning("Unable to set VSync! SDL Error: %s\n", SDL_GetError());
	}

	// Enable the mouse cursor
	SDL_ShowCursor();

	return true;
}

bool Window::OGLInit()
{
	// Initialize GLAD
	if (!gladLoadGL((GLADloadfunc)SDL_GL_GetProcAddress))
	{
		Error("Failed to initialize GLAD");
		return false;
	}

	// Set the resolution scale for the current window
	SetWindowScale(glm::vec2(1.0f, 1.0f));

	// Set the window center coordinates for the current window
	SetWindowCenter(glm::vec2(static_cast<float>(m_iWidth) / 2.0f, static_cast<float>(m_iHeight) / 2.0f));

	return true;
}

void Window::SetWindowCenter(const glm::vec2 center)
{
	m_vec2WindowCenter = center;
}

void Window::SetWindowScale(const glm::vec2 scale)
{
	m_vec2ResolutionScale = scale;
}

void Window::SetSize(int width, int height, bool fullscreen)
{
	if (width <= 0 || height <= 0)
	{
		Warning("Window::SetSize ignored invalid dimensions (%dx%d).", width, height);
		return;
	}

	m_iHeight = height;
	m_iWidth = width;
	m_bFullscreen = fullscreen;

	if (m_pScreen)
	{
		if (!SDL_SetWindowFullscreen(m_pScreen, m_bFullscreen))
		{
			Warning("Failed to change fullscreen mode: %s", SDL_GetError());
		}
		if (!SDL_SetWindowSize(m_pScreen, m_iWidth, m_iHeight))
		{
			Warning("Failed to resize window: %s", SDL_GetError());
		}
		SDL_SetWindowPosition(m_pScreen, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

		if (m_bFullscreen)
		{
			m_iFlags |= SDL_WINDOW_FULLSCREEN;
		}
		else
		{
			m_iFlags &= ~SDL_WINDOW_FULLSCREEN;
		}
	}

	if (Renderer* renderer = Renderer::GetInstance())
	{
		renderer->SetViewport(m_iWidth, m_iHeight);
	}

	SetWindowCenter(glm::vec2(static_cast<float>(m_iWidth) * 0.5f, static_cast<float>(m_iHeight) * 0.5f));

	XmlSettings::GetInstance()->SetWidth(m_iWidth);
	XmlSettings::GetInstance()->SetHeight(m_iHeight);
	XmlSettings::GetInstance()->SetBPP(m_iBpp);
	XmlSettings::GetInstance()->SetFullscreen(m_bFullscreen);
	XmlSettings::GetInstance()->SaveSettings();
}