#include "assets/AssetManager.h"
#include "assets/ShaderAsset.h"
#include "core/Timer.h"
#include "graphics/Renderer.h"
#include "platform/LowLevelSystem.h"
#include "platform/Window.h"
#include <glad/gl.h>
#include <SDL3/SDL.h>

using namespace DavinciEngine;

Renderer* Renderer::m_pRenderer = nullptr;

Renderer* Renderer::GetInstance()
{
	if (!m_pRenderer)
	{
		m_pRenderer = new Renderer();
	}
	return m_pRenderer;
}

bool Renderer::Init(Window* window)
{
	if (m_bInitialized)
	{
		return true;
	}

	if (!window || !window->m_pScreen || !window->m_GLContext)
	{
		Error("Renderer::Init called with invalid Window or OpenGL context.");
		return false;
	}

	m_pWindow = window;
	m_bWarnedMissingShader = false;

	// Default 2D OpenGL rendering state
	SetViewport(m_pWindow->GetWidth(), m_pWindow->GetHeight());
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	// OrthographicCamera uses Y-down projection which flips winding order; keep culling off for 2D quads.
	glDisable(GL_CULL_FACE);
	glDisable(GL_DEPTH_TEST);
	SetClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	m_pDefaultShader = AssetManager::GetInstance()->RequestShader(
		"assets/shaders/textured_quad.vert",
		"assets/shaders/textured_quad.frag");

	if (!m_pDefaultShader || !m_pDefaultShader->IsValid())
	{
		Error("Renderer failed to load default shader (textured_quad).");
	}

	const float vertices[] = {
		// pos        // uv
		-0.5f, -0.5f,  0.0f, 0.0f,
		 0.5f, -0.5f,  1.0f, 0.0f,
		 0.5f,  0.5f,  1.0f, 1.0f,
		-0.5f,  0.5f,  0.0f, 1.0f
	};

	const unsigned int indices[] = {
		0, 1, 2,
		2, 3, 0
	};

	glGenVertexArrays(1, &m_quadVAO);
	glGenBuffers(1, &m_quadVBO);
	glGenBuffers(1, &m_quadEBO);

	glBindVertexArray(m_quadVAO);

	glBindBuffer(GL_ARRAY_BUFFER, m_quadVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_quadEBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
	glEnableVertexAttribArray(1);

	glBindVertexArray(0);

	ResetStateCache();
	m_bInitialized = true;
	Log("Renderer initialized successfully.");
	return true;
}

void Renderer::Shutdown()
{
	if (m_quadVAO != 0)
	{
		glDeleteVertexArrays(1, &m_quadVAO);
		m_quadVAO = 0;
	}
	if (m_quadVBO != 0)
	{
		glDeleteBuffers(1, &m_quadVBO);
		m_quadVBO = 0;
	}
	if (m_quadEBO != 0)
	{
		glDeleteBuffers(1, &m_quadEBO);
		m_quadEBO = 0;
	}
	if (m_pDefaultShader != nullptr)
	{
		m_pDefaultShader->RemoveReference();
		m_pDefaultShader = nullptr;
	}

	ResetStateCache();
	m_pWindow = nullptr;
	m_bInitialized = false;
	m_bWarnedMissingShader = false;
}

void Renderer::Destroy()
{
	if (m_pRenderer)
	{
		m_pRenderer->Shutdown();
		delete m_pRenderer;
		m_pRenderer = nullptr;
	}
}

void Renderer::ResetStateCache()
{
	m_boundProgram = 0;
	m_boundTexture = 0;
	m_boundVAO = 0;
	m_boundBlend = -1;
}

void Renderer::BeginFrame()
{
	if (!m_bInitialized)
	{
		return;
	}

	m_fFrameTime = static_cast<float>(Timer::GetInstance()->GetTicks()) * 0.001f;
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	ResetStateCache();
}

void Renderer::EndFrame()
{
	if (!m_bInitialized || !m_pWindow || !m_pWindow->m_pScreen)
	{
		return;
	}

	SDL_GL_SwapWindow(m_pWindow->m_pScreen);
}

void Renderer::SetViewport(int width, int height)
{
	if (width <= 0 || height <= 0)
	{
		return;
	}
	glViewport(0, 0, width, height);
}

void Renderer::SetClearColor(float r, float g, float b, float a)
{
	glClearColor(r, g, b, a);
}

void Renderer::ApplyBlendMode(Graphic::BlendType blend)
{
	if (m_boundBlend == static_cast<int>(blend))
	{
		return;
	}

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

	m_boundBlend = static_cast<int>(blend);
}

void Renderer::DrawQuad(
	const glm::mat4& vp,
	const glm::mat4& model,
	unsigned int texture,
	const glm::vec2& uvOffset,
	const glm::vec2& uvScale,
	ShaderAsset* shader,
	Graphic::BlendType blend)
{
	if (!m_bInitialized)
	{
		return;
	}

	ShaderAsset* activeShader = (shader != nullptr && shader->IsValid()) ? shader : m_pDefaultShader;
	if (activeShader == nullptr || !activeShader->IsValid())
	{
		if (!m_bWarnedMissingShader)
		{
			Error("Renderer::DrawQuad called with no valid shader!");
			m_bWarnedMissingShader = true;
		}
		return;
	}

	ApplyBlendMode(blend);

	const unsigned int program = activeShader->GetProgram();
	if (program != m_boundProgram)
	{
		activeShader->Bind();
		activeShader->SetInt("uTexture", 0);
		activeShader->SetFloat("u_Time", m_fFrameTime);
		m_boundProgram = program;
	}

	activeShader->SetMat4("u_VP", vp);
	activeShader->SetMat4("u_Model", model);
	activeShader->SetVec2("u_UVOffset", uvOffset);
	activeShader->SetVec2("u_UVScale", uvScale);

	if (texture != m_boundTexture)
	{
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, texture);
		m_boundTexture = texture;
	}

	if (m_quadVAO != m_boundVAO)
	{
		glBindVertexArray(m_quadVAO);
		m_boundVAO = m_quadVAO;
	}

	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

