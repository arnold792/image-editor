#pragma once

#include <string>
#include <memory>
#include <vector>
#include <variant>
#include <functional>
#include <glm/glm.hpp>
#include "graphics/Shader.hpp"
#include "graphics/Framebuffer.hpp"
#include "graphics/Texture.hpp"

namespace ProImageEditor {

enum class FilterParameterType {
    Float,
    Int,
    Bool,
    Vec2,
    Vec3,
    Vec4,
    Color,
    Enum,
    Curve,
    Gradient
};

struct FilterParameter {
    std::string name;
    std::string displayName;
    FilterParameterType type;
    
    std::variant<float, int, bool, glm::vec2, glm::vec3, glm::vec4> value;
    std::variant<float, int, bool, glm::vec2, glm::vec3, glm::vec4> defaultValue;
    std::variant<float, int, glm::vec2, glm::vec3, glm::vec4> minValue;
    std::variant<float, int, glm::vec2, glm::vec3, glm::vec4> maxValue;
    
    std::vector<std::string> enumOptions;
    
    template<typename T>
    T GetValue() const { return std::get<T>(value); }
    
    template<typename T>
    void SetValue(T val) { value = val; }
};

class Filter : public std::enable_shared_from_this<Filter> {
public:
    using Ptr = std::shared_ptr<Filter>;
    using ProcessCallback = std::function<void(std::shared_ptr<Texture>, std::shared_ptr<Framebuffer>)>;
    
    Filter(const std::string& name, const std::string& category = "General");
    virtual ~Filter() = default;
    
    const std::string& GetName() const { return m_Name; }
    const std::string& GetCategory() const { return m_Category; }
    
    // Parameters
    void AddParameter(const FilterParameter& param);
    FilterParameter* GetParameter(const std::string& name);
    const FilterParameter* GetParameter(const std::string& name) const;
    const std::vector<FilterParameter>& GetParameters() const { return m_Parameters; }
    
    void SetParameterValue(const std::string& name, const std::variant<float, int, bool, glm::vec2, glm::vec3, glm::vec4>& value);
    void ResetParameters();
    
    // Processing
    virtual void Apply(std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output);
    virtual void ApplyInPlace(std::shared_ptr<Framebuffer> buffer);
    
    // Multi-pass filters
    virtual int GetPassCount() const { return 1; }
    virtual void ApplyPass(int passIndex, std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output);
    
    // Shader access
    std::shared_ptr<Shader> GetShader() const { return m_Shader; }
    void SetShader(std::shared_ptr<Shader> shader) { m_Shader = shader; }
    
    // Preview
    virtual std::shared_ptr<Texture> GetPreview(std::shared_ptr<Texture> input, int maxSize = 256);
    
    // Enabled state
    bool IsEnabled() const { return m_Enabled; }
    void SetEnabled(bool enabled) { m_Enabled = enabled; }
    
    // UI
    virtual void RenderUI();
    
    // Serialization
    virtual void Serialize(class Serializer& serializer) const;
    virtual void Deserialize(class Deserializer& deserializer);

protected:
    virtual void SetShaderUniforms();
    void EnsureFramebuffer(uint32_t width, uint32_t height);
    
    std::string m_Name;
    std::string m_Category;
    std::vector<FilterParameter> m_Parameters;
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_InternalBuffer;
    bool m_Enabled = true;
};

// Specific filter implementations
class GaussianBlurFilter : public Filter {
public:
    GaussianBlurFilter();
    void Apply(std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output) override;
    int GetPassCount() const override { return 2; }
    void ApplyPass(int passIndex, std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output) override;

private:
    std::vector<float> CalculateKernel(float sigma);
    std::shared_ptr<Shader> m_HorizontalShader;
    std::shared_ptr<Shader> m_VerticalShader;
    std::shared_ptr<Framebuffer> m_TempBuffer;
};

class UnsharpMaskFilter : public Filter {
public:
    UnsharpMaskFilter();
    void Apply(std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output) override;

private:
    std::shared_ptr<GaussianBlurFilter> m_BlurFilter;
};

class ColorGradingFilter : public Filter {
public:
    ColorGradingFilter();
    void Apply(std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output) override;
    void RenderUI() override;

private:
    std::shared_ptr<Texture> m_LUTTexture;
};

class ToneMappingFilter : public Filter {
public:
    enum class Algorithm {
        Reinhard,
        ACES,
        Uncharted2,
        AgX,
        Exposure
    };
    
    ToneMappingFilter();
    void Apply(std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output) override;
    void RenderUI() override;

private:
    Algorithm m_Algorithm = Algorithm::ACES;
};

class ChromaticAberrationFilter : public Filter {
public:
    ChromaticAberrationFilter();
    void Apply(std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output) override;
};

class VignetteFilter : public Filter {
public:
    VignetteFilter();
    void Apply(std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output) override;
};

class FilmGrainFilter : public Filter {
public:
    FilmGrainFilter();
    void Apply(std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output) override;

private:
    std::shared_ptr<Texture> m_NoiseTexture;
};

// Filter factory
class FilterFactory {
public:
    static FilterFactory& Get();
    
    void Register(const std::string& name, const std::string& category, 
                  std::function<Filter::Ptr()> factory);
    Filter::Ptr Create(const std::string& name);
    
    std::vector<std::string> GetFilterNames() const;
    std::vector<std::string> GetFilterNamesInCategory(const std::string& category) const;
    std::vector<std::string> GetCategories() const;

private:
    struct FilterInfo {
        std::string category;
        std::function<Filter::Ptr()> factory;
    };
    std::unordered_map<std::string, FilterInfo> m_Factories;
};

} // namespace ProImageEditor