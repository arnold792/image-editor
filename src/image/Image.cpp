#include "image/Image.hpp"
#include "image/ColorSpace.hpp"
#include <cstring>
#include <algorithm>
#include <cmath>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

namespace ProImageEditor {

std::shared_ptr<Image> Image::Create(const ImageSpec& spec) {
    return std::make_shared<Image>(spec);
}

std::shared_ptr<Image> Image::Load(const std::string& filepath) {
    int width, height, channels;
    
    // Try loading as HDR first
    if (stbi_is_hdr(filepath.c_str())) {
        float* data = stbi_loadf(filepath.c_str(), &width, &height, &channels, 4);
        if (data) {
            auto image = std::make_shared<Image>(width, height, BitDepth::Bit32Float, ChannelLayout::RGBA);
            std::memcpy(image->GetData(), data, width * height * 4 * sizeof(float));
            stbi_image_free(data);
            return image;
        }
    }
    
    // Try loading as 16-bit
    if (stbi_is_16_bit(filepath.c_str())) {
        uint16_t* data = stbi_load_16(filepath.c_str(), &width, &height, &channels, 4);
        if (data) {
            auto image = std::make_shared<Image>(width, height, BitDepth::Bit16, ChannelLayout::RGBA);
            std::memcpy(image->GetData(), data, width * height * 4 * sizeof(uint16_t));
            stbi_image_free(data);
            return image;
        }
    }
    
    // Load as 8-bit
    uint8_t* data = stbi_load(filepath.c_str(), &width, &height, &channels, 4);
    if (data) {
        auto image = std::make_shared<Image>(width, height, BitDepth::Bit8, ChannelLayout::RGBA);
        std::memcpy(image->GetData(), data, width * height * 4);
        stbi_image_free(data);
        return image;
    }
    
    return nullptr;
}

Image::Image(const ImageSpec& spec)
    : m_Spec(spec)
{
    AllocateData();
}

Image::Image(uint32_t width, uint32_t height, BitDepth depth, ChannelLayout channels)
{
    m_Spec.width = width;
    m_Spec.height = height;
    m_Spec.bitDepth = depth;
    m_Spec.channels = channels;
    AllocateData();
}

Image::~Image() = default;

void Image::AllocateData() {
    uint64_t size = GetDataSize();
    m_Data.resize(size);
    std::fill(m_Data.begin(), m_Data.end(), 0);
    m_TextureDirty = true;
}

uint32_t Image::GetChannelCount() const {
    switch (m_Spec.channels) {
        case ChannelLayout::Grayscale: return 1;
        case ChannelLayout::GrayscaleAlpha: return 2;
        case ChannelLayout::RGB: return 3;
        case ChannelLayout::RGBA: return 4;
    }
    return 4;
}

uint32_t Image::GetBytesPerPixel() const {
    uint32_t channels = GetChannelCount();
    switch (m_Spec.bitDepth) {
        case BitDepth::Bit8: return channels;
        case BitDepth::Bit16: return channels * 2;
        case BitDepth::Bit32Float: return channels * 4;
    }
    return channels;
}

uint64_t Image::GetDataSize() const {
    return static_cast<uint64_t>(m_Spec.width) * m_Spec.height * GetBytesPerPixel();
}

glm::vec4 Image::GetPixel(uint32_t x, uint32_t y) const {
    if (x >= m_Spec.width || y >= m_Spec.height) {
        return glm::vec4(0.0f);
    }
    
    uint32_t channels = GetChannelCount();
    uint64_t index = (static_cast<uint64_t>(y) * m_Spec.width + x) * channels;
    
    glm::vec4 result(0.0f, 0.0f, 0.0f, 1.0f);
    
    switch (m_Spec.bitDepth) {
        case BitDepth::Bit8: {
            const uint8_t* ptr = m_Data.data() + index;
            for (uint32_t i = 0; i < channels; i++) {
                result[i] = ptr[i] / 255.0f;
            }
            break;
        }
        case BitDepth::Bit16: {
            const uint16_t* ptr = reinterpret_cast<const uint16_t*>(m_Data.data()) + index;
            for (uint32_t i = 0; i < channels; i++) {
                result[i] = ptr[i] / 65535.0f;
            }
            break;
        }
        case BitDepth::Bit32Float: {
            const float* ptr = reinterpret_cast<const float*>(m_Data.data()) + index;
            for (uint32_t i = 0; i < channels; i++) {
                result[i] = ptr[i];
            }
            break;
        }
    }
    
    return result;
}

void Image::SetPixel(uint32_t x, uint32_t y, const glm::vec4& color) {
    if (x >= m_Spec.width || y >= m_Spec.height) {
        return;
    }
    
    uint32_t channels = GetChannelCount();
    uint64_t index = (static_cast<uint64_t>(y) * m_Spec.width + x) * channels;
    
    switch (m_Spec.bitDepth) {
        case BitDepth::Bit8: {
            uint8_t* ptr = m_Data.data() + index;
            for (uint32_t i = 0; i < channels; i++) {
                ptr[i] = static_cast<uint8_t>(std::clamp(color[i] * 255.0f, 0.0f, 255.0f));
            }
            break;
        }
        case BitDepth::Bit16: {
            uint16_t* ptr = reinterpret_cast<uint16_t*>(m_Data.data()) + index;
            for (uint32_t i = 0; i < channels; i++) {
                ptr[i] = static_cast<uint16_t>(std::clamp(color[i] * 65535.0f, 0.0f, 65535.0f));
            }
            break;
        }
        case BitDepth::Bit32Float: {
            float* ptr = reinterpret_cast<float*>(m_Data.data()) + index;
            for (uint32_t i = 0; i < channels; i++) {
                ptr[i] = color[i];
            }
            break;
        }
    }
    
    m_TextureDirty = true;
}

void Image::Clear(const glm::vec4& color) {
    for (uint32_t y = 0; y < m_Spec.height; y++) {
        for (uint32_t x = 0; x < m_Spec.width; x++) {
            SetPixel(x, y, color);
        }
    }
    m_TextureDirty = true;
}

void Image::FillRect(uint32_t x, uint32_t y, uint32_t width, uint32_t height, const glm::vec4& color) {
    uint32_t endX = std::min(x + width, m_Spec.width);
    uint32_t endY = std::min(y + height, m_Spec.height);
    
    for (uint32_t py = y; py < endY; py++) {
        for (uint32_t px = x; px < endX; px++) {
            SetPixel(px, py, color);
        }
    }
    m_TextureDirty = true;
}

std::shared_ptr<Image> Image::Clone() const {
    auto clone = std::make_shared<Image>(m_Spec);
    std::memcpy(clone->GetData(), m_Data.data(), m_Data.size());
    return clone;
}

void Image::FlipHorizontal() {
    uint32_t bytesPerPixel = GetBytesPerPixel();
    std::vector<uint8_t> temp(bytesPerPixel);
    
    for (uint32_t y = 0; y < m_Spec.height; y++) {
        for (uint32_t x = 0; x < m_Spec.width / 2; x++) {
            uint64_t leftIndex = (static_cast<uint64_t>(y) * m_Spec.width + x) * bytesPerPixel;
            uint64_t rightIndex = (static_cast<uint64_t>(y) * m_Spec.width + (m_Spec.width - 1 - x)) * bytesPerPixel;
            
            std::memcpy(temp.data(), m_Data.data() + leftIndex, bytesPerPixel);
            std::memcpy(m_Data.data() + leftIndex, m_Data.data() + rightIndex, bytesPerPixel);
            std::memcpy(m_Data.data() + rightIndex, temp.data(), bytesPerPixel);
        }
    }
    m_TextureDirty = true;
}

void Image::FlipVertical() {
    uint32_t rowSize = m_Spec.width * GetBytesPerPixel();
    std::vector<uint8_t> temp(rowSize);
    
    for (uint32_t y = 0; y < m_Spec.height / 2; y++) {
        uint64_t topIndex = static_cast<uint64_t>(y) * rowSize;
        uint64_t bottomIndex = static_cast<uint64_t>(m_Spec.height - 1 - y) * rowSize;
        
        std::memcpy(temp.data(), m_Data.data() + topIndex, rowSize);
        std::memcpy(m_Data.data() + topIndex, m_Data.data() + bottomIndex, rowSize);
        std::memcpy(m_Data.data() + bottomIndex, temp.data(), rowSize);
    }
    m_TextureDirty = true;
}

void Image::UploadToGPU() {
    if (!m_Texture || m_Texture->GetWidth() != m_Spec.width || m_Texture->GetHeight() != m_Spec.height) {
        TextureSpecification texSpec;
        texSpec.width = m_Spec.width;
        texSpec.height = m_Spec.height;
        
        switch (m_Spec.bitDepth) {
            case BitDepth::Bit8:
                texSpec.format = TextureFormat::RGBA8;
                break;
            case BitDepth::Bit16:
                texSpec.format = TextureFormat::RGBA16;
                break;
            case BitDepth::Bit32Float:
                texSpec.format = TextureFormat::RGBA32F;
                break;
        }
        
        m_Texture = std::make_shared<Texture>(texSpec);
    }
    
    m_Texture->SetData(m_Data.data(), static_cast<uint32_t>(m_Data.size()));
    m_TextureDirty = false;
}

void Image::DownloadFromGPU() {
    if (m_Texture) {
        m_Texture->GetData(m_Data.data(), static_cast<uint32_t>(m_Data.size()));
    }
}

bool Image::Save(const std::string& filepath) const {
    std::string ext = filepath.substr(filepath.find_last_of('.') + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    std::vector<uint8_t> saveData;
    
    if (ext == "hdr") {
        std::vector<float> floatData(m_Spec.width * m_Spec.height * 3);
        for (uint32_t y = 0; y < m_Spec.height; y++) {
            for (uint32_t x = 0; x < m_Spec.width; x++) {
                glm::vec4 pixel = GetPixel(x, y);
                uint32_t idx = (y * m_Spec.width + x) * 3;
                floatData[idx] = pixel.r;
                floatData[idx + 1] = pixel.g;
                floatData[idx + 2] = pixel.b;
            }
        }
        return stbi_write_hdr(filepath.c_str(), m_Spec.width, m_Spec.height, 3, floatData.data()) != 0;
    }
    
    saveData.resize(m_Spec.width * m_Spec.height * 4);
    for (uint32_t y = 0; y < m_Spec.height; y++) {
        for (uint32_t x = 0; x < m_Spec.width; x++) {
            glm::vec4 pixel = GetPixel(x, y);
            uint32_t idx = (y * m_Spec.width + x) * 4;
            saveData[idx] = static_cast<uint8_t>(std::clamp(pixel.r * 255.0f, 0.0f, 255.0f));
            saveData[idx + 1] = static_cast<uint8_t>(std::clamp(pixel.g * 255.0f, 0.0f, 255.0f));
            saveData[idx + 2] = static_cast<uint8_t>(std::clamp(pixel.b * 255.0f, 0.0f, 255.0f));
            saveData[idx + 3] = static_cast<uint8_t>(std::clamp(pixel.a * 255.0f, 0.0f, 255.0f));
        }
    }
    
    if (ext == "png") {
        return stbi_write_png(filepath.c_str(), m_Spec.width, m_Spec.height, 4, saveData.data(), m_Spec.width * 4) != 0;
    } else if (ext == "jpg" || ext == "jpeg") {
        return stbi_write_jpg(filepath.c_str(), m_Spec.width, m_Spec.height, 4, saveData.data(), 95) != 0;
    } else if (ext == "bmp") {
        return stbi_write_bmp(filepath.c_str(), m_Spec.width, m_Spec.height, 4, saveData.data()) != 0;
    } else if (ext == "tga") {
        return stbi_write_tga(filepath.c_str(), m_Spec.width, m_Spec.height, 4, saveData.data()) != 0;
    }
    
    return false;
}

} // namespace ProImageEditor
