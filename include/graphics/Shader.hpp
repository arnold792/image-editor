#pragma once

#include <string>
#include <unordered_map>
#include <glm/glm.hpp>
#include <memory>
#include <vector>

namespace ProImageEditor {

enum class ShaderType {
    Vertex,
    Fragment,
    Geometry,
    Compute
};

struct ShaderSource {
    std::string vertexSource;
    std::string fragmentSource;
    std::string geometrySource;
    std::string computeSource;
};

class Shader {
public:
    Shader(const std::string& name, const ShaderSource& sources);
    ~Shader();
    
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    
    void Bind() const;
    void Unbind() const;
    
    const std::string& GetName() const { return m_Name; }
    uint32_t GetProgramID() const { return m_ProgramID; }
    
    // Uniform setters
    void SetInt(const std::string& name, int value);
    void SetIntArray(const std::string& name, const int* values, uint32_t count);
    void SetFloat(const std::string& name, float value);
    void SetFloat2(const std::string& name, const glm::vec2& value);
    void SetFloat3(const std::string& name, const glm::vec3& value);
    void SetFloat4(const std::string& name, const glm::vec4& value);
    void SetMat3(const std::string& name, const glm::mat3& value);
    void SetMat4(const std::string& name, const glm::mat4& value);
    
    void SetFloatArray(const std::string& name, const float* values, uint32_t count);
    void SetVec3Array(const std::string& name, const glm::vec3* values, uint32_t count);
    void SetVec4Array(const std::string& name, const glm::vec4* values, uint32_t count);
    
    // Texture binding
    void SetTexture(const std::string& name, uint32_t textureID, uint32_t slot);
    
    // Hot reloading
    bool Reload();
    void SetSourcePath(const std::string& path) { m_SourcePath = path; }
    
    bool IsValid() const { return m_Valid; }
    const std::string& GetCompileError() const { return m_CompileError; }

private:
    uint32_t CompileShader(ShaderType type, const std::string& source);
    void LinkProgram(const std::vector<uint32_t>& shaders);
    int GetUniformLocation(const std::string& name);
    void ParseUniforms();
    
    std::string m_Name;
    std::string m_SourcePath;
    uint32_t m_ProgramID = 0;
    bool m_Valid = false;
    std::string m_CompileError;
    
    ShaderSource m_Sources;
    std::unordered_map<std::string, int> m_UniformLocationCache;
};

class ShaderLibrary {
public:
    static ShaderLibrary& Get();
    
    void LoadFromDirectory(const std::string& directory);
    void LoadShader(const std::string& name, const std::string& filepath);
    void LoadShaderFromSource(const std::string& name, const ShaderSource& source);
    
    std::shared_ptr<Shader> GetShader(const std::string& name);
    bool HasShader(const std::string& name) const;
    
    void ReloadAll();
    void ReloadShader(const std::string& name);
    
    std::vector<std::string> GetShaderNames() const;

private:
    ShaderLibrary() = default;
    ShaderSource ParseShaderFile(const std::string& filepath);
    
    std::unordered_map<std::string, std::shared_ptr<Shader>> m_Shaders;
};

} // namespace ProImageEditor