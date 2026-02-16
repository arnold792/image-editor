#pragma once

#include <memory>
#include <vector>
#include <string>
#include <glm/glm.hpp>
#include "graphics/Texture.hpp"
#include "ColorSpace.hpp"

namespace ProImageEditor {

enum class BitDepth {
    Bit8,
    Bit16,
    Bit32Float
};

enum class ChannelLayout {
    Grayscale,
    GrayscaleAlpha,
    RGB,
    RGBA
};

struct ImageSpec {
    uint32_t width = 0;
    uint32_t height = 0;
    BitDepth bitDepth = BitDepth::Bit16;
    ChannelLayout channels = ChannelLayout::RGBA;
    ColorSpaceType colorSpace = ColorSpaceType::sRGB;
};

class Image {
public:
    static std::shared_ptr<Image> Create(const ImageSpec& spec);
    static std::shared_ptr<Image> Load(const std::string& filepath);
    
    Image(const ImageSpec& spec);
    Image(uint32_t width, uint32_t height, BitDepth depth = BitDepth::Bit16, 
          ChannelLayout channels = ChannelLayout::RGBA);
    ~Image();
    
    // Data access
    void* GetData() { return m_Data.data(); }
    const void* GetData() const { return m_Data.data(); }
    
    template<typename T>
    T* GetDataAs() { return reinterpret_cast<T*>(m_Data.data()); }
    
    template<typename T>
    const T* GetDataAs() const { return reinterpret_cast<const T*>(m_Data.data()); }
    
    // Pixel access
    glm::vec4 GetPixel(uint32_t x, uint32_t y) const;
    void SetPixel(uint32_t x, uint32_t y, const glm::vec4& color);
    
    // Region operations
    void Clear(const glm::vec4& color = glm::vec4(0.0f));
    void FillRect(uint32_t x, uint32_t y, uint32_t width, uint32_t height, const glm::vec4& color);
    void CopyFrom(const Image& source, uint32_t srcX, uint32_t srcY, 
                  uint32_t dstX, uint32_t dstY, uint32_t width, uint32_t height);
    
    // Image operations
    std::shared_ptr<Image> Clone() const;
    std::shared_ptr<Image> Resize(uint32_t newWidth, uint32_t newHeight) const;
    std::shared_ptr<Image> Crop(uint32_t x, uint32_t y, uint32_t width, uint32_t height) const;
    void FlipHorizontal();
    void FlipVertical();
    void Rotate90CW();
    void Rotate90CCW();
    
    // Color space conversion
    void ConvertColorSpace(ColorSpaceType targetSpace);
    void ConvertBitDepth(BitDepth targetDepth);
    
    // GPU operations
    void UploadToGPU();
    void DownloadFromGPU();
    std::shared_ptr<Texture> GetTexture() { return m_Texture; }
    std::shared_ptr<Texture> GetTexture() const { return m_Texture; }
    void InvalidateGPU() { m_TextureDirty = true; }
    bool IsGPUDirty() const { return m_TextureDirty; }
    
    // Properties
    uint32_t GetWidth() const { return m_Spec.width; }
    uint32_t GetHeight() const { return m_Spec.height; }
    BitDepth GetBitDepth() const { return m_Spec.bitDepth; }
    ChannelLayout GetChannels() const { return m_Spec.channels; }
    ColorSpaceType GetColorSpace() const { return m_Spec.colorSpace; }
    const ImageSpec& GetSpec() const { return m_Spec; }
    
    uint32_t GetChannelCount() const;
    uint32_t GetBytesPerPixel() const;
    uint64_t GetDataSize() const;
    
    // I/O
    bool Save(const std::string& filepath) const;

private:
    void AllocateData();
    
    ImageSpec m_Spec;
    std::vector<uint8_t> m_Data;
    
    std::shared_ptr<Texture> m_Texture;
    bool m_TextureDirty = true;
};

} // namespace ProImageEditor