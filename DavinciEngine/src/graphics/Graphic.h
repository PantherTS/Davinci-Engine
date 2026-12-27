#ifndef GRAPHIC_H
#define GRAPHIC_H

#include "assets/TextureAsset.h"
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <string>

namespace DavinciEngine
{
	class ShaderAsset;

	/// <summary>
	/// A graphical object that can have BlendType applied to it as well as Shaders and a TextureID assigned.
	/// </summary>
	class Graphic
	{
	public:
		enum BlendType
		{
			BLEND_NONE = 0,
			BLEND_ALPHA,
			BLEND_ADDITIVE,
			BLEND_MULTIPLY,
		};

		BlendType blend = BLEND_ALPHA;
		glm::vec2 size = glm::vec2(0.0f);
		glm::vec2 uvOffset = glm::vec2(0.0f);
		glm::vec2 uvScale = glm::vec2(1.0f);

		void SetShader(ShaderAsset* shader);
		void SetShader(const std::string& vertexPath, const std::string& fragmentPath);
		ShaderAsset* GetShader() const { return m_pShader; }

		virtual void Render(const glm::mat4& vp, const glm::mat4& model) = 0;
		glm::vec2 GetSize() const { return size; }
		unsigned int GetTextureID() const { return texture ? texture->GetTextureID() : 0; }

		virtual ~Graphic();

	protected:
		TextureAsset* texture = nullptr;
		ShaderAsset* m_pShader = nullptr;
	};
};

#endif