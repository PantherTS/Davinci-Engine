#include "assets/AssetManager.h"
#include "assets/ShaderAsset.h"
#include "graphics/Graphic.h"
#include "platform/LowLevelSystem.h"

namespace DavinciEngine
{
	Graphic::~Graphic()
	{
		if (m_pShader != nullptr)
		{
			m_pShader->RemoveReference();
			m_pShader = nullptr;
		}
	}

	void Graphic::SetShader(ShaderAsset* shader)
	{
		if (m_pShader == shader)
		{
			return;
		}

		if (shader != nullptr)
		{
			shader->AddReference();
		}

		if (m_pShader != nullptr)
		{
			m_pShader->RemoveReference();
		}

		m_pShader = shader;
	}

	void Graphic::SetShader(const std::string& vertexPath, const std::string& fragmentPath)
	{
		ShaderAsset* shader = AssetManager::GetInstance()->RequestShader(vertexPath, fragmentPath);
		if (shader == nullptr)
		{
			Warning("Graphic::SetShader failed to load shader (%s, %s); keeping previous shader.", vertexPath.c_str(), fragmentPath.c_str());
			return;
		}

		if (m_pShader != nullptr)
		{
			m_pShader->RemoveReference();
		}

		m_pShader = shader;
	}
}

