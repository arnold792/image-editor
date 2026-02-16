#pragma once

#include "Shader.hpp"
#include "Texture.hpp"
#include "Framebuffer.hpp"
#include <glm/glm.hpp>
#include <memory>
#include <vector>

namespace ProImageEditor {

struct Vertex {
    glm::vec3 position;
    glm::vec2 texCoord;
    glm::vec4 color;
};

struct RenderStats {
    uint32_t drawCalls = 0;
    uint32_t triangles = 0;
    uint32_t textureBinds = 0;
    uint32_t shaderSwitches = 0;
    double gpuTimeMs = 0.0;
    double cpuTimeMs = 0.0;
};

class VertexArray;
class VertexBuffer;
class IndexBuffer;

class Renderer {
public:
    static Renderer& Get();
    
    void Initialize();
    void Shutdown();
    
    void BeginFrame();
    void EndFrame();
    
    void SetViewport(int x, int y, int width, int height);
    void SetClearColor(const glm::vec4& color);
    void Clear();
    
    // Basic drawing
    void DrawQuad(const glm::vec2& position, const glm::vec2& size, const glm::vec4& color);
    void DrawQuad(const glm::vec2& position, const glm::vec2& size, std::shared_ptr<Texture> texture, 
                  const glm::vec4& tint = glm::vec4(1.0f));
    void DrawQuad(const glm::mat4& transform, std::shared_ptr<Texture> texture,
                  const glm::vec4& tint = glm::vec4(1.0f));
    
    // Full-screen quad for post-processing
    void DrawFullscreenQuad(std::shared_ptr<Shader> shader);
    void DrawFullscreenQuad(std::shared_ptr<Shader> shader, std::shared_ptr<Texture> texture);
    
    // Image rendering with transforms
    void RenderImage(std::shared_ptr<Texture> image, const glm::mat4& transform,
                     std::shared_ptr<Shader> shader = nullptr);
    
    // Layer compositing
    void CompositeLayer(std::shared_ptr<Framebuffer> source, 
                       std::shared_ptr<Framebuffer> destination,
                       std::shared_ptr<Shader> blendShader,
                       float opacity = 1.0f);
    
    // Batch rendering
    void BeginBatch();
    void EndBatch();
    void FlushBatch();
    
    // State management
    void EnableBlending(bool enable);
    void SetBlendMode(uint32_t srcFactor, uint32_t dstFactor);
    void EnableDepthTest(bool enable);
    void EnableScissorTest(bool enable);
    void SetScissorRect(int x, int y, int width, int height);
    
    // Query
    void BeginGPUQuery();
    void EndGPUQuery();
    
    const RenderStats& GetStats() const { return m_Stats; }
    void ResetStats();
    
    // OpenGL state
    int GetMaxTextureSize() const { return m_MaxTextureSize; }
    int GetMaxTextureUnits() const { return m_MaxTextureUnits; }
    bool SupportsCompute() const { return m_SupportsCompute; }
    std::string GetGPUInfo() const;

private:
    Renderer() = default;
    
    void CreateDefaultResources();
    
    std::shared_ptr<VertexArray> m_QuadVAO;
    std::shared_ptr<VertexBuffer> m_QuadVBO;
    std::shared_ptr<IndexBuffer> m_QuadIBO;
    
    std::shared_ptr<Shader> m_DefaultShader;
    std::shared_ptr<Shader> m_TexturedShader;
    std::shared_ptr<Shader> m_FullscreenShader;
    
    RenderStats m_Stats;
    
    int m_MaxTextureSize = 0;
    int m_MaxTextureUnits = 0;
    bool m_SupportsCompute = false;
    
    // GPU timing
    uint32_t m_QueryID = 0;
    bool m_QueryActive = false;
    
    // Batching
    std::vector<Vertex> m_BatchVertices;
    std::vector<uint32_t> m_BatchIndices;
    bool m_BatchActive = false;
};

} // namespace ProImageEditor