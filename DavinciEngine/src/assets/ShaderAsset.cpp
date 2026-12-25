#include "assets/ShaderAsset.h"
#include <cstring>
#include <fstream>
#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>
#include <SDL3/SDL.h>
#include <sstream>

using namespace DavinciEngine;

ShaderAsset::ShaderAsset() : Asset(ASSET_SHADER), m_program(0) {}

ShaderAsset::~ShaderAsset()
{
	if (m_program != 0)
	{
		glDeleteProgram(m_program);
		m_program = 0;
	}
}

std::string ShaderAsset::LoadFile(const std::string& path)
{
	std::ifstream file(path);

	if (!file.is_open())
	{
		Error("FAILED TO OPEN FILE: %s", path.c_str());
		return "";
	}

	std::stringstream buffer;
	buffer << file.rdbuf();
	return buffer.str();
}

unsigned int ShaderAsset::CompileShader(unsigned int type, const char* source)
{
	if (source == nullptr || std::strlen(source) == 0)
	{
		Error("Shader source is empty!");
		return 0;
	}

	if (!SDL_GL_GetCurrentContext())
	{
		Error("NO OPENGL CONTEXT ON THIS THREAD");
		return 0;
	}

	unsigned int id = glCreateShader(type);
	glShaderSource(id, 1, &source, nullptr);
	glCompileShader(id);

	int success = 0;
	glGetShaderiv(id, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		char infoLog[512];
		glGetShaderInfoLog(id, 512, nullptr, infoLog);
		Error("Shader compile error: %s", infoLog);

		glDeleteShader(id);
		return 0;
	}

	return id;
}

void ShaderAsset::Reload()
{
	if (m_vertexPath.empty() || m_fragmentPath.empty())
	{
		Warning("Cannot reload shader '%s': missing source paths.", m_sFilename.c_str());
		return;
	}

	Load(m_vertexPath, m_fragmentPath);
}

void ShaderAsset::Unload()
{
	Log("Removing shader from memory: %s", m_sFilename.c_str());
	if (m_program != 0)
	{
		glDeleteProgram(m_program);
		m_program = 0;
	}
	m_uniformCache.clear();
	delete this;
}

bool ShaderAsset::Load(const std::string& vertexPath, const std::string& fragmentPath)
{
	std::string vCode = LoadFile(vertexPath);
	std::string fCode = LoadFile(fragmentPath);

	if (vCode.empty() || fCode.empty())
	{
		Error("Shader source is empty! (%s, %s)", vertexPath.c_str(), fragmentPath.c_str());
		return false;
	}

	unsigned int vs = CompileShader(GL_VERTEX_SHADER, vCode.c_str());
	unsigned int fs = CompileShader(GL_FRAGMENT_SHADER, fCode.c_str());

	if (vs == 0 || fs == 0)
	{
		if (vs != 0) glDeleteShader(vs);
		if (fs != 0) glDeleteShader(fs);
		Error("Shader compile failed. Aborting program link. (%s, %s)", vertexPath.c_str(), fragmentPath.c_str());
		return false;
	}

	unsigned int newProgram = glCreateProgram();
	glAttachShader(newProgram, vs);
	glAttachShader(newProgram, fs);
	glLinkProgram(newProgram);

	glDeleteShader(vs);
	glDeleteShader(fs);

	int success = 0;
	glGetProgramiv(newProgram, GL_LINK_STATUS, &success);
	if (!success)
	{
		char infoLog[512];
		glGetProgramInfoLog(newProgram, 512, nullptr, infoLog);
		Error("Shader link error: %s", infoLog);
		glDeleteProgram(newProgram);
		return false;
	}

	if (m_program != 0)
	{
		glDeleteProgram(m_program);
	}

	m_program = newProgram;
	m_vertexPath = vertexPath;
	m_fragmentPath = fragmentPath;
	m_uniformCache.clear();

	Log("Loaded shader successfully: %s, %s", vertexPath.c_str(), fragmentPath.c_str());
	return true;
}

void ShaderAsset::Bind() const
{
	if (m_program == 0)
	{
		Warning("Trying to bind invalid shader program: %s", m_sFilename.c_str());
		return;
	}

	glUseProgram(m_program);
}

void ShaderAsset::Unbind() const
{
	glUseProgram(0);
}

int ShaderAsset::GetUniformLocation(const std::string& name) const
{
	if (m_program == 0)
	{
		return -1;
	}

	auto it = m_uniformCache.find(name);
	if (it != m_uniformCache.end())
	{
		return it->second;
	}

	int location = glGetUniformLocation(m_program, name.c_str());
	m_uniformCache[name] = location;
	return location;
}

void ShaderAsset::SetBool(const std::string& name, bool value) const
{
	int loc = GetUniformLocation(name);
	if (loc != -1) glUniform1i(loc, value ? 1 : 0);
}

void ShaderAsset::SetInt(const std::string& name, int value) const
{
	int loc = GetUniformLocation(name);
	if (loc != -1) glUniform1i(loc, value);
}

void ShaderAsset::SetFloat(const std::string& name, float value) const
{
	int loc = GetUniformLocation(name);
	if (loc != -1) glUniform1f(loc, value);
}

void ShaderAsset::SetVec2(const std::string& name, const glm::vec2& value) const
{
	int loc = GetUniformLocation(name);
	if (loc != -1) glUniform2fv(loc, 1, glm::value_ptr(value));
}

void ShaderAsset::SetVec3(const std::string& name, const glm::vec3& value) const
{
	int loc = GetUniformLocation(name);
	if (loc != -1) glUniform3fv(loc, 1, glm::value_ptr(value));
}

void ShaderAsset::SetVec4(const std::string& name, const glm::vec4& value) const
{
	int loc = GetUniformLocation(name);
	if (loc != -1) glUniform4fv(loc, 1, glm::value_ptr(value));
}

void ShaderAsset::SetMat4(const std::string& name, const glm::mat4& value) const
{
	int loc = GetUniformLocation(name);
	if (loc != -1) glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(value));
}