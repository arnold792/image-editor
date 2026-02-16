#include "tools/BrushTool.hpp"
#include "layers/Layer.hpp"
#include "graphics/Renderer.hpp"
#include "graphics/ShaderLibrary.hpp"
#include "core/Application.hpp"
#include "glad/glad.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <algorithm>

namespace ProImageEditor {

BrushEngine::BrushEngine() {
    // Create brush tip
    UpdateBrushTip();
    
    // Create brush shader
    ShaderSource source;
    source.vertexSource = R"(
        #version 450 core
        layout(location = 0) in vec3 a_Position;
        layout(location = 1) in vec2 a_TexCoord;
        
        out vec2 v_TexCoord;
        
        uniform mat4 u_Transform;
        
        void main() {
            v_TexCoord = a_TexCoord;
            gl_Position = u_Transform * vec4(a_Position, 1.0);
        }
    )";
    
    source.fragmentSource = R"(
        #version 450 core
        in vec2 v_TexCoord;
        out vec4 fragColor;
        
        uniform sampler2D u_BrushTip;
        uniform vec4 u_Color;
        uniform float u_Opacity;
        uniform float u_Flow;
        
        void main() {
            float alpha = texture(u_BrushTip, v_TexCoord).r;
            alpha *= u_Opacity * u_Flow;
            fragColor = vec4(u_Color.rgb, u_Color.a * alpha);
        }
    )";
    
    m_BrushShader = std::make_shared<Shader>("Brush", source);
}

BrushEngine::~BrushEngine() = default;

void BrushEngine::SetSettings(const BrushSettings& settings) {
    bool needsNewTip = (settings.size != m_Settings.size ||
                        settings.hardness != m_Settings.hardness ||
                        settings.shape != m_Settings.shape ||
                        settings.roundness != m_Settings.roundness);
    
    m_Settings = settings;
    
    if (needsNewTip) {
        UpdateBrushTip();
    }
}

void BrushEngine::UpdateBrushTip() {
    int size = static_cast<int>(std::ceil(m_Settings.size * 2));
    size = std::max(size, 4);
    
    std::vector<uint8_t> tipData(size * size);
    float center = size / 2.0f;
    float radius = size / 2.0f;
    
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            float dx = (x - center) / radius;
            float dy = (y - center) / radius;
            
            // Apply roundness
            dy /= m_Settings.roundness;
            
            // Apply angle
            float angle = glm::radians(m_Settings.angle);
            float rx = dx * std::cos(angle) - dy * std::sin(angle);
            float ry = dx * std::sin(angle) + dy * std::cos(angle);
            
            float dist = std::sqrt(rx * rx + ry * ry);
            
            float alpha = 0.0f;
            if (dist <= 1.0f) {
                // Apply hardness
                float hardness = m_Settings.hardness;
                float softStart = hardness;
                
                if (dist <= softStart) {
                    alpha = 1.0f;
                } else {
                    alpha = 1.0f - (dist - softStart) / (1.0f - softStart);
                }
                alpha = std::clamp(alpha, 0.0f, 1.0f);
            }
            
            tipData[y * size + x] = static_cast<uint8_t>(alpha * 255.0f);
        }
    }
    
    // Create texture
    TextureSpecification spec;
    spec.width = size;
    spec.height = size;
    spec.format = TextureFormat::R8;
    spec.minFilter = TextureFilter::Linear;
    spec.magFilter = TextureFilter::Linear;
    
    m_BrushTip = std::make_shared<Texture>(spec);
    m_BrushTip->SetData(tipData.data(), static_cast<uint32_t>(tipData.size()));
}

void BrushEngine::BeginStroke(const glm::vec2& position, float pressure, const glm::vec4& color) {
    m_IsStroking = true;
    m_CurrentStroke = BrushStroke{};
    m_CurrentStroke.color = color;
    m_CurrentStroke.settings = m_Settings;
    
    m_SmoothingBuffer.clear();
    
    AddPoint(position, pressure);
}

void BrushEngine::AddPoint(const glm::vec2& position, float pressure) {
    if (!m_IsStroking) return;
    
    glm::vec2 smoothedPos = m_Settings.smoothing ? SmoothPoint(position) : position;
    
    m_CurrentStroke.points.push_back(smoothedPos);
    m_CurrentStroke.pressures.push_back(pressure);
    m_CurrentStroke.timestamps.push_back(0.0f);
    
    // Interpolate if needed
    if (m_CurrentStroke.points.size() >= 2) {
        size_t last = m_CurrentStroke.points.size() - 1;
        InterpolatePoints(
            m_CurrentStroke.points[last - 1],
            m_CurrentStroke.points[last],
            m_CurrentStroke.pressures[last - 1],
            m_CurrentStroke.pressures[last]
        );
    }
}

glm::vec2 BrushEngine::SmoothPoint(const glm::vec2& point) {
    m_SmoothingBuffer.push_back(point);
    
    while (m_SmoothingBuffer.size() > 8) {
        m_SmoothingBuffer.erase(m_SmoothingBuffer.begin());
    }
    
    if (m_SmoothingBuffer.size() < 2) {
        return point;
    }
    
    glm::vec2 sum(0.0f);
    float weightSum = 0.0f;
    
    for (size_t i = 0; i < m_SmoothingBuffer.size(); i++) {
        float weight = static_cast<float>(i + 1);
        sum += m_SmoothingBuffer[i] * weight;
        weightSum += weight;
    }
    
    return sum / weightSum;
}

void BrushEngine::InterpolatePoints(const glm::vec2& from, const glm::vec2& to,
                                    float fromPressure, float toPressure) {
    float distance = glm::length(to - from);
    float spacing = m_Settings.size * m_Settings.spacing;
    
    if (spacing < 1.0f) spacing = 1.0f;
    
    int steps = static_cast<int>(distance / spacing);
    
    for (int i = 0; i <= steps; i++) {
        float t = static_cast<float>(i) / std::max(steps, 1);
        glm::vec2 pos = glm::mix(from, to, t);
        float pressure = glm::mix(fromPressure, toPressure, t);
        
        float size = m_Settings.size;
        if (m_Settings.sizeByPressure) {
            size *= pressure;
        }
        
        float opacity = m_Settings.opacity;
        if (m_Settings.opacityByPressure) {
            opacity *= pressure;
        }
        
        ApplyDab(pos, size, opacity);
    }
}

void BrushEngine::ApplyDab(const glm::vec2& position, float size, float opacity) {
    // Rendering happens in RenderToLayer
}

void BrushEngine::EndStroke() {
    m_IsStroking = false;
    m_SmoothingBuffer.clear();
}

void BrushEngine::RenderToLayer(std::shared_ptr<Layer> layer) {
    if (!layer || m_CurrentStroke.points.empty()) return;
    
    layer->EnsureFramebuffer();
    auto framebuffer = layer->GetFramebuffer();
    
    framebuffer->Bind();
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    m_BrushShader->Bind();
    m_BrushShader->SetFloat4("u_Color", m_CurrentStroke.color);
    m_BrushShader->SetFloat("u_Opacity", m_CurrentStroke.settings.opacity);
    m_BrushShader->SetFloat("u_Flow", m_CurrentStroke.settings.flow);
    
    m_BrushTip->Bind(0);
    m_BrushShader->SetInt("u_BrushTip", 0);
    
    for (size_t i = 0; i < m_CurrentStroke.points.size(); i++) {
        const glm::vec2& pos = m_CurrentStroke.points[i];
        float pressure = m_CurrentStroke.pressures[i];
        
        float size = m_CurrentStroke.settings.size;
        if (m_CurrentStroke.settings.sizeByPressure) {
            size *= pressure;
        }
        
        glm::mat4 transform(1.0f);
        transform = glm::translate(transform, glm::vec3(pos, 0.0f));
        transform = glm::scale(transform, glm::vec3(size, size, 1.0f));
        
        float fbWidth = static_cast<float>(framebuffer->GetWidth());
        float fbHeight = static_cast<float>(framebuffer->GetHeight());
        
        glm::mat4 projection = glm::ortho(0.0f, fbWidth, fbHeight, 0.0f, -1.0f, 1.0f);
        m_BrushShader->SetMat4("u_Transform", projection * transform);
        
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    
    framebuffer->Unbind();
    layer->MarkDirty();
}

void BrushEngine::RenderPreview(std::shared_ptr<Framebuffer> target, const glm::vec2& position) {
    target->Bind();
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    m_BrushShader->Bind();
    m_BrushShader->SetFloat4("u_Color", glm::vec4(1.0f, 1.0f, 1.0f, 0.5f));
    m_BrushShader->SetFloat("u_Opacity", 0.5f);
    m_BrushShader->SetFloat("u_Flow", 1.0f);
    
    m_BrushTip->Bind(0);
    m_BrushShader->SetInt("u_BrushTip", 0);
    
    float fbWidth = static_cast<float>(target->GetWidth());
    float fbHeight = static_cast<float>(target->GetHeight());
    
    glm::mat4 transform(1.0f);
    transform = glm::translate(transform, glm::vec3(position, 0.0f));
    transform = glm::scale(transform, glm::vec3(m_Settings.size, m_Settings.size, 1.0f));
    
    glm::mat4 projection = glm::ortho(0.0f, fbWidth, fbHeight, 0.0f, -1.0f, 1.0f);
    m_BrushShader->SetMat4("u_Transform", projection * transform);
    
    glDrawArrays(GL_TRIANGLES, 0, 6);
    
    target->Unbind();
}

// BrushTool implementation
BrushTool::BrushTool()
    : Tool("Brush", ToolType::Brush)
{
}

BrushTool::~BrushTool() = default;

void BrushTool::OnActivate() {
    // Load brush settings from preferences
}

void BrushTool::OnDeactivate() {
    if (m_IsPainting) {
        m_Engine.EndStroke();
        m_IsPainting = false;
    }
}

void BrushTool::OnMouseDown(const ToolContext& ctx) {
    if (ctx.button != 0) return;
    
    m_IsPainting = true;
    m_LastPosition = ctx.canvasPosition;
    
    // Default foreground color (black)
    glm::vec4 color(0.0f, 0.0f, 0.0f, 1.0f);
    
    m_Engine.BeginStroke(ctx.canvasPosition, ctx.pressure, color);
    
    if (ctx.activeLayer) {
        m_Engine.RenderToLayer(ctx.activeLayer);
    }
}

void BrushTool::OnMouseMove(const ToolContext& ctx) {
    if (m_IsPainting) {
        m_Engine.AddPoint(ctx.canvasPosition, ctx.pressure);
        
        if (ctx.activeLayer) {
            m_Engine.RenderToLayer(ctx.activeLayer);
        }
    }
    
    m_LastPosition = ctx.canvasPosition;
}

void BrushTool::OnMouseUp(const ToolContext& ctx) {
    if (m_IsPainting) {
        m_Engine.EndStroke();
        m_IsPainting = false;
    }
}

void BrushTool::OnKeyDown(int key) {
    if (key == '[') {
        BrushSettings settings = m_Engine.GetSettings();
        settings.size = std::max(1.0f, settings.size - 5.0f);
        m_Engine.SetSettings(settings);
    } else if (key == ']') {
        BrushSettings settings = m_Engine.GetSettings();
        settings.size = std::min(500.0f, settings.size + 5.0f);
        m_Engine.SetSettings(settings);
    }
}

void BrushTool::Update(float deltaTime) {
}

void BrushTool::Render() {
}

void BrushTool::RenderOptions() {
}

void BrushTool::RenderOverlay() {
}

// EraserTool implementation
EraserTool::EraserTool()
    : BrushTool()
{
    m_Name = "Eraser";
    m_Type = ToolType::Eraser;
}

void EraserTool::OnMouseDown(const ToolContext& ctx) {
    if (ctx.button != 0) return;
    
    m_IsPainting = true;
    m_LastPosition = ctx.canvasPosition;
    
    glm::vec4 eraseColor(0.0f, 0.0f, 0.0f, 0.0f);
    m_Engine.BeginStroke(ctx.canvasPosition, ctx.pressure, eraseColor);
    
    if (ctx.activeLayer) {
        m_Engine.RenderToLayer(ctx.activeLayer);
    }
}

void EraserTool::RenderOptions() {
    BrushTool::RenderOptions();
}

// CloneStampTool implementation
CloneStampTool::CloneStampTool()
    : BrushTool()
{
    m_Name = "Clone Stamp";
    m_Type = ToolType::Clone;
}

void CloneStampTool::OnMouseDown(const ToolContext& ctx) {
    if (ctx.altHeld) {
        m_SourcePoint = ctx.canvasPosition;
        m_SourceSet = true;
        return;
    }
    
    if (!m_SourceSet) {
        return;
    }
    
    if (!m_Aligned) {
        m_SourceOffset = m_SourcePoint - ctx.canvasPosition;
    }
    
    BrushTool::OnMouseDown(ctx);
}

void CloneStampTool::OnMouseMove(const ToolContext& ctx) {
    if (m_IsPainting && m_SourceSet) {
        glm::vec2 sourcePos = ctx.canvasPosition + m_SourceOffset;
    }
    
    BrushTool::OnMouseMove(ctx);
}

void CloneStampTool::RenderOptions() {
    BrushTool::RenderOptions();
}

void CloneStampTool::RenderOverlay() {
    BrushTool::RenderOverlay();
}

} // namespace ProImageEditor
