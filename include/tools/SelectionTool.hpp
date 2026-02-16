#pragma once

#include "Tool.hpp"
#include "graphics/Texture.hpp"
#include "graphics/Framebuffer.hpp"
#include <vector>

namespace ProImageEditor {

enum class SelectionMode {
    New,
    Add,
    Subtract,
    Intersect
};

enum class SelectionEdge {
    Hard,
    Feathered,
    AntiAliased
};

struct SelectionState {
    std::shared_ptr<Texture> mask;
    glm::ivec4 bounds;
    bool hasSelection = false;
    float featherRadius = 0.0f;
    
    void Clear();
    void Invert();
    void Expand(int pixels);
    void Contract(int pixels);
    void Feather(float radius);
    void SelectAll(uint32_t width, uint32_t height);
    
    std::shared_ptr<SelectionState> Clone() const;
};

class Selection {
public:
    Selection(uint32_t width, uint32_t height);
    ~Selection();
    
    void SetFromMask(std::shared_ptr<Texture> mask);
    void SetFromRect(const glm::ivec4& rect, SelectionMode mode = SelectionMode::New);
    void SetFromEllipse(const glm::ivec4& bounds, SelectionMode mode = SelectionMode::New);
    void SetFromPath(const std::vector<glm::vec2>& points, SelectionMode mode = SelectionMode::New);
    void SetFromColor(std::shared_ptr<Texture> image, const glm::vec4& color, 
                      float tolerance, bool contiguous, SelectionMode mode = SelectionMode::New);
    
    void Add(const Selection& other);
    void Subtract(const Selection& other);
    void Intersect(const Selection& other);
    
    void Clear();
    void SelectAll();
    void Invert();
    
    void Feather(float radius);
    void Expand(int pixels);
    void Contract(int pixels);
    void Smooth(float radius);
    void Border(int width);
    
    void Transform(const glm::mat4& matrix);
    
    bool HasSelection() const { return m_State.hasSelection; }
    std::shared_ptr<Texture> GetMask() const { return m_State.mask; }
    glm::ivec4 GetBounds() const { return m_State.bounds; }
    
    bool IsPointSelected(const glm::vec2& point) const;
    float GetSelectionValue(const glm::vec2& point) const;
    
    void RenderMarchingAnts(std::shared_ptr<Framebuffer> target, float time);
    void RenderMask(std::shared_ptr<Framebuffer> target, const glm::vec4& color);

private:
    void UpdateBounds();
    void EnsureFramebuffer();
    
    SelectionState m_State;
    uint32_t m_Width, m_Height;
    
    std::shared_ptr<Framebuffer> m_MaskBuffer;
    std::shared_ptr<class Shader> m_MarchingAntsShader;
    std::shared_ptr<class Shader> m_SelectionShader;
};

class RectSelectTool : public Tool {
public:
    RectSelectTool();
    
    void OnMouseDown(const ToolContext& ctx) override;
    void OnMouseMove(const ToolContext& ctx) override;
    void OnMouseUp(const ToolContext& ctx) override;
    void RenderOverlay() override;
    void RenderOptions() override;

private:
    glm::vec2 m_StartPoint;
    glm::vec2 m_CurrentPoint;
    bool m_IsSelecting = false;
    SelectionMode m_Mode = SelectionMode::New;
    float m_FeatherRadius = 0.0f;
    bool m_FromCenter = false;
    bool m_FixedRatio = false;
    float m_AspectRatio = 1.0f;
};

class LassoTool : public Tool {
public:
    LassoTool();
    
    void OnMouseDown(const ToolContext& ctx) override;
    void OnMouseMove(const ToolContext& ctx) override;
    void OnMouseUp(const ToolContext& ctx) override;
    void RenderOverlay() override;
    void RenderOptions() override;

private:
    std::vector<glm::vec2> m_Points;
    bool m_IsSelecting = false;
    SelectionMode m_Mode = SelectionMode::New;
    float m_FeatherRadius = 0.0f;
};

class PolygonSelectTool : public Tool {
public:
    PolygonSelectTool();
    
    void OnMouseDown(const ToolContext& ctx) override;
    void OnMouseMove(const ToolContext& ctx) override;
    void OnKeyDown(int key) override;
    void RenderOverlay() override;
    void RenderOptions() override;

private:
    void FinishSelection();
    void CancelSelection();
    
    std::vector<glm::vec2> m_Points;
    glm::vec2 m_CurrentPoint;
    bool m_IsSelecting = false;
    SelectionMode m_Mode = SelectionMode::New;
    float m_FeatherRadius = 0.0f;
};

class MagicWandTool : public Tool {
public:
    MagicWandTool();
    
    void OnMouseDown(const ToolContext& ctx) override;
    void RenderOptions() override;

private:
    float m_Tolerance = 32.0f;
    bool m_Contiguous = true;
    bool m_SampleAllLayers = false;
    SelectionMode m_Mode = SelectionMode::New;
    float m_FeatherRadius = 0.0f;
};

} // namespace ProImageEditor