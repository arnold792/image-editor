#include "graphics/Renderer.hpp"
#include <glad/glad.h>
#include <iostream>

namespace ProImageEditor {

Renderer& Renderer::Get() {
    static Renderer instance;
    return instance;
}

void Renderer::Initialize() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    
    // Query OpenGL capabilities
    GLint maxSize;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    m_MaxTextureSize = static_cast<int>(maxSize);
    
    std::cout << "Renderer initialized" << std::endl;
}

void Renderer::Shutdown() {
    std::cout << "Renderer shutdown" << std::endl;
}

void Renderer::BeginFrame() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::EndFrame() {
}

void Renderer::SetViewport(int x, int y, int width, int height) {
    glViewport(x, y, width, height);
}

void Renderer::SetClearColor(const glm::vec4& color) {
    glClearColor(color.r, color.g, color.b, color.a);
}

void Renderer::Clear() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::DrawQuad(const glm::vec2& position, const glm::vec2& size, const glm::vec4& color) {
}

void Renderer::DrawQuad(const glm::vec2& position, const glm::vec2& size, std::shared_ptr<Texture> texture, 
                        const glm::vec4& tint) {
}

void Renderer::DrawQuad(const glm::mat4& transform, std::shared_ptr<Texture> texture,
                        const glm::vec4& tint) {
}

void Renderer::DrawFullscreenQuad(std::shared_ptr<Shader> shader) {
}

void Renderer::DrawFullscreenQuad(std::shared_ptr<Shader> shader, std::shared_ptr<Texture> texture) {
}

void Renderer::RenderImage(std::shared_ptr<Texture> image, const glm::mat4& transform,
                           std::shared_ptr<Shader> shader) {
}

void Renderer::CompositeLayer(std::shared_ptr<Framebuffer> source, 
                             std::shared_ptr<Framebuffer> destination,
                             std::shared_ptr<Shader> blendShader,
                             float opacity) {
}

void Renderer::BeginBatch() {
}

void Renderer::EndBatch() {
}

void Renderer::FlushBatch() {
}

void Renderer::EnableBlending(bool enable) {
    if (enable) {
        glEnable(GL_BLEND);
    } else {
        glDisable(GL_BLEND);
    }
}

void Renderer::SetBlendMode(uint32_t srcFactor, uint32_t dstFactor) {
    glBlendFunc(srcFactor, dstFactor);
}

void Renderer::EnableDepthTest(bool enable) {
    if (enable) {
        glEnable(GL_DEPTH_TEST);
    } else {
        glDisable(GL_DEPTH_TEST);
    }
}

void Renderer::EnableScissorTest(bool enable) {
    if (enable) {
        glEnable(GL_SCISSOR_TEST);
    } else {
        glDisable(GL_SCISSOR_TEST);
    }
}

void Renderer::SetScissorRect(int x, int y, int width, int height) {
    glScissor(x, y, width, height);
}

void Renderer::BeginGPUQuery() {
}

void Renderer::EndGPUQuery() {
}

void Renderer::ResetStats() {
    m_Stats = {};
}

std::string Renderer::GetGPUInfo() const {
    return reinterpret_cast<const char*>(glGetString(GL_RENDERER));
}

} // namespace ProImageEditor
