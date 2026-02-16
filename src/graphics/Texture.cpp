#include "graphics/Texture.hpp"
#include <glad/glad.h>
#include <iostream>

namespace ProImageEditor {

std::shared_ptr<Texture> Texture::Create(const TextureSpecification& spec) {
    return std::make_shared<Texture>(spec);
}

Texture::Texture(const TextureSpecification& spec)
    : m_Specification(spec)
{
    CreateTexture();
}

Texture::~Texture() {
    if (m_TextureID) {
        glDeleteTextures(1, &m_TextureID);
    }
}

void Texture::CreateTexture() {
    glGenTextures(1, &m_TextureID);
    glBindTexture(GL_TEXTURE_2D, m_TextureID);
    
    GLenum internalFormat = GetGLInternalFormat();
    GLenum format = GetGLFormat();
    GLenum type = GetGLType();
    
    // Use glTexImage2D instead of glTexStorage2D for compatibility
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, 
                 m_Specification.width, m_Specification.height,
                 0, format, type, nullptr);
    
    // Set texture parameters
    GLenum minFilter, magFilter;
    switch (m_Specification.minFilter) {
        case TextureFilter::Nearest: minFilter = GL_NEAREST; break;
        case TextureFilter::Linear: minFilter = GL_LINEAR; break;
        case TextureFilter::NearestMipmapNearest: minFilter = GL_NEAREST_MIPMAP_NEAREST; break;
        case TextureFilter::LinearMipmapNearest: minFilter = GL_LINEAR_MIPMAP_NEAREST; break;
        case TextureFilter::NearestMipmapLinear: minFilter = GL_NEAREST_MIPMAP_LINEAR; break;
        case TextureFilter::LinearMipmapLinear: minFilter = GL_LINEAR_MIPMAP_LINEAR; break;
        default: minFilter = GL_LINEAR;
    }
    
    magFilter = (m_Specification.magFilter == TextureFilter::Nearest) ? GL_NEAREST : GL_LINEAR;
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter);
    
    GLenum wrapS, wrapT;
    switch (m_Specification.wrapS) {
        case TextureWrap::Repeat: wrapS = GL_REPEAT; break;
        case TextureWrap::MirroredRepeat: wrapS = GL_MIRRORED_REPEAT; break;
        case TextureWrap::ClampToEdge: wrapS = GL_CLAMP_TO_EDGE; break;
        case TextureWrap::ClampToBorder: wrapS = GL_CLAMP_TO_BORDER; break;
        default: wrapS = GL_CLAMP_TO_EDGE;
    }
    
    switch (m_Specification.wrapT) {
        case TextureWrap::Repeat: wrapT = GL_REPEAT; break;
        case TextureWrap::MirroredRepeat: wrapT = GL_MIRRORED_REPEAT; break;
        case TextureWrap::ClampToEdge: wrapT = GL_CLAMP_TO_EDGE; break;
        case TextureWrap::ClampToBorder: wrapT = GL_CLAMP_TO_BORDER; break;
        default: wrapT = GL_CLAMP_TO_EDGE;
    }
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapS);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapT);
    
    glBindTexture(GL_TEXTURE_2D, 0);
}

uint32_t Texture::GetGLInternalFormat() const {
    switch (m_Specification.format) {
        case TextureFormat::R8: return GL_R8;
        case TextureFormat::RG8: return GL_RG8;
        case TextureFormat::RGB8: return GL_RGB8;
        case TextureFormat::RGBA8: return GL_RGBA8;
        case TextureFormat::R16: return GL_R16;
        case TextureFormat::RG16: return GL_RG16;
        case TextureFormat::RGB16: return GL_RGB16;
        case TextureFormat::RGBA16: return GL_RGBA16;
        case TextureFormat::R16F: return GL_R16F;
        case TextureFormat::RG16F: return GL_RG16F;
        case TextureFormat::RGB16F: return GL_RGB16F;
        case TextureFormat::RGBA16F: return GL_RGBA16F;
        case TextureFormat::R32F: return GL_R32F;
        case TextureFormat::RG32F: return GL_RG32F;
        case TextureFormat::RGB32F: return GL_RGB32F;
        case TextureFormat::RGBA32F: return GL_RGBA32F;
        default: return GL_RGBA8;
    }
}

uint32_t Texture::GetGLFormat() const {
    switch (m_Specification.format) {
        case TextureFormat::R8:
        case TextureFormat::R16:
        case TextureFormat::R16F:
        case TextureFormat::R32F:
            return GL_RED;
        
        case TextureFormat::RG8:
        case TextureFormat::RG16:
        case TextureFormat::RG16F:
        case TextureFormat::RG32F:
            return GL_RG;
        
        case TextureFormat::RGB8:
        case TextureFormat::RGB16:
        case TextureFormat::RGB16F:
        case TextureFormat::RGB32F:
            return GL_RGB;
        
        case TextureFormat::RGBA8:
        case TextureFormat::RGBA16:
        case TextureFormat::RGBA16F:
        case TextureFormat::RGBA32F:
            return GL_RGBA;
        
        default:
            return GL_RGBA;
    }
}

uint32_t Texture::GetGLType() const {
    switch (m_Specification.format) {
        case TextureFormat::R8:
        case TextureFormat::RG8:
        case TextureFormat::RGB8:
        case TextureFormat::RGBA8:
            return GL_UNSIGNED_BYTE;
        
        case TextureFormat::R16:
        case TextureFormat::RG16:
        case TextureFormat::RGB16:
        case TextureFormat::RGBA16:
            return GL_UNSIGNED_SHORT;
        
        case TextureFormat::R16F:
        case TextureFormat::RG16F:
        case TextureFormat::RGB16F:
        case TextureFormat::RGBA16F:
        case TextureFormat::R32F:
        case TextureFormat::RG32F:
        case TextureFormat::RGB32F:
        case TextureFormat::RGBA32F:
            return GL_FLOAT;
        
        default:
            return GL_UNSIGNED_BYTE;
    }
}

void Texture::Bind(uint32_t slot) const {
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, m_TextureID);
}

void Texture::Unbind() const {
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::SetData(const void* data, uint32_t size) {
    glBindTexture(GL_TEXTURE_2D, m_TextureID);
    
    GLenum format = GetGLFormat();
    GLenum type = GetGLType();
    
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0,
                    m_Specification.width, m_Specification.height,
                    format, type, data);
    
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::GetData(void* outData, uint32_t size) const {
    glBindTexture(GL_TEXTURE_2D, m_TextureID);
    GLenum format = const_cast<Texture*>(this)->GetGLFormat();
    GLenum type = const_cast<Texture*>(this)->GetGLType();
    glGetTexImage(GL_TEXTURE_2D, 0, format, type, outData);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::GenerateMipmaps() {
    // Mipmaps not required for basic operation
}

uint32_t Texture::GetChannelCount() const {
    switch (m_Specification.format) {
        case TextureFormat::R8:
        case TextureFormat::R16:
        case TextureFormat::R16F:
        case TextureFormat::R32F:
            return 1;
        
        case TextureFormat::RG8:
        case TextureFormat::RG16:
        case TextureFormat::RG16F:
        case TextureFormat::RG32F:
            return 2;
        
        case TextureFormat::RGB8:
        case TextureFormat::RGB16:
        case TextureFormat::RGB16F:
        case TextureFormat::RGB32F:
            return 3;
        
        case TextureFormat::RGBA8:
        case TextureFormat::RGBA16:
        case TextureFormat::RGBA16F:
        case TextureFormat::RGBA32F:
            return 4;
        
        default:
            return 4;
    }
}

uint32_t Texture::GetBytesPerPixel() const {
    uint32_t channels = GetChannelCount();
    
    switch (m_Specification.format) {
        case TextureFormat::R8:
        case TextureFormat::RG8:
        case TextureFormat::RGB8:
        case TextureFormat::RGBA8:
            return channels;
        
        case TextureFormat::R16:
        case TextureFormat::RG16:
        case TextureFormat::RGB16:
        case TextureFormat::RGBA16:
        case TextureFormat::R16F:
        case TextureFormat::RG16F:
        case TextureFormat::RGB16F:
        case TextureFormat::RGBA16F:
            return channels * 2;
        
        case TextureFormat::R32F:
        case TextureFormat::RG32F:
        case TextureFormat::RGB32F:
        case TextureFormat::RGBA32F:
            return channels * 4;
        
        default:
            return channels;
    }
}

uint64_t Texture::GetMemorySize() const {
    return static_cast<uint64_t>(m_Specification.width) * 
           m_Specification.height * 
           GetBytesPerPixel();
}

} // namespace ProImageEditor
