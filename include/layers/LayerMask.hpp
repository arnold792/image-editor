#pragma once

#include <memory>
#include <glm/glm.hpp>

namespace ProImageEditor {

class Image;
class Texture;

class LayerMask {
public:
    LayerMask(uint32_t width, uint32_t height, bool fillWhite = true);
    ~LayerMask();
    
    std::shared_ptr<Image> GetImage() const { return m_MaskImage; }
    std::shared_ptr<Texture> GetTexture() const { return m_MaskTexture; }
    
    void Invert();
    void Clear(bool white = true);
    
    uint32_t GetWidth() const { return m_Width; }
    uint32_t GetHeight() const { return m_Height; }

private:
    uint32_t m_Width;
    uint32_t m_Height;
    std::shared_ptr<Image> m_MaskImage;
    std::shared_ptr<Texture> m_MaskTexture;
};

} // namespace ProImageEditor
