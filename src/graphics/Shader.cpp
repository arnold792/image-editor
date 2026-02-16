#include "graphics/Shader.hpp"
#include <iostream>
#include <fstream>
#include <sstream>

namespace ProImageEditor {

Shader::Shader(const std::string& name, const ShaderSource& sources)
    : m_Name(name)
    , m_Sources(sources)
{
    // Shader compilation disabled for basic build
    m_Valid = false;
}

Shader::~Shader() {
}

uint32_t Shader::CompileShader(ShaderType type, const std::string& source) {
    return 0;
}

void Shader::LinkProgram(const std::vector<uint32_t>& shaders) {
}

void Shader::ParseUniforms() {
}

void Shader::Bind() const {
}

void Shader::Unbind() const {
}

int Shader::GetUniformLocation(const std::string& name) {
    return -1;
}

void Shader::SetInt(const std::string& name, int value) {
}

void Shader::SetIntArray(const std::string& name, const int* values, uint32_t count) {
}

void Shader::SetFloat(const std::string& name, float value) {
}

void Shader::SetFloat2(const std::string& name, const glm::vec2& value) {
}

void Shader::SetFloat3(const std::string& name, const glm::vec3& value) {
}

void Shader::SetFloat4(const std::string& name, const glm::vec4& value) {
}

void Shader::SetMat3(const std::string& name, const glm::mat3& value) {
}

void Shader::SetMat4(const std::string& name, const glm::mat4& value) {
}

void Shader::SetTexture(const std::string& name, uint32_t textureID, uint32_t slot) {
}

bool Shader::Reload() {
    return false;
}

ShaderLibrary& ShaderLibrary::Get() {
    static ShaderLibrary instance;
    return instance;
}

void ShaderLibrary::LoadFromDirectory(const std::string& directory) {
    std::cout << "Loading shaders from: " << directory << std::endl;
}

void ShaderLibrary::LoadShader(const std::string& name, const std::string& filepath) {
}

void ShaderLibrary::LoadShaderFromSource(const std::string& name, const ShaderSource& source) {
    auto shader = std::make_shared<Shader>(name, source);
    m_Shaders[name] = shader;
    std::cout << "Loaded shader: " << name << std::endl;
}

std::shared_ptr<Shader> ShaderLibrary::GetShader(const std::string& name) {
    if (m_Shaders.find(name) != m_Shaders.end()) {
        return m_Shaders[name];
    }
    return nullptr;
}

bool ShaderLibrary::HasShader(const std::string& name) const {
    return m_Shaders.find(name) != m_Shaders.end();
}

ShaderSource ShaderLibrary::ParseShaderFile(const std::string& filepath) {
    ShaderSource source;
    return source;
}

} // namespace ProImageEditor
