#pragma once

#include "graphics/Graphic.h"
#include <glm/glm.hpp>

namespace DavinciEngine
{
	class ShaderAsset;

	class QuadRenderer
	{
	public:
		static void Init();
		static void Shutdown();

		static ShaderAsset* GetDefaultShader();

		static void DrawQuad(
			const glm::mat4& vp,
			const glm::mat4& model,
			unsigned int texture,
			const glm::vec2& uvOffset,
			const glm::vec2& uvScale,
			ShaderAsset* shader = nullptr,
			Graphic::BlendType blend = Graphic::BLEND_ALPHA);
	};
}