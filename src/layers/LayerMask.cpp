#include "layers/LayerMask.hpp"
#include "image/Image.hpp"
#include "graphics/Texture.hpp"

namespace ProImageEditor {

LayerMask::LayerMask(uint32_t width, uint32_t height, bool fillWhite)
    : m_Width(width)
    , m_Height(height)
{
    m_MaskImage = std::make_shared<Image>(width, height, BitDepth::Bit8, ChannelLayout::Grayscale);
    
    if (fillWhite) {
        m_MaskImage->Clear(glm::vec4(1.0f));
    } else {
        m_MaskImage->Clear(glm::vec4(0.0f));
    }
    
    TextureSpecification spec;
    spec.width = width;
    spec.height = height;
    spec.format = TextureFormat::R8;
    m_MaskTexture = std::make_shared<Texture>(spec);
}

LayerMask::~LayerMask() = default;

void LayerMask::Invert() {
    for (uint32_t y = 0; y < m_Height; y++) {
        for (uint32_t x = 0; x < m_Width; x++) {
            glm::vec4 pixel = m_MaskImage->GetPixel(x, y);
            pixel.r = 1.0f - pixel.r;
            m_MaskImage->SetPixel(x, y, pixel);
        }
    }
    m_MaskImage->InvalidateGPU();
}

void LayerMask::Clear(bool white) {
    float value = white ? 1.0f : 0.0f;
    m_MaskImage->Clear(glm::vec4(value));
}

} // namespace ProImageEditor
