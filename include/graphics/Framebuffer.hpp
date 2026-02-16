#pragma once

#include "Texture.hpp"
#include <vector>
#include <memory>

namespace ProImageEditor {

struct FramebufferAttachmentSpec {
    TextureFormat format = TextureFormat::RGBA8;
    TextureFilter filter = TextureFilter::Linear;
    bool isSwapChainTarget = false;
};

struct FramebufferSpecification {
    uint32_t width = 1280;
    uint32_t height = 720;
    std::vector<FramebufferAttachmentSpec> attachments;
    uint32_t samples = 1;
    bool swapChainTarget = false;
    std::string debugName;
};

class Framebuffer {
public:
    static std::shared_ptr<Framebuffer> Create(const FramebufferSpecification& spec);
    
    Framebuffer(const FramebufferSpecification& spec);
    ~Framebuffer();
    
    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;
    
    void Bind() const;
    void Unbind() const;
    
    void BindForRead() const;
    void BindForDraw() const;
    
    void Resize(uint32_t width, uint32_t height);
    
    void Clear(const glm::vec4& color = glm::vec4(0.0f), float depth = 1.0f);
    void ClearColorAttachment(uint32_t index, const glm::vec4& color);
    void ClearDepthAttachment(float depth = 1.0f);
    
    // Blit to another framebuffer (for MSAA resolve)
    void BlitTo(Framebuffer& target, bool colorOnly = false);
    void BlitToScreen(uint32_t screenWidth, uint32_t screenHeight);
    
    uint32_t GetFramebufferID() const { return m_FramebufferID; }
    uint32_t GetWidth() const { return m_Specification.width; }
    uint32_t GetHeight() const { return m_Specification.height; }
    
    uint32_t GetColorAttachmentID(uint32_t index = 0) const;
    uint32_t GetDepthAttachmentID() const { return m_DepthAttachment; }
    
    std::shared_ptr<Texture> GetColorTexture(uint32_t index = 0) const;
    
    const FramebufferSpecification& GetSpecification() const { return m_Specification; }
    bool IsComplete() const { return m_IsComplete; }
    bool IsMultisampled() const { return m_Specification.samples > 1; }
    
    // Read pixel data
    glm::vec4 ReadPixel(uint32_t attachmentIndex, int x, int y) const;
    void ReadPixels(uint32_t attachmentIndex, int x, int y, int width, int height, void* data) const;

private:
    void Invalidate();
    void CreateAttachments();
    void CheckCompleteness();
    
    FramebufferSpecification m_Specification;
    uint32_t m_FramebufferID = 0;
    
    std::vector<std::shared_ptr<Texture>> m_ColorAttachments;
    uint32_t m_DepthAttachment = 0;
    
    bool m_IsComplete = false;
};

// For ping-pong rendering in multi-pass effects
class DoubleBufferedFramebuffer {
public:
    DoubleBufferedFramebuffer(const FramebufferSpecification& spec);
    
    void Swap();
    
    Framebuffer& GetReadBuffer() { return *m_Buffers[m_ReadIndex]; }
    Framebuffer& GetWriteBuffer() { return *m_Buffers[1 - m_ReadIndex]; }
    
    const Framebuffer& GetReadBuffer() const { return *m_Buffers[m_ReadIndex]; }
    const Framebuffer& GetWriteBuffer() const { return *m_Buffers[1 - m_ReadIndex]; }
    
    void Resize(uint32_t width, uint32_t height);

private:
    std::shared_ptr<Framebuffer> m_Buffers[2];
    int m_ReadIndex = 0;
};

} // namespace ProImageEditor