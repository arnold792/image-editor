#pragma once

#include <vector>
#include <memory>
#include <cstdint>

namespace ProImageEditor {

class Image;

class Histogram {
public:
    enum class Channel {
        Red,
        Green,
        Blue,
        Luminance
    };
    
    struct Statistics {
        float minR, maxR, meanR, stdDevR;
        float minG, maxG, meanG, stdDevG;
        float minB, maxB, meanB, stdDevB;
        float minL, maxL, meanL, stdDevL;
    };
    
    Histogram(uint32_t bins = 256);
    
    void Calculate(const Image& image);
    void Reset();
    
    const std::vector<uint32_t>& GetChannel(Channel channel) const;
    std::vector<float> GetNormalizedChannel(Channel channel) const;
    
    const Statistics& GetStatistics() const { return m_Stats; }
    uint32_t GetBinCount() const { return m_Bins; }
    uint32_t GetMaxCount() const { return m_MaxCount; }

private:
    void CalculateStatistics(const Image& image);
    
    uint32_t m_Bins;
    std::vector<uint32_t> m_Red;
    std::vector<uint32_t> m_Green;
    std::vector<uint32_t> m_Blue;
    std::vector<uint32_t> m_Luminance;
    uint32_t m_MaxCount;
    Statistics m_Stats;
};

} // namespace ProImageEditor
