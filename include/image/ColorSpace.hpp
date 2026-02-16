#pragma once

#include <glm/glm.hpp>
#include <string>
#include <memory>

namespace ProImageEditor {

enum class ColorSpaceType {
    sRGB,
    LinearSRGB,
    AdobeRGB,
    ProPhotoRGB,
    DCI_P3,
    Rec2020,
    ACES,
    Linear
};

struct ColorSpaceInfo {
    std::string name;
    glm::mat3 toXYZ;
    glm::mat3 fromXYZ;
    float gamma;
    bool hasTransferFunction;
};

class ColorSpace {
public:
    static const ColorSpaceInfo& GetInfo(ColorSpaceType type);
    static glm::mat3 GetConversionMatrix(ColorSpaceType from, ColorSpaceType to);
    
    // Transfer functions
    static float SRGBToLinear(float value);
    static float LinearToSRGB(float value);
    static glm::vec3 SRGBToLinear(const glm::vec3& color);
    static glm::vec3 LinearToSRGB(const glm::vec3& color);
    
    static float GammaToLinear(float value, float gamma);
    static float LinearToGamma(float value, float gamma);
    
    // Color space conversions
    static glm::vec3 Convert(const glm::vec3& color, ColorSpaceType from, ColorSpaceType to);
    
    // XYZ conversions
    static glm::vec3 ToXYZ(const glm::vec3& color, ColorSpaceType space);
    static glm::vec3 FromXYZ(const glm::vec3& xyz, ColorSpaceType space);
    
    // Lab conversions (using D50 illuminant)
    static glm::vec3 XYZToLab(const glm::vec3& xyz);
    static glm::vec3 LabToXYZ(const glm::vec3& lab);
    
    static glm::vec3 RGBToLab(const glm::vec3& rgb, ColorSpaceType space);
    static glm::vec3 LabToRGB(const glm::vec3& lab, ColorSpaceType space);
    
    // HSL/HSV conversions
    static glm::vec3 RGBToHSL(const glm::vec3& rgb);
    static glm::vec3 HSLToRGB(const glm::vec3& hsl);
    static glm::vec3 RGBToHSV(const glm::vec3& rgb);
    static glm::vec3 HSVToRGB(const glm::vec3& hsv);
    
    // LCH conversions (polar Lab)
    static glm::vec3 LabToLCH(const glm::vec3& lab);
    static glm::vec3 LCHToLab(const glm::vec3& lch);
};

// Color utilities
class ColorUtils {
public:
    static float Luminance(const glm::vec3& rgb);
    static float PerceivedBrightness(const glm::vec3& rgb);
    static glm::vec3 Desaturate(const glm::vec3& rgb, float amount);
    static glm::vec3 AdjustSaturation(const glm::vec3& rgb, float amount);
    static glm::vec3 AdjustBrightness(const glm::vec3& rgb, float amount);
    static glm::vec3 AdjustContrast(const glm::vec3& rgb, float amount);
    static glm::vec3 AdjustGamma(const glm::vec3& rgb, float gamma);
    static glm::vec3 AdjustHue(const glm::vec3& rgb, float degrees);
    static glm::vec3 Temperature(const glm::vec3& rgb, float temp);
    static glm::vec3 Tint(const glm::vec3& rgb, float tint);
    
    // Blend colors
    static glm::vec4 BlendPremultiplied(const glm::vec4& bottom, const glm::vec4& top);
    static glm::vec4 BlendStraight(const glm::vec4& bottom, const glm::vec4& top);
};

} // namespace ProImageEditor