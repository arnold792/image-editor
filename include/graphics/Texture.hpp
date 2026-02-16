#pragma once

#include <cstdint>
#include <string>
#include <memory>
#include <glm/glm.hpp>

namespace ProImageEditor {

enum class TextureFormat {
    R8,
    RG8,
    RGB8,
    RGBA8,
    R16,
    RG16,
    RGB16,
    RGBA16,
    R16F,
    RG16F,
    RGB16F,
    RGBA16F,
    R32F,
    RG32F,
    RGB32F,
    RGBA32F,
    Depth24Stencil8,
    Depth32F
};

enum class TextureFilter {
    Nearest,
    Linear,
    NearestMipmapNearest,
    LinearMipmapNearest,
    NearestMipmapLinear,
    LinearMipmapLinear
};

enum class TextureWrap {
    Repeat,
    MirroredRepeat,
    ClampToEdge,
    ClampToBorder
};

struct TextureSpecification {
    uint32_t width = 1;
    uint32_t height = 1;
    TextureFormat format = TextureFormat::RGBA8;
    TextureFilter minFilter = TextureFilter::Linear;
    TextureFilter magFilter = TextureFilter::Linear;
    TextureWrap wrapS = TextureWrap::ClampToEdge;
    TextureWrap wrapT = TextureWrap::ClampToEdge;
    bool generateMipmaps = false;
    bool immutable = true;
    int samples = 1; // For multisampled textures
    std::string debugName;
};

class Texture {
public:
    static std::shared_ptr<Texture> Create(const TextureSpecification& spec);
    static std::shared_ptr<Texture> Create(const std::string& filepath, bool sRGB = true);
    
    Texture(const TextureSpecification& spec);
    Texture(const std::string& filepath, bool sRGB);
    ~Texture();
    
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    
    void Bind(uint32_t slot = 0) const;
    void Unbind() const;
    
    void SetData(const void* data, uint32_t size);
    void SetSubData(const void* data, uint32_t x, uint32_t y, uint32_t width, uint32_t height);
    
    // Async data upload
    void SetDataAsync(const void* data, uint32_t size);
    bool IsUploadComplete() const;
    void WaitForUpload();
    
    // Read back texture data (slow, for export)
    void GetData(void* outData, uint32_t size) const;
    
    void GenerateMipmaps();
    void Resize(uint32_t width, uint32_t height);
    
    uint32_t GetID() const { return m_TextureID; }
    uint32_t GetWidth() const { return m_Specification.width; }
    uint32_t GetHeight() const { return m_Specification.height; }
    glm::ivec2 GetSize() const { return { m_Specification.width, m_Specification.height }; }
    
    TextureFormat GetFormat() const { return m_Specification.format; }
    const TextureSpecification& GetSpecification() const { return m_Specification; }
    
    uint32_t GetChannelCount() const;
    uint32_t GetBytesPerPixel() const;
    uint64_t GetMemorySize() const;
    
    bool IsValid() const { return m_TextureID != 0; }
    
    // Operators for ImGui
    void* GetImGuiTextureID() const { return reinterpret_cast<void*>(static_cast<uintptr_t>(m_TextureID)); }

private:
    void CreateTexture();
    uint32_t GetGLInternalFormat() const;
    uint32_t GetGLFormat() const;
    uint32_t GetGLType() const;
    
    TextureSpecification m_Specification;
    uint32_t m_TextureID = 0;
    
    // For async uploads
    uint32_t m_PBO = 0;
    uint32_t m_FenceSync = 0;
    bool m_UploadPending = false;
};

class TextureArray {
public:
    TextureArray(uint32_t width, uint32_t height, uint32_t layers, TextureFormat format);
    ~TextureArray();
    
    void Bind(uint32_t slot = 0) const;
    void SetLayerData(uint32_t layer, const void* data, uint32_t size);
    
    uint32_t GetID() const { return m_TextureID; }
    uint32_t GetWidth() const { return m_Width; }
    uint32_t GetHeight() const { return m_Height; }
    uint32_t GetLayerCount() const { return m_Layers; }

private:
    uint32_t m_TextureID = 0;
    uint32_t m_Width, m_Height, m_Layers;
    TextureFormat m_Format;
};

} // namespace ProImageEditor