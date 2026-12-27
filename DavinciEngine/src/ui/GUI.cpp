#include "core/ModeManager.h"
#include "platform/LowLevelSystem.h"
#include "platform/Window.h"
#include "scripting/LUAModule.h"
#include "serialization/TXMLWrapper.h"
#include "serialization/XMLFileNode.h"
#include "tinyxml2.h"
#include "ui/Button.h"
#include "ui/CommandConsole.h"
#include "ui/GUI.h"

using namespace DavinciEngine;

GUI *GUI::m_GUI = nullptr;

GUI *GUI::GetInstance ( void )
{
	if ( !m_GUI ) {
		m_GUI = new GUI();
	}
	return m_GUI;
}

void GUI::Destroy()
{
	if(m_GUI){
		delete m_GUI;
		m_GUI = nullptr;
	}
}

void GUI::Load(tinyxml2::XMLElement* xmlGUI)
{
	if (!xmlGUI)
		return;

	for (tinyxml2::XMLElement* el = xmlGUI->FirstChildElement(); el != nullptr; el = el->NextSiblingElement())
	{
		std::string tag = el->Name();
		UIControl* control = nullptr;

		if (tag == "Button")
		{
			control = new Button();
		}
		// Future controls: else if (tag == "Label") { control = new Label(); }

		if (control)
		{
			XMLFileNode node(el);
			control->SetInput(m_pInput);
			control->Load(&node);
			AddControl(control->GetName(), control);
		}
	}
}

GUI::GUI() : m_pInput( nullptr )
{
	// Retrieve a pointer to the Input class
	this->m_pInput = Input::GetInstance();

	//temp = new Button();
}

DavinciEngine::GUI::~GUI()
{
	Clear();
}

void GUI::AddControl(const std::string& name, UIControl* control)
{
	if (!control)
		return;

	// If replacing an existing control with the same name, delete the old one first
	auto it = m_controlMap.find(name);
	if (it != m_controlMap.end())
	{
		if (m_bIsUpdating)
		{
			m_controlsToRemove.push_back(name);
		}
		else
		{
			delete it->second;
			m_controlMap.erase(it);
		}
	}

	m_controlMap[name] = control;
}

void GUI::RemoveControl(const std::string& name)
{
	if (m_bIsUpdating)
	{
		m_controlsToRemove.push_back(name);
		return;
	}

	auto it = m_controlMap.find(name);
	if (it != m_controlMap.end())
	{
		delete it->second;
		m_controlMap.erase(it);
	}
}

UIControl* GUI::GetControl(const std::string& name)
{
	auto it = m_controlMap.find(name);
	if (it != m_controlMap.end()) {
		return it->second;
	}
	return nullptr;
}

// GUI Input Functions for SDL
void GUI::OnExit()
{
	ModeManager::GetInstance()->SetMode(0);
}

// Render the GUI
void GUI::Render(void)
{
	Window* window = Window::GetInstance();
	if (!window)
		return;

	glm::mat4 projection = glm::ortho(
		0.0f,
		static_cast<float>(window->GetWidth()),
		static_cast<float>(window->GetHeight()),
		0.0f,
		-1.0f,
		1.0f
	);

	for (auto& [name, control] : m_controlMap)
	{
		if (control && control->IsEnabled())
		{
			control->Render(projection);
		}
	}
}

void GUI::Update(void)
{
	m_bIsUpdating = true;

	for (auto& [name, control] : m_controlMap)
	{
		// Skip controls already queued for removal this frame
		if (std::find(m_controlsToRemove.begin(), m_controlsToRemove.end(), name) != m_controlsToRemove.end())
			continue;

		if (control && control->IsEnabled())
		{
			control->Update();
		}

		// Stop iterating immediately if Clear() was requested (e.g., scene transition)
		if (m_bPendingClear)
			break;
	}

	m_bIsUpdating = false;
	ResolveControlChanges();
}

void GUI::ResolveControlChanges()
{
	if (m_bPendingClear)
	{
		m_bPendingClear = false;
		m_controlsToRemove.clear();

		for (auto& [name, control] : m_controlMap)
		{
			delete control;
		}
		m_controlMap.clear();
		return;
	}

	for (const std::string& name : m_controlsToRemove)
	{
		auto it = m_controlMap.find(name);
		if (it != m_controlMap.end())
		{
			delete it->second;
			m_controlMap.erase(it);
		}
	}
	m_controlsToRemove.clear();
}

void GUI::Clear(void)
{
	if (m_bIsUpdating)
	{
		m_bPendingClear = true;
		return;
	}

	for (auto& [name, control] : m_controlMap)
	{
		delete control;
	}
	m_controlMap.clear();
	m_controlsToRemove.clear();
}

void GUI::GrabTextures( void )
{
	//renderer->grabTextures();
}

void GUI::RestoreTextures( void )
{
	//renderer->restoreTextures();
}

void GUI::SetDisplaySize( int width, int height )
{
	//renderer->setDisplaySize(Sizef(static_cast<float>(width), static_cast<float>(height)));
}