#pragma once

#include "graphics/Graphic.h"
#include <glm/glm.hpp>

namespace DavinciEngine
{
	class ShaderAsset;
	class Window;

	////////////////////////////////////////////////////////////////////////////////////////////////////
	/// <summary> Owns OpenGL rendering state, frame presentation, default quad geometry,
	///           default shader, and cached draw submissions. </summary>
	////////////////////////////////////////////////////////////////////////////////////////////////////
	class Renderer
	{
	public:
		static Renderer* GetInstance();

		bool Init(Window* window);
		void Shutdown();
		void Destroy();

		void BeginFrame();
		void EndFrame();

		void SetViewport(int width, int height);
		void SetClearColor(float r, float g, float b, float a = 1.0f);

		ShaderAsset* GetDefaultShader() const { return m_pDefaultShader; }
		bool IsInitialized() const { return m_bInitialized; }

		void DrawQuad(
			const glm::mat4& vp,
			const glm::mat4& model,
			unsigned int texture,
			const glm::vec2& uvOffset,
			const glm::vec2& uvScale,
			ShaderAsset* shader = nullptr,
			Graphic::BlendType blend = Graphic::BLEND_ALPHA);

	private:
		Renderer() = default;
		~Renderer() = default;

		void ResetStateCache();
		void ApplyBlendMode(Graphic::BlendType blend);

		static Renderer* m_pRenderer;

		Window* m_pWindow = nullptr;
		unsigned int m_quadVAO = 0;
		unsigned int m_quadVBO = 0;
		unsigned int m_quadEBO = 0;
		ShaderAsset* m_pDefaultShader = nullptr;

		bool m_bInitialized = false;
		bool m_bWarnedMissingShader = false;
		float m_fFrameTime = 0.0f;

		// Per-frame GL state cache (reset in BeginFrame)
		unsigned int m_boundProgram = 0;
		unsigned int m_boundTexture = 0;
		unsigned int m_boundVAO = 0;
		int m_boundBlend = -1;
	};
}

