#include "layers/BlendModes.hpp"
#include "image/ColorSpace.hpp"
#include <algorithm>
#include <cmath>

namespace ProImageEditor {

static std::vector<BlendModeInfo> s_BlendModes = {
    { BlendMode::Normal, "Normal", "Normal", "Standard alpha blending" },
    { BlendMode::Dissolve, "Dissolve", "Normal", "Dithered transparency" },
    
    { BlendMode::Darken, "Darken", "Darken", "Keeps darker pixels" },
    { BlendMode::Multiply, "Multiply", "Darken", "Multiplies colors" },
    { BlendMode::ColorBurn, "Color Burn", "Darken", "Increases contrast to darken" },
    { BlendMode::LinearBurn, "Linear Burn", "Darken", "Adds colors then subtracts white" },
    
    { BlendMode::Lighten, "Lighten", "Lighten", "Keeps lighter pixels" },
    { BlendMode::Screen, "Screen", "Lighten", "Inverted multiply" },
    { BlendMode::ColorDodge, "Color Dodge", "Lighten", "Brightens to reflect blend color" },
    { BlendMode::LinearDodge, "Linear Dodge (Add)", "Lighten", "Adds colors together" },
    
    { BlendMode::Overlay, "Overlay", "Contrast", "Multiply or screen based on base" },
    { BlendMode::SoftLight, "Soft Light", "Contrast", "Soft light effect" },
    { BlendMode::HardLight, "Hard Light", "Contrast", "Hard light effect" },
    { BlendMode::VividLight, "Vivid Light", "Contrast", "Burns or dodges by increasing contrast" },
    { BlendMode::LinearLight, "Linear Light", "Contrast", "Burns or dodges by changing brightness" },
    { BlendMode::PinLight, "Pin Light", "Contrast", "Replaces depending on blend color" },
    { BlendMode::HardMix, "Hard Mix", "Contrast", "Reduces to basic colors" },
    
    { BlendMode::Difference, "Difference", "Inversion", "Subtracts darker from lighter" },
    { BlendMode::Exclusion, "Exclusion", "Inversion", "Similar to Difference with lower contrast" },
    { BlendMode::Subtract, "Subtract", "Inversion", "Subtracts blend from base" },
    { BlendMode::Divide, "Divide", "Inversion", "Divides base by blend" },
    
    { BlendMode::Hue, "Hue", "Component", "Uses hue of blend color" },
    { BlendMode::Saturation, "Saturation", "Component", "Uses saturation of blend color" },
    { BlendMode::Color, "Color", "Component", "Uses hue and saturation of blend color" },
    { BlendMode::Luminosity, "Luminosity", "Component", "Uses luminosity of blend color" },
};

const std::vector<BlendModeInfo>& BlendModes::GetAllModes() {
    return s_BlendModes;
}

const BlendModeInfo& BlendModes::GetModeInfo(BlendMode mode) {
    for (const auto& info : s_BlendModes) {
        if (info.mode == mode) {
            return info;
        }
    }
    return s_BlendModes[0];
}

std::string BlendModes::GetModeName(BlendMode mode) {
    return GetModeInfo(mode).name;
}

BlendMode BlendModes::GetModeFromName(const std::string& name) {
    for (const auto& info : s_BlendModes) {
        if (info.name == name) {
            return info.mode;
        }
    }
    return BlendMode::Normal;
}

glm::vec3 BlendModes::BlendNormal(const glm::vec3& base, const glm::vec3& blend) {
    return blend;
}

glm::vec3 BlendModes::BlendMultiply(const glm::vec3& base, const glm::vec3& blend) {
    return base * blend;
}

glm::vec3 BlendModes::BlendScreen(const glm::vec3& base, const glm::vec3& blend) {
    return glm::vec3(1.0f) - (glm::vec3(1.0f) - base) * (glm::vec3(1.0f) - blend);
}

glm::vec3 BlendModes::BlendOverlay(const glm::vec3& base, const glm::vec3& blend) {
    glm::vec3 result;
    for (int i = 0; i < 3; i++) {
        result[i] = base[i] < 0.5f 
            ? 2.0f * base[i] * blend[i]
            : 1.0f - 2.0f * (1.0f - base[i]) * (1.0f - blend[i]);
    }
    return result;
}

glm::vec3 BlendModes::BlendSoftLight(const glm::vec3& base, const glm::vec3& blend) {
    glm::vec3 result;
    for (int i = 0; i < 3; i++) {
        if (blend[i] < 0.5f) {
            result[i] = base[i] - (1.0f - 2.0f * blend[i]) * base[i] * (1.0f - base[i]);
        } else {
            float d = base[i] <= 0.25f 
                ? ((16.0f * base[i] - 12.0f) * base[i] + 4.0f) * base[i]
                : std::sqrt(base[i]);
            result[i] = base[i] + (2.0f * blend[i] - 1.0f) * (d - base[i]);
        }
    }
    return result;
}

glm::vec3 BlendModes::BlendHardLight(const glm::vec3& base, const glm::vec3& blend) {
    return BlendOverlay(blend, base);
}

glm::vec3 BlendModes::BlendColorDodge(const glm::vec3& base, const glm::vec3& blend) {
    glm::vec3 result;
    for (int i = 0; i < 3; i++) {
        result[i] = blend[i] >= 1.0f ? 1.0f : std::min(1.0f, base[i] / (1.0f - blend[i]));
    }
    return result;
}

glm::vec3 BlendModes::BlendColorBurn(const glm::vec3& base, const glm::vec3& blend) {
    glm::vec3 result;
    for (int i = 0; i < 3; i++) {
        result[i] = blend[i] <= 0.0f ? 0.0f : std::max(0.0f, 1.0f - (1.0f - base[i]) / blend[i]);
    }
    return result;
}

glm::vec3 BlendModes::BlendDifference(const glm::vec3& base, const glm::vec3& blend) {
    return glm::abs(base - blend);
}

glm::vec3 BlendModes::BlendExclusion(const glm::vec3& base, const glm::vec3& blend) {
    return base + blend - 2.0f * base * blend;
}

glm::vec3 BlendModes::BlendHue(const glm::vec3& base, const glm::vec3& blend) {
    glm::vec3 baseHSL = ColorSpace::RGBToHSL(base);
    glm::vec3 blendHSL = ColorSpace::RGBToHSL(blend);
    return ColorSpace::HSLToRGB(glm::vec3(blendHSL.x, baseHSL.y, baseHSL.z));
}

glm::vec3 BlendModes::BlendSaturation(const glm::vec3& base, const glm::vec3& blend) {
    glm::vec3 baseHSL = ColorSpace::RGBToHSL(base);
    glm::vec3 blendHSL = ColorSpace::RGBToHSL(blend);
    return ColorSpace::HSLToRGB(glm::vec3(baseHSL.x, blendHSL.y, baseHSL.z));
}

glm::vec3 BlendModes::BlendColor(const glm::vec3& base, const glm::vec3& blend) {
    glm::vec3 baseHSL = ColorSpace::RGBToHSL(base);
    glm::vec3 blendHSL = ColorSpace::RGBToHSL(blend);
    return ColorSpace::HSLToRGB(glm::vec3(blendHSL.x, blendHSL.y, baseHSL.z));
}

glm::vec3 BlendModes::BlendLuminosity(const glm::vec3& base, const glm::vec3& blend) {
    glm::vec3 baseHSL = ColorSpace::RGBToHSL(base);
    glm::vec3 blendHSL = ColorSpace::RGBToHSL(blend);
    return ColorSpace::HSLToRGB(glm::vec3(baseHSL.x, baseHSL.y, blendHSL.z));
}

glm::vec3 BlendModes::Blend(const glm::vec3& base, const glm::vec3& blend, BlendMode mode) {
    switch (mode) {
        case BlendMode::Normal: return BlendNormal(base, blend);
        case BlendMode::Multiply: return BlendMultiply(base, blend);
        case BlendMode::Screen: return BlendScreen(base, blend);
        case BlendMode::Overlay: return BlendOverlay(base, blend);
        case BlendMode::SoftLight: return BlendSoftLight(base, blend);
        case BlendMode::HardLight: return BlendHardLight(base, blend);
        case BlendMode::ColorDodge: return BlendColorDodge(base, blend);
        case BlendMode::ColorBurn: return BlendColorBurn(base, blend);
        case BlendMode::Darken: return glm::min(base, blend);
        case BlendMode::Lighten: return glm::max(base, blend);
        case BlendMode::Difference: return BlendDifference(base, blend);
        case BlendMode::Exclusion: return BlendExclusion(base, blend);
        case BlendMode::Hue: return BlendHue(base, blend);
        case BlendMode::Saturation: return BlendSaturation(base, blend);
        case BlendMode::Color: return BlendColor(base, blend);
        case BlendMode::Luminosity: return BlendLuminosity(base, blend);
        case BlendMode::LinearDodge: return glm::clamp(base + blend, 0.0f, 1.0f);
        case BlendMode::LinearBurn: return glm::clamp(base + blend - glm::vec3(1.0f), 0.0f, 1.0f);
        case BlendMode::Subtract: return glm::clamp(base - blend, 0.0f, 1.0f);
        case BlendMode::Divide: return glm::clamp(base / glm::max(blend, glm::vec3(0.0001f)), 0.0f, 1.0f);
        default: return blend;
    }
}

glm::vec4 BlendModes::BlendWithAlpha(const glm::vec4& base, const glm::vec4& blend, BlendMode mode, float opacity) {
    float blendAlpha = blend.a * opacity;
    
    if (blendAlpha < 0.0001f) {
        return base;
    }
    
    glm::vec3 blendedColor = Blend(glm::vec3(base), glm::vec3(blend), mode);
    
    float outAlpha = blendAlpha + base.a * (1.0f - blendAlpha);
    glm::vec3 outColor = (blendedColor * blendAlpha + glm::vec3(base) * base.a * (1.0f - blendAlpha)) / outAlpha;
    
    return glm::vec4(outColor, outAlpha);
}

std::string BlendModes::GetGLSLBlendModeSwitch() {
    return R"(
vec3 applyBlendMode(vec3 base, vec3 blend, int mode) {
    switch (mode) {
        case 0: return blend; // Normal
        case 1: return base * blend; // Multiply
        case 2: return 1.0 - (1.0 - base) * (1.0 - blend); // Screen
        case 3: return mix(2.0 * base * blend, 1.0 - 2.0 * (1.0 - base) * (1.0 - blend), step(0.5, base)); // Overlay
        case 4: return blendSoftLight(base, blend);
        case 5: return mix(2.0 * blend * base, 1.0 - 2.0 * (1.0 - blend) * (1.0 - base), step(0.5, blend)); // Hard Light
        case 6: return min(vec3(1.0), base / max(1.0 - blend, 0.0001)); // Color Dodge
        case 7: return 1.0 - min(vec3(1.0), (1.0 - base) / max(blend, 0.0001)); // Color Burn
        case 8: return min(base, blend); // Darken
        case 9: return max(base, blend); // Lighten
        case 10: return abs(base - blend); // Difference
        case 11: return base + blend - 2.0 * base * blend; // Exclusion
        default: return blend;
    }
}
)";
}

} // namespace ProImageEditor
