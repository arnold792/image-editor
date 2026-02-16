#pragma once

#include "Tool.hpp"
#include "graphics/Texture.hpp"
#include "graphics/Framebuffer.hpp"
#include "graphics/Shader.hpp"
#include <vector>

namespace ProImageEditor {

enum class BrushShape {
    Round,
    Square,
    Custom
};

enum class BrushDynamics {
    None,
    Pressure,
    Tilt,
    Velocity
};

struct BrushSettings {
    float size = 20.0f;
    float hardness = 0.8f;
    float opacity = 1.0f;
    float flow = 1.0f;
    float spacing = 0.1f;
    float angle = 0.0f;
    float roundness = 1.0f;
    
    BrushShape shape = BrushShape::Round;
    std::shared_ptr<Texture> customShape;
    
    // Dynamics
    bool sizeByPressure = true;
    bool opacityByPressure = false;
    bool flowByPressure = false;
    float sizeJitter = 0.0f;
    float angleJitter = 0.0f;
    float scatterX = 0.0f;
    float scatterY = 0.0f;
    
    // Color dynamics
    float hueJitter = 0.0f;
    float saturationJitter = 0.0f;
    float brightnessJitter = 0.0f;
    
    // Smoothing
    bool smoothing = true;
    float smoothingAmount = 0.5f;
};

struct BrushStroke {
    std::vector<glm::vec2> points;
    std::vector<float> pressures;
    std::vector<float> timestamps;
    glm::vec4 color;
    BrushSettings settings;
};

class BrushEngine {
public:
    BrushEngine();
    ~BrushEngine();
    
    void SetSettings(const BrushSettings& settings);
    const BrushSettings& GetSettings() const { return m_Settings; }
    
    void BeginStroke(const glm::vec2& position, float pressure, const glm::vec4& color);
    void AddPoint(const glm::vec2& position, float pressure);
    void EndStroke();
    
    void RenderToLayer(std::shared_ptr<Layer> layer);
    void RenderPreview(std::shared_ptr<Framebuffer> target, const glm::vec2& position);
    
    // Brush tip generation
    void UpdateBrushTip();
    std::shared_ptr<Texture> GetBrushTip() const { return m_BrushTip; }
    
    // Smoothing
    glm::vec2 SmoothPoint(const glm::vec2& point);

private:
    void InterpolatePoints(const glm::vec2& from, const glm::vec2& to, 
                          float fromPressure, float toPressure);
    void ApplyDab(const glm::vec2& position, float size, float opacity);
    
    BrushSettings m_Settings;
    BrushStroke m_CurrentStroke;
    bool m_IsStroking = false;
    
    std::shared_ptr<Texture> m_BrushTip;
    std::shared_ptr<Shader> m_BrushShader;
    std::shared_ptr<Framebuffer> m_StrokeBuffer;
    
    // For smoothing
    std::vector<glm::vec2> m_SmoothingBuffer;
};

class BrushTool : public Tool {
public:
    BrushTool();
    ~BrushTool();
    
    void OnActivate() override;
    void OnDeactivate() override;
    
    void OnMouseDown(const ToolContext& ctx) override;
    void OnMouseMove(const ToolContext& ctx) override;
    void OnMouseUp(const ToolContext& ctx) override;
    
    void OnKeyDown(int key) override;
    
    void Update(float deltaTime) override;
    void Render() override;
    void RenderOptions() override;
    void RenderOverlay() override;
    
    BrushEngine& GetEngine() { return m_Engine; }
    const BrushSettings& GetSettings() const { return m_Engine.GetSettings(); }

protected:
    BrushEngine m_Engine;
    bool m_IsPainting = false;
    glm::vec2 m_LastPosition;
};

class EraserTool : public BrushTool {
public:
    EraserTool();
    
    void OnMouseDown(const ToolContext& ctx) override;
    void RenderOptions() override;

private:
    bool m_EraseToHistory = false;
};

class CloneStampTool : public BrushTool {
public:
    CloneStampTool();
    
    void OnMouseDown(const ToolContext& ctx) override;
    void OnMouseMove(const ToolContext& ctx) override;
    void RenderOptions() override;
    void RenderOverlay() override;

private:
    glm::vec2 m_SourcePoint;
    glm::vec2 m_SourceOffset;
    bool m_SourceSet = false;
    bool m_Aligned = true;
    std::shared_ptr<Texture> m_SourceSnapshot;
};

} // namespace ProImageEditor