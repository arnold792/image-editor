#pragma once

#include <string>
#include <vector>
#include <glm/glm.hpp>

namespace ProImageEditor {

enum class BlendMode {
    // Normal modes
    Normal,
    Dissolve,
    
    // Darken modes
    Darken,
    Multiply,
    ColorBurn,
    LinearBurn,
    DarkerColor,
    
    // Lighten modes
    Lighten,
    Screen,
    ColorDodge,
    LinearDodge,
    LighterColor,
    
    // Contrast modes
    Overlay,
    SoftLight,
    HardLight,
    VividLight,
    LinearLight,
    PinLight,
    HardMix,
    
    // Inversion modes
    Difference,
    Exclusion,
    Subtract,
    Divide,
    
    // Component modes
    Hue,
    Saturation,
    Color,
    Luminosity,
    
    // Additional modes
    Add,
    Reflect,
    Glow,
    Phoenix,
    
    COUNT
};

struct BlendModeInfo {
    BlendMode mode;
    std::string name;
    std::string category;
    std::string description;
};

class BlendModes {
public:
    static const std::vector<BlendModeInfo>& GetAllModes();
    static const BlendModeInfo& GetModeInfo(BlendMode mode);
    static std::string GetModeName(BlendMode mode);
    static BlendMode GetModeFromName(const std::string& name);
    
    // CPU blending (for previews or fallback)
    static glm::vec3 Blend(const glm::vec3& base, const glm::vec3& blend, BlendMode mode);
    static glm::vec4 BlendWithAlpha(const glm::vec4& base, const glm::vec4& blend, 
                                     BlendMode mode, float opacity = 1.0f);
    
    // Get GLSL code for blend mode
    static std::string GetGLSLFunction(BlendMode mode);
    static std::string GetGLSLBlendModeSwitch();
    
private:
    static glm::vec3 BlendNormal(const glm::vec3& base, const glm::vec3& blend);
    static glm::vec3 BlendMultiply(const glm::vec3& base, const glm::vec3& blend);
    static glm::vec3 BlendScreen(const glm::vec3& base, const glm::vec3& blend);
    static glm::vec3 BlendOverlay(const glm::vec3& base, const glm::vec3& blend);
    static glm::vec3 BlendSoftLight(const glm::vec3& base, const glm::vec3& blend);
    static glm::vec3 BlendHardLight(const glm::vec3& base, const glm::vec3& blend);
    static glm::vec3 BlendColorDodge(const glm::vec3& base, const glm::vec3& blend);
    static glm::vec3 BlendColorBurn(const glm::vec3& base, const glm::vec3& blend);
    static glm::vec3 BlendDifference(const glm::vec3& base, const glm::vec3& blend);
    static glm::vec3 BlendExclusion(const glm::vec3& base, const glm::vec3& blend);
    static glm::vec3 BlendHue(const glm::vec3& base, const glm::vec3& blend);
    static glm::vec3 BlendSaturation(const glm::vec3& base, const glm::vec3& blend);
    static glm::vec3 BlendColor(const glm::vec3& base, const glm::vec3& blend);
    static glm::vec3 BlendLuminosity(const glm::vec3& base, const glm::vec3& blend);
    // ... more blend functions
};

} // namespace ProImageEditor