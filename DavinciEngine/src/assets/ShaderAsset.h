#pragma once
#include "assets/Asset.h"
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>

namespace DavinciEngine {

class ShaderAsset : public Asset
{
public:
    ShaderAsset();
    ~ShaderAsset() override;

    bool Load(const std::string& vertexPath, const std::string& fragmentPath);
    void Reload() override;
    void Unload() override;

    void Bind() const;
    void Unbind() const;

    bool IsValid() const { return m_program != 0; }
    unsigned int GetProgram() const { return m_program; }

    void SetBool(const std::string& name, bool value) const;
    void SetInt(const std::string& name, int value) const;
    void SetFloat(const std::string& name, float value) const;
    void SetVec2(const std::string& name, const glm::vec2& value) const;
    void SetVec3(const std::string& name, const glm::vec3& value) const;
    void SetVec4(const std::string& name, const glm::vec4& value) const;
    void SetMat4(const std::string& name, const glm::mat4& value) const;

private:
    unsigned int m_program = 0;
    std::string m_vertexPath;
    std::string m_fragmentPath;
    mutable std::unordered_map<std::string, int> m_uniformCache;

    std::string LoadFile(const std::string& path);
    unsigned int CompileShader(unsigned int type, const char* source);
    int GetUniformLocation(const std::string& name) const;
};

}