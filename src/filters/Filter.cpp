#include "filters/Filter.hpp"
#include "graphics/Renderer.hpp"
#include "graphics/ShaderLibrary.hpp"
#include <algorithm>

namespace ProImageEditor {

Filter::Filter(const std::string& name, const std::string& category)
    : m_Name(name)
    , m_Category(category)
{
}

void Filter::AddParameter(const FilterParameter& param) {
    m_Parameters.push_back(param);
}

FilterParameter* Filter::GetParameter(const std::string& name) {
    for (auto& param : m_Parameters) {
        if (param.name == name) {
            return &param;
        }
    }
    return nullptr;
}

const FilterParameter* Filter::GetParameter(const std::string& name) const {
    for (const auto& param : m_Parameters) {
        if (param.name == name) {
            return &param;
        }
    }
    return nullptr;
}

void Filter::SetParameterValue(const std::string& name, 
                               const std::variant<float, int, bool, glm::vec2, glm::vec3, glm::vec4>& value) {
    if (auto* param = GetParameter(name)) {
        param->value = value;
    }
}

void Filter::ResetParameters() {
    for (auto& param : m_Parameters) {
        param.value = param.defaultValue;
    }
}

void Filter::Apply(std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output) {
    if (!m_Shader || !m_Enabled) return;
    
    output->Bind();
    
    m_Shader->Bind();
    SetShaderUniforms();
    
    input->Bind(0);
    m_Shader->SetInt("u_Texture", 0);
    
    Renderer::Get().DrawFullscreenQuad(m_Shader);
    
    output->Unbind();
}

void Filter::ApplyInPlace(std::shared_ptr<Framebuffer> buffer) {
    EnsureFramebuffer(buffer->GetWidth(), buffer->GetHeight());
    
    // Copy to internal buffer
    m_InternalBuffer->Bind();
    auto shader = ShaderLibrary::Get().GetShader("Fullscreen");
    Renderer::Get().DrawFullscreenQuad(shader, buffer->GetColorTexture(0));
    m_InternalBuffer->Unbind();
    
    // Apply filter
    Apply(m_InternalBuffer->GetColorTexture(0), buffer);
}

void Filter::ApplyPass(int passIndex, std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output) {
    Apply(input, output);
}

std::shared_ptr<Texture> Filter::GetPreview(std::shared_ptr<Texture> input, int maxSize) {
    // Create a small preview
    uint32_t previewWidth = std::min(static_cast<uint32_t>(maxSize), input->GetWidth());
    uint32_t previewHeight = std::min(static_cast<uint32_t>(maxSize), input->GetHeight());
    
    // Maintain aspect ratio
    float aspect = static_cast<float>(input->GetWidth()) / input->GetHeight();
    if (aspect > 1.0f) {
        previewHeight = static_cast<uint32_t>(previewWidth / aspect);
    } else {
        previewWidth = static_cast<uint32_t>(previewHeight * aspect);
    }
    
    EnsureFramebuffer(previewWidth, previewHeight);
    Apply(input, m_InternalBuffer);
    
    return m_InternalBuffer->GetColorTexture(0);
}

void Filter::RenderUI() {
    // Default parameter UI - can be overridden
    // Uses ImGui (implementation in UI section)
}

void Filter::SetShaderUniforms() {
    if (!m_Shader) return;
    
    for (const auto& param : m_Parameters) {
        std::visit([&](auto&& val) {
            using T = std::decay_t<decltype(val)>;
            if constexpr (std::is_same_v<T, float>) {
                m_Shader->SetFloat("u_" + param.name, val);
            } else if constexpr (std::is_same_v<T, int>) {
                m_Shader->SetInt("u_" + param.name, val);
            } else if constexpr (std::is_same_v<T, bool>) {
                m_Shader->SetInt("u_" + param.name, val ? 1 : 0);
            } else if constexpr (std::is_same_v<T, glm::vec2>) {
                m_Shader->SetFloat2("u_" + param.name, val);
            } else if constexpr (std::is_same_v<T, glm::vec3>) {
                m_Shader->SetFloat3("u_" + param.name, val);
            } else if constexpr (std::is_same_v<T, glm::vec4>) {
                m_Shader->SetFloat4("u_" + param.name, val);
            }
        }, param.value);
    }
}

void Filter::EnsureFramebuffer(uint32_t width, uint32_t height) {
    if (!m_InternalBuffer || 
        m_InternalBuffer->GetWidth() != width || 
        m_InternalBuffer->GetHeight() != height) {
        
        FramebufferSpecification spec;
        spec.width = width;
        spec.height = height;
        spec.attachments.push_back({TextureFormat::RGBA16F});
        
        m_InternalBuffer = Framebuffer::Create(spec);
    }
}

// GaussianBlurFilter implementation
GaussianBlurFilter::GaussianBlurFilter()
    : Filter("Gaussian Blur", "Blur")
{
    FilterParameter radiusParam;
    radiusParam.name = "radius";
    radiusParam.displayName = "Radius";
    radiusParam.type = FilterParameterType::Float;
    radiusParam.value = 5.0f;
    radiusParam.defaultValue = 5.0f;
    radiusParam.minValue = 0.0f;
    radiusParam.maxValue = 100.0f;
    AddParameter(radiusParam);
    
    // Create shaders
    ShaderSource horizontalSource;
    horizontalSource.vertexSource = R"(
        #version 450 core
        out vec2 v_TexCoord;
        void main() {
            vec2 positions[3] = vec2[3](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
            vec2 texCoords[3] = vec2[3](vec2(0.0, 0.0), vec2(2.0, 0.0), vec2(0.0, 2.0));
            gl_Position = vec4(positions[gl_VertexID], 0.0, 1.0);
            v_TexCoord = texCoords[gl_VertexID];
        }
    )";
    
    horizontalSource.fragmentSource = R"(
        #version 450 core
        in vec2 v_TexCoord;
        out vec4 fragColor;
        
        uniform sampler2D u_Texture;
        uniform float u_radius;
        uniform vec2 u_texelSize;
        uniform float u_weights[64];
        uniform int u_kernelSize;
        
        void main() {
            vec4 result = texture(u_Texture, v_TexCoord) * u_weights[0];
            
            for (int i = 1; i < u_kernelSize; i++) {
                vec2 offset = vec2(float(i) * u_texelSize.x, 0.0);
                result += texture(u_Texture, v_TexCoord + offset) * u_weights[i];
                result += texture(u_Texture, v_TexCoord - offset) * u_weights[i];
            }
            
            fragColor = result;
        }
    )";
    
    m_HorizontalShader = std::make_shared<Shader>("GaussianBlurH", horizontalSource);
    
    ShaderSource verticalSource;
    verticalSource.vertexSource = horizontalSource.vertexSource;
    verticalSource.fragmentSource = R"(
        #version 450 core
        in vec2 v_TexCoord;
        out vec4 fragColor;
        
        uniform sampler2D u_Texture;
        uniform float u_radius;
        uniform vec2 u_texelSize;
        uniform float u_weights[64];
        uniform int u_kernelSize;
        
        void main() {
            vec4 result = texture(u_Texture, v_TexCoord) * u_weights[0];
            
            for (int i = 1; i < u_kernelSize; i++) {
                vec2 offset = vec2(0.0, float(i) * u_texelSize.y);
                result += texture(u_Texture, v_TexCoord + offset) * u_weights[i];
                result += texture(u_Texture, v_TexCoord - offset) * u_weights[i];
            }
            
            fragColor = result;
        }
    )";
    
    m_VerticalShader = std::make_shared<Shader>("GaussianBlurV", verticalSource);
}

std::vector<float> GaussianBlurFilter::CalculateKernel(float sigma) {
    int size = static_cast<int>(std::ceil(sigma * 3.0f));
    size = std::min(size, 63);
    
    std::vector<float> kernel(size + 1);
    float sum = 0.0f;
    
    for (int i = 0; i <= size; i++) {
        float x = static_cast<float>(i);
        kernel[i] = std::exp(-(x * x) / (2.0f * sigma * sigma));
        sum += kernel[i] * (i == 0 ? 1.0f : 2.0f);
    }
    
    // Normalize
    for (int i = 0; i <= size; i++) {
        kernel[i] /= sum;
    }
    
    return kernel;
}

void GaussianBlurFilter::Apply(std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output) {
    if (!m_Enabled) return;
    
    float radius = std::get<float>(GetParameter("radius")->value);
    if (radius < 0.1f) {
        // No blur, just copy
        output->Bind();
        auto copyShader = ShaderLibrary::Get().GetShader("Fullscreen");
        Renderer::Get().DrawFullscreenQuad(copyShader, input);
        output->Unbind();
        return;
    }
    
    // Ensure temp buffer
    if (!m_TempBuffer || 
        m_TempBuffer->GetWidth() != output->GetWidth() ||
        m_TempBuffer->GetHeight() != output->GetHeight()) {
        
        FramebufferSpecification spec;
        spec.width = output->GetWidth();
        spec.height = output->GetHeight();
        spec.attachments.push_back({TextureFormat::RGBA16F});
        m_TempBuffer = Framebuffer::Create(spec);
    }
    
    auto kernel = CalculateKernel(radius);
    int kernelSize = static_cast<int>(kernel.size());
    
    glm::vec2 texelSize(1.0f / input->GetWidth(), 1.0f / input->GetHeight());
    
    // Horizontal pass
    m_TempBuffer->Bind();
    m_HorizontalShader->Bind();
    m_HorizontalShader->SetFloat("u_radius", radius);
    m_HorizontalShader->SetFloat2("u_texelSize", texelSize);
    m_HorizontalShader->SetInt("u_kernelSize", kernelSize);
    m_HorizontalShader->SetFloatArray("u_weights", kernel.data(), kernelSize);
    input->Bind(0);
    m_HorizontalShader->SetInt("u_Texture", 0);
    Renderer::Get().DrawFullscreenQuad(m_HorizontalShader);
    m_TempBuffer->Unbind();
    
    // Vertical pass
    output->Bind();
    m_VerticalShader->Bind();
    m_VerticalShader->SetFloat("u_radius", radius);
    m_VerticalShader->SetFloat2("u_texelSize", texelSize);
    m_VerticalShader->SetInt("u_kernelSize", kernelSize);
    m_VerticalShader->SetFloatArray("u_weights", kernel.data(), kernelSize);
    m_TempBuffer->GetColorTexture(0)->Bind(0);
    m_VerticalShader->SetInt("u_Texture", 0);
    Renderer::Get().DrawFullscreenQuad(m_VerticalShader);
    output->Unbind();
}

void GaussianBlurFilter::ApplyPass(int passIndex, std::shared_ptr<Texture> input, std::shared_ptr<Framebuffer> output) {
    float radius = std::get<float>(GetParameter("radius")->value);
    auto kernel = CalculateKernel(radius);
    int kernelSize = static_cast<int>(kernel.size());
    
    glm::vec2 texelSize(1.0f / input->GetWidth(), 1.0f / input->GetHeight());
    
    auto shader = (passIndex == 0) ? m_HorizontalShader : m_VerticalShader;
    
    output->Bind();
    shader->Bind();
    shader->SetFloat("u_radius", radius);
    shader->SetFloat2("u_texelSize", texelSize);
    shader->SetInt("u_kernelSize", kernelSize);
    shader->SetFloatArray("u_weights", kernel.data(), kernelSize);
    input->Bind(0);
    shader->SetInt("u_Texture", 0);
    Renderer::Get().DrawFullscreenQuad(shader);
    output->Unbind();
}

// FilterFactory implementation
FilterFactory& FilterFactory::Get() {
    static FilterFactory instance;
    return instance;
}

void FilterFactory::Register(const std::string& name, const std::string& category,
                              std::function<Filter::Ptr()> factory) {
    m_Factories[name] = { category, factory };
}

Filter::Ptr FilterFactory::Create(const std::string& name) {
    auto it = m_Factories.find(name);
    if (it != m_Factories.end()) {
        return it->second.factory();
    }
    return nullptr;
}

std::vector<std::string> FilterFactory::GetFilterNames() const {
    std::vector<std::string> names;
    for (const auto& [name, info] : m_Factories) {
        names.push_back(name);
    }
    return names;
}

std::vector<std::string> FilterFactory::GetFilterNamesInCategory(const std::string& category) const {
    std::vector<std::string> names;
    for (const auto& [name, info] : m_Factories) {
        if (info.category == category) {
            names.push_back(name);
        }
    }
    return names;
}

std::vector<std::string> FilterFactory::GetCategories() const {
    std::vector<std::string> categories;
    for (const auto& [name, info] : m_Factories) {
        if (std::find(categories.begin(), categories.end(), info.category) == categories.end()) {
            categories.push_back(info.category);
        }
    }
    return categories;
}

} // namespace ProImageEditor
