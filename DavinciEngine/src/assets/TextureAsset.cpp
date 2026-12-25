#include "assets/TextureAsset.h"
#include "core/Framework.h"
#include "glad/gl.h"
#include <string>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

using namespace DavinciEngine;

TextureAsset::TextureAsset() : Asset(ASSET_TEXTURE), filter(FILTER_LINEAR), repeatX(false), repeatY(false), width(0), height(0), m_textureID(0)
{
}

TextureAsset::~TextureAsset()
{
}

void TextureAsset::Load(const std::string &filename, FilterType filter, bool repeatX, bool repeatY)
{
	this->filter = filter;
	this->repeatX = repeatX;
	this->repeatY = repeatY;
	m_sFilename = filename;
	std::string cPath = Framework::GetInstance()->GetDefaultContentPath();
	if (m_sFilename.rfind(cPath, 0) == 0)
	{
		m_sFilename.erase(0, cPath.length());
	}

	glGenTextures(1, &m_textureID);
	glBindTexture(GL_TEXTURE_2D, m_textureID);

	// Choose GL_NEAREST
	unsigned int glMagFilter = GL_NEAREST;
	unsigned int glMinFilter = GL_NEAREST;

	if (this->filter == FILTER_LINEAR)
	{
		glMagFilter = GL_LINEAR;
		glMinFilter = GL_LINEAR_MIPMAP_LINEAR;
	}

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, glMagFilter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, glMinFilter);

	unsigned int glRepeatX = repeatX?GL_REPEAT:GL_CLAMP_TO_EDGE;
	unsigned int glRepeatY = repeatY?GL_REPEAT:GL_CLAMP_TO_EDGE;

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, glRepeatX);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, glRepeatY);

	int w,h,n;
	unsigned char *data = stbi_load(filename.c_str(), &w, &h, &n, STBI_rgb_alpha);

	if (data)
	{
		width = (unsigned int)w;
		height = (unsigned int)h;

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

		// Free the pixel data allocated by stbi_load now that it's uploaded to GPU memory.
		stbi_image_free(data);

		glGenerateMipmap(GL_TEXTURE_2D);

		Log("Loaded texture successfully: %s", filename.c_str());
	}
	else
	{
		Log("Texture failed to load: %s", filename.c_str());

		width = height = 64;
	}
}

void TextureAsset::Unload()
{
	Log("Removing texture from memory: %s", m_sFilename.c_str());
	glDeleteTextures(1, &m_textureID);
	delete this;
}

void TextureAsset::Reload()
{
	Unload();
	Load(m_sFilename, filter, repeatX, repeatY);
}