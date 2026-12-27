#include "scene/Scene.h"
#include "serialization/XMLFileNode.h"
#include "ui/Button.h"

using namespace DavinciEngine;

Button::Button() : UIControl()
{}

Button::~Button()
{}

void Button::Update()
{
	if (!m_bIsEnabled)
		return;

	InputChecks();
}

void Button::InputChecks()
{
	UIControl::InputChecks();

	if (m_bIsHovered && m_pInput && m_pInput->IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		if (m_onClick)
		{
			m_onClick();
		}
		else if (auto it = m_mapInputs.find("OnClick"); it != m_mapInputs.end())
		{
			// Dispatch to Scene Lua script hook or engine action
			//Scene::GetInstance()->TriggerUIAction(it->second);
		}
	}
}

void Button::Render(const glm::mat4& projection)
{
	if (!m_bIsEnabled)
		return;

	UIControl::Render(projection);
}

void Button::Load(FileNode* fileNode)
{
	UIControl::Load(fileNode);

	if (auto* xmlNode = dynamic_cast<XMLFileNode*>(fileNode))
	{
		if (tinyxml2::XMLElement* clickEl = xmlNode->element->FirstChildElement("OnClick"))
		{
			XMLFileNode clickNode(clickEl);
			std::string action;
			clickNode.Read("action", action);
			if (!action.empty())
			{
				m_mapInputs["OnClick"] = action;
			}
		}
	}
}