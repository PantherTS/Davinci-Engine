#include "graphics/QuadRenderer.h"
#include "graphics/SpriteGraphic.h"

namespace DavinciEngine
{
	void SpriteGraphic::Render(const glm::mat4& vp, const glm::mat4& model)
	{
		QuadRenderer::DrawQuad(vp, model, GetTextureID(), uvOffset, uvScale, m_pShader, blend);
	}

	glm::vec2 SpriteGraphic::GetSize()
	{
		return size;
	}
}
