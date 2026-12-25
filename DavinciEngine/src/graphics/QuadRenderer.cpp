#include "assets/AssetManager.h"
#include "assets/ShaderAsset.h"
#include "core/Timer.h"
#include "graphics/QuadRenderer.h"
#include "platform/LowLevelSystem.h"
#include <glad/gl.h>

namespace DavinciEngine
{
	unsigned int s_VAO = 0;
	unsigned int s_VBO = 0;
	unsigned int s_EBO = 0;
	ShaderAsset* s_defaultShader = nullptr;
	bool s_warnedMissingShader = false;

	static void ApplyBlendMode(Graphic::BlendType blend)
	{
		switch (blend)
		{
		case Graphic::BLEND_NONE:
			glDisable(GL_BLEND);
			break;
		case Graphic::BLEND_ALPHA:
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			break;
		case Graphic::BLEND_ADDITIVE:
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE);
			break;
		case Graphic::BLEND_MULTIPLY:
			glEnable(GL_BLEND);
			glBlendFunc(GL_DST_COLOR, GL_ZERO);
			break;
		default:
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			break;
		}
	}

	void QuadRenderer::Init()
	{
		s_defaultShader = AssetManager::GetInstance()->RequestShader(
			"assets/shaders/textured_quad.vert",
			"assets/shaders/textured_quad.frag"
		);
		s_warnedMissingShader = false;

		if (!s_defaultShader || !s_defaultShader->IsValid())
		{
			Error("QuadRenderer failed to load default shader (textured_quad).");
		}

		float vertices[] = {
			// pos        // uv
			-0.5f, -0.5f,  0.0f, 0.0f,
			 0.5f, -0.5f,  1.0f, 0.0f,
			 0.5f,  0.5f,  1.0f, 1.0f,
			-0.5f,  0.5f,  0.0f, 1.0f
		};

		unsigned int indices[] = {
			0, 1, 2,
			2, 3, 0
		};

		glGenVertexArrays(1, &s_VAO);
		glGenBuffers(1, &s_VBO);
		glGenBuffers(1, &s_EBO);

		glBindVertexArray(s_VAO);

		glBindBuffer(GL_ARRAY_BUFFER, s_VBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, s_EBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(0);

		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
		glEnableVertexAttribArray(1);

		glBindVertexArray(0);
	}

	void QuadRenderer::Shutdown()
	{
		if (s_VAO != 0)
		{
			glDeleteVertexArrays(1, &s_VAO);
			s_VAO = 0;
		}
		if (s_VBO != 0)
		{
			glDeleteBuffers(1, &s_VBO);
			s_VBO = 0;
		}
		if (s_EBO != 0)
		{
			glDeleteBuffers(1, &s_EBO);
			s_EBO = 0;
		}
		if (s_defaultShader != nullptr)
		{
			s_defaultShader->RemoveReference();
			s_defaultShader = nullptr;
		}
	}

	ShaderAsset* QuadRenderer::GetDefaultShader()
	{
		return s_defaultShader;
	}

	void QuadRenderer::DrawQuad(
		const glm::mat4& vp,
		const glm::mat4& model,
		unsigned int texture,
		const glm::vec2& uvOffset,
		const glm::vec2& uvScale,
		ShaderAsset* shader,
		Graphic::BlendType blend)
	{
		ShaderAsset* activeShader = (shader != nullptr && shader->IsValid()) ? shader : s_defaultShader;
		if (activeShader == nullptr || !activeShader->IsValid())
		{
			if (!s_warnedMissingShader)
			{
				Error("QuadRenderer::DrawQuad called with no valid shader!");
				s_warnedMissingShader = true;
			}
			return;
		}

		ApplyBlendMode(blend);

		activeShader->Bind();
		activeShader->SetMat4("u_VP", vp);
		activeShader->SetMat4("u_Model", model);
		activeShader->SetVec2("u_UVOffset", uvOffset);
		activeShader->SetVec2("u_UVScale", uvScale);
		activeShader->SetFloat("u_Time", static_cast<float>(Timer::GetInstance()->GetTicks()) * 0.001f);
		activeShader->SetInt("uTexture", 0);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, texture);

		glBindVertexArray(s_VAO);
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
	}
}