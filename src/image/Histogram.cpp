#include "image/Histogram.hpp"
#include "image/Image.hpp"
#include "image/ColorSpace.hpp"
#include <algorithm>
#include <cmath>

namespace ProImageEditor {

Histogram::Histogram(uint32_t bins)
    : m_Bins(bins)
    , m_Red(bins, 0)
    , m_Green(bins, 0)
    , m_Blue(bins, 0)
    , m_Luminance(bins, 0)
{
}

void Histogram::Calculate(const Image& image) {
    Reset();
    
    uint32_t width = image.GetWidth();
    uint32_t height = image.GetHeight();
    
    m_MaxCount = 0;
    
    for (uint32_t y = 0; y < height; y++) {
        for (uint32_t x = 0; x < width; x++) {
            glm::vec4 pixel = image.GetPixel(x, y);
            
            // Calculate bin indices
            uint32_t rBin = static_cast<uint32_t>(std::clamp(pixel.r, 0.0f, 1.0f) * (m_Bins - 1));
            uint32_t gBin = static_cast<uint32_t>(std::clamp(pixel.g, 0.0f, 1.0f) * (m_Bins - 1));
            uint32_t bBin = static_cast<uint32_t>(std::clamp(pixel.b, 0.0f, 1.0f) * (m_Bins - 1));
            
            float lum = ColorUtils::Luminance(glm::vec3(pixel));
            uint32_t lumBin = static_cast<uint32_t>(std::clamp(lum, 0.0f, 1.0f) * (m_Bins - 1));
            
            m_Red[rBin]++;
            m_Green[gBin]++;
            m_Blue[bBin]++;
            m_Luminance[lumBin]++;
            
            uint32_t maxVal = std::max({m_Red[rBin], m_Green[gBin], m_Blue[bBin], m_Luminance[lumBin]});
            m_MaxCount = std::max(m_MaxCount, maxVal);
        }
    }
    
    // Calculate statistics
    CalculateStatistics(image);
}

void Histogram::CalculateStatistics(const Image& image) {
    using Channel = Histogram::Channel;
    uint32_t width = image.GetWidth();
    uint32_t height = image.GetHeight();
    uint32_t totalPixels = width * height;
    
    double sumR = 0, sumG = 0, sumB = 0, sumL = 0;
    double sumR2 = 0, sumG2 = 0, sumB2 = 0, sumL2 = 0;
    
    m_Stats.minR = m_Stats.minG = m_Stats.minB = m_Stats.minL = 1.0f;
    m_Stats.maxR = m_Stats.maxG = m_Stats.maxB = m_Stats.maxL = 0.0f;
    
    for (uint32_t y = 0; y < height; y++) {
        for (uint32_t x = 0; x < width; x++) {
            glm::vec4 pixel = image.GetPixel(x, y);
            float lum = ColorUtils::Luminance(glm::vec3(pixel));
            
            sumR += pixel.r; sumR2 += pixel.r * pixel.r;
            sumG += pixel.g; sumG2 += pixel.g * pixel.g;
            sumB += pixel.b; sumB2 += pixel.b * pixel.b;
            sumL += lum; sumL2 += lum * lum;
            
            m_Stats.minR = std::min(m_Stats.minR, pixel.r);
            m_Stats.maxR = std::max(m_Stats.maxR, pixel.r);
            m_Stats.minG = std::min(m_Stats.minG, pixel.g);
            m_Stats.maxG = std::max(m_Stats.maxG, pixel.g);
            m_Stats.minB = std::min(m_Stats.minB, pixel.b);
            m_Stats.maxB = std::max(m_Stats.maxB, pixel.b);
            m_Stats.minL = std::min(m_Stats.minL, lum);
            m_Stats.maxL = std::max(m_Stats.maxL, lum);
        }
    }
    
    m_Stats.meanR = static_cast<float>(sumR / totalPixels);
    m_Stats.meanG = static_cast<float>(sumG / totalPixels);
    m_Stats.meanB = static_cast<float>(sumB / totalPixels);
    m_Stats.meanL = static_cast<float>(sumL / totalPixels);
    
    m_Stats.stdDevR = static_cast<float>(std::sqrt(sumR2 / totalPixels - m_Stats.meanR * m_Stats.meanR));
    m_Stats.stdDevG = static_cast<float>(std::sqrt(sumG2 / totalPixels - m_Stats.meanG * m_Stats.meanG));
    m_Stats.stdDevB = static_cast<float>(std::sqrt(sumB2 / totalPixels - m_Stats.meanB * m_Stats.meanB));
    m_Stats.stdDevL = static_cast<float>(std::sqrt(sumL2 / totalPixels - m_Stats.meanL * m_Stats.meanL));
}

void Histogram::Reset() {
    std::fill(m_Red.begin(), m_Red.end(), 0);
    std::fill(m_Green.begin(), m_Green.end(), 0);
    std::fill(m_Blue.begin(), m_Blue.end(), 0);
    std::fill(m_Luminance.begin(), m_Luminance.end(), 0);
    m_MaxCount = 0;
}

std::vector<float> Histogram::GetNormalizedChannel(Histogram::Channel channel) const {
    const std::vector<uint32_t>* data = nullptr;
    
    switch (channel) {
        case Channel::Red: data = &m_Red; break;
        case Channel::Green: data = &m_Green; break;
        case Channel::Blue: data = &m_Blue; break;
        case Channel::Luminance: data = &m_Luminance; break;
    }
    
    std::vector<float> normalized(m_Bins);
    float maxVal = static_cast<float>(m_MaxCount);
    
    for (uint32_t i = 0; i < m_Bins; i++) {
        normalized[i] = maxVal > 0 ? (*data)[i] / maxVal : 0.0f;
    }
    
    return normalized;
}

} // namespace ProImageEditor
