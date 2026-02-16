#include "graphics/Framebuffer.hpp"
#include <iostream>

namespace ProImageEditor {

std::shared_ptr<Framebuffer> Framebuffer::Create(const FramebufferSpecification& spec) {
    return std::make_shared<Framebuffer>(spec);
}

Framebuffer::Framebuffer(const FramebufferSpecification& spec)
    : m_Specification(spec)
{
    // Stub implementation - full FBO support requires GL 4.5
    m_FramebufferID = 1; // Placeholder
    m_IsComplete = true;
}

Framebuffer::~Framebuffer() = default;

void Framebuffer::Invalidate() {
    // Stub - FBO operations deferred
}

void Framebuffer::CreateAttachments() {
    // Stub - attachment creation deferred
    for (size_t i = 0; i < m_Specification.attachments.size(); i++) {
        auto texture = std::make_shared<Texture>(TextureSpecification{
            m_Specification.width,
            m_Specification.height,
            TextureFormat::RGBA8
        });
        m_ColorAttachments.push_back(texture);
    }
}

void Framebuffer::CheckCompleteness() {
    m_IsComplete = true;
}

void Framebuffer::Bind() const {
    // Stub
}

void Framebuffer::Unbind() const {
    // Stub
}

void Framebuffer::BindForRead() const {
    // Stub
}

void Framebuffer::BindForDraw() const {
    // Stub
}

void Framebuffer::Resize(uint32_t width, uint32_t height) {
    m_Specification.width = width;
    m_Specification.height = height;
    Invalidate();
}

void Framebuffer::Clear(const glm::vec4& color, float depth) {
    // Stub
}

void Framebuffer::ClearColorAttachment(uint32_t index [[maybe_unused]], const glm::vec4& color [[maybe_unused]]) {
    // Stub
}

void Framebuffer::ClearDepthAttachment(float depth [[maybe_unused]]) {
    // Stub
}

void Framebuffer::BlitTo(Framebuffer& target [[maybe_unused]], bool colorOnly [[maybe_unused]]) {
    // Stub
}

void Framebuffer::BlitToScreen(uint32_t screenWidth [[maybe_unused]], uint32_t screenHeight [[maybe_unused]]) {
    // Stub
}

uint32_t Framebuffer::GetColorAttachmentID(uint32_t index) const {
    if (index < m_ColorAttachments.size()) {
        return m_ColorAttachments[index]->GetID();
    }
    return 0;
}

std::shared_ptr<Texture> Framebuffer::GetColorTexture(uint32_t index) const {
    if (index < m_ColorAttachments.size()) {
        return m_ColorAttachments[index];
    }
    return nullptr;
}

glm::vec4 Framebuffer::ReadPixel(uint32_t attachmentIndex [[maybe_unused]], int x [[maybe_unused]], int y [[maybe_unused]]) const {
    return glm::vec4(0.0f);
}

void Framebuffer::ReadPixels(uint32_t attachmentIndex [[maybe_unused]], int x [[maybe_unused]], int y [[maybe_unused]], 
                             int width [[maybe_unused]], int height [[maybe_unused]], void* data [[maybe_unused]]) const {
    // Stub
}

// DoubleBufferedFramebuffer implementation
DoubleBufferedFramebuffer::DoubleBufferedFramebuffer(const FramebufferSpecification& spec) {
    m_Buffers[0] = Framebuffer::Create(spec);
    m_Buffers[1] = Framebuffer::Create(spec);
}

void DoubleBufferedFramebuffer::Swap() {
    m_ReadIndex = 1 - m_ReadIndex;
}

void DoubleBufferedFramebuffer::Resize(uint32_t width, uint32_t height) {
    m_Buffers[0]->Resize(width, height);
    m_Buffers[1]->Resize(width, height);
}

} // namespace ProImageEditor
