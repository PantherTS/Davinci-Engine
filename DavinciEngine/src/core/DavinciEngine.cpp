#include "assets/AssetManager.h"
#include "core/DavinciEngine.h"
#include "core/Framework.h"
#include "core/ModeManager.h"
#include "core/Timer.h"
#include "graphics/Renderer.h"
#include "platform/Input.h"
#include "platform/LowLevelSystem.h"
#include "platform/Window.h"
#include "scene/Scene.h"
#include "scripting/LUAModule.h"
#include "serialization/XmlSettings.h"
#include "ui/GUI.h"
#include <string>

using namespace DavinciEngine;

Davinci *Davinci::m_pDavinci = nullptr;
Scene *m_pScene = nullptr;
GUI *m_pGUI = nullptr;
Input *m_pInput = nullptr;
ModeManager *m_pModeManager = nullptr;
XmlSettings *m_pXMLSettings = nullptr;
Timer *m_pTimer = nullptr;
Window *m_pWindow = nullptr;
Renderer *m_pRenderer = nullptr;
Framework *m_pFramework = nullptr;
AssetManager *m_pAssetManager = nullptr;
LUAModule *m_pLUAModule = nullptr;

Davinci::Davinci()
{
}

Davinci::~Davinci()
{
}

Davinci *Davinci::Engine_GetInstance(void)
{
	if (!m_pDavinci) {
		m_pDavinci = new Davinci();
	}
	return m_pDavinci;
}

bool Davinci::Engine_Init()
{
	Log("Engine Starting Up...");
	m_pFramework = Framework::GetInstance();
	m_pAssetManager = AssetManager::GetInstance();
	m_pModeManager = ModeManager::GetInstance();
	m_pXMLSettings = XmlSettings::GetInstance();
	m_pTimer = Timer::GetInstance();
	m_pXMLSettings->LoadSettings();

	m_pWindow = Window::NewWindow(
		m_pXMLSettings->GetTitle(),
		m_pXMLSettings->GetWidth(),
		m_pXMLSettings->GetHeight(),
		m_pXMLSettings->GetBPP(),
		m_pXMLSettings->GetFS());
	if (m_pWindow == nullptr)
	{
		return false;
	}

	m_pRenderer = Renderer::GetInstance();
	if (!m_pRenderer->Init(m_pWindow))
	{
		return false;
	}

	m_pLUAModule = LUAModule::GetInstance();
	m_pInput = Input::GetInstance();
	m_pGUI = GUI::GetInstance();
	m_pScene = Scene::GetInstance();

	Log("Engine Initialized Successfully.");
	return true;
}

void Davinci::Engine_Run()
{
	if (!m_pModeManager)
	{
		Error("Engine_Run called before Engine_Init!");
		return;
	}

	while (m_pModeManager->GetMode() != 0)
	{
		m_pFramework->Update();
		m_pTimer->Update();
		m_pInput->Update();
		m_pScene->Update();

		m_pRenderer->BeginFrame();
		m_pScene->Render();
		m_pGUI->GUI_Render();
		m_pRenderer->EndFrame();

		m_pTimer->SetPreviousTicks();
	}
}

bool Davinci::RunScript(const char *scriptFile)
{
	if (!scriptFile || scriptFile[0] == '\0')
	{
		Error("RunScript called with empty scriptFile.");
		return false;
	}

	if (!m_pLUAModule)
	{
		Error("RunScript called before Engine_Init!");
		return false;
	}

	Framework* fw = Framework::GetInstance();
	std::string scriptPath = fw->ResolveContentPath(scriptFile);
	if (!Verify_Exists(scriptPath.c_str(), false))
	{
		scriptPath = fw->ResolveContentPath(std::string("scripts/") + scriptFile);
	}

	if (Verify_Exists(scriptPath.c_str(), false))
	{
		return m_pLUAModule->RunScript(scriptPath.c_str());
	}

	Error("LUA Script not found! Missing File: %s", scriptPath.c_str());
	return false;
}

void Davinci::Engine_Destroy(void)
{
	Log("Engine Shutting Down...");
	if (m_pScene) m_pScene->Destroy();
	if (m_pInput) m_pInput->Destroy();
	if (m_pGUI) m_pGUI->Destroy();
	if (m_pRenderer) m_pRenderer->Destroy();
	if (m_pLUAModule) m_pLUAModule->Destroy();
	if (m_pModeManager) m_pModeManager->Destroy();
	if (m_pXMLSettings) m_pXMLSettings->Destroy();
	//m_pTimer->Destroy();
	if (m_pAssetManager) m_pAssetManager->Destroy();
	Log("Engine Resources Have Been Unloaded Successfully. Goodbye!");
	if (m_pFramework) m_pFramework->Destroy();
	if (m_pWindow) m_pWindow->Destroy();
	delete m_pDavinci;

	m_pScene = nullptr;
	m_pInput = nullptr;
	m_pGUI = nullptr;
	m_pLUAModule = nullptr;
	m_pModeManager = nullptr;
	m_pXMLSettings = nullptr;
	m_pTimer = nullptr;
	m_pAssetManager = nullptr;
	m_pFramework = nullptr;
	m_pWindow = nullptr;
	m_pRenderer = nullptr;
	m_pDavinci = nullptr;
}