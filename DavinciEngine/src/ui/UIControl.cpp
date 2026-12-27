#include "graphics/Graphic.h"
#include "graphics/Renderer.h"
#include "platform/LowLevelSystem.h"
#include "serialization/XMLFileNode.h"
#include "ui/GUI.h"
#include "ui/UIControl.h"
#include <glm/gtc/matrix_transform.hpp>

using namespace DavinciEngine;

UIControl::UIControl() : Transform()
{}

UIControl::~UIControl()
{
	if (m_pGraphic != nullptr)
	{
		delete m_pGraphic;
		m_pGraphic = nullptr;
	}
}

void DavinciEngine::UIControl::SetName(const std::string& name)
{
	if (!GUI::GetInstance()->GetControl(name))
	{
		m_sName = name;
	}
	else
	{
		Warning("UIControl::SetName: Name '%s' is already in use. Name not set.", name.c_str());
	}
}

glm::vec2 UIControl::GetEffectiveSize() const
{
	if (m_pGraphic)
		return m_pGraphic->GetSize() * scale;

	return m_size * scale;
}

bool UIControl::ContainsPoint(const glm::vec2& point) const
{
	glm::vec2 effectiveSize = GetEffectiveSize();

	// Uses inherited Transform::position (Top-Left origin)
	return point.x >= position.x && point.x <= (position.x + effectiveSize.x) &&
		point.y >= position.y && point.y <= (position.y + effectiveSize.y);
}

void UIControl::Render(const glm::mat4& projection)
{
	if (!m_bIsEnabled || !m_pGraphic)
		return;

	glm::vec2 effectiveSize = GetEffectiveSize();

	// 1. Move to center of the UI element (since DrawQuad renders a centered unit quad)
	glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(position + (effectiveSize * 0.5f), 0.0f));

	// 2. Apply inherited Transform::rotation around the center
	if (rotation != 0.0f)
		model = glm::rotate(model, glm::radians(rotation), glm::vec3(0.0f, 0.0f, 1.0f));

	// 3. Scale unit quad to pixel dimensions
	model = glm::scale(model, glm::vec3(effectiveSize, 1.0f));

	m_pGraphic->Render(projection, model);
}

void UIControl::InputChecks()
{
	if (!m_bIsEnabled || m_pInput == nullptr)
	{
		m_bIsHovered = false;
		return;
	}

	glm::vec2 mousePos = m_pInput->GetMousePosition();
	m_bIsHovered = ContainsPoint(mousePos);
}

void UIControl::SetGraphic(Graphic* graphic) 
{ 
	if (m_pGraphic != nullptr)
	{
		delete m_pGraphic;
		m_pGraphic = nullptr;
	}
	m_pGraphic = graphic;
}

void UIControl::SetInput(Input* input)
{ 
	if (m_pInput != nullptr)
	{
		delete m_pInput;
		m_pInput = nullptr;
	}
	m_pInput = input;
}

void UIControl::Save(FileNode* fileNode)
{
	Transform::Save(fileNode);
	if (fileNode)
	{
		fileNode->Write("name", m_sName);
		fileNode->Write("enabled", m_bIsEnabled);
	}
}

void UIControl::Load(FileNode* fileNode)
{
	if (!fileNode)
		return;

	Transform::Load(fileNode);

	std::string name;
	fileNode->Read("name", name);
	if (!name.empty())
		SetName(name);

	fileNode->Read("size", m_size);
	fileNode->Read("enabled", m_bIsEnabled);

	if (auto* xmlNode = dynamic_cast<XMLFileNode*>(fileNode))
	{
		if (tinyxml2::XMLElement* graphicEl = xmlNode->element->FirstChildElement("Graphic"))
		{
			XMLFileNode graphicNode(graphicEl);
			// Load m_pGraphic here using Graphic / AssetManager API
		}
	}
}