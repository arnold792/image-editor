#pragma once

#include "UIManager.hpp"
#include "layers/Layer.hpp"
#include "nodes/Node.hpp"
#include "image/Histogram.hpp"

namespace ProImageEditor {

class CanvasPanel : public Panel {
public:
    CanvasPanel();
    
    void OnRender() override;
    void OnUpdate(float deltaTime) override;
    
    // View controls
    void SetZoom(float zoom);
    float GetZoom() const { return m_Zoom; }
    void SetOffset(const glm::vec2& offset);
    glm::vec2 GetOffset() const { return m_Offset; }
    void FitToView();
    void ResetView();
    
    // Coordinate conversion
    glm::vec2 ScreenToCanvas(const glm::vec2& screenPos) const;
    glm::vec2 CanvasToScreen(const glm::vec2& canvasPos) const;
    
    // Viewport
    glm::vec4 GetViewport() const { return m_Viewport; }

private:
    void HandleInput();
    void RenderCanvas();
    void RenderGrid();
    void RenderGuides();
    void RenderRulers();
    void RenderToolOverlay();
    
    float m_Zoom = 1.0f;
    glm::vec2 m_Offset = glm::vec2(0.0f);
    glm::vec4 m_Viewport = glm::vec4(0.0f);
    
    bool m_ShowGrid = false;
    bool m_ShowGuides = true;
    bool m_ShowRulers = true;
    bool m_SnapToGrid = false;
    bool m_SnapToGuides = true;
    
    float m_GridSize = 16.0f;
    std::vector<float> m_HorizontalGuides;
    std::vector<float> m_VerticalGuides;
};

class LayerPanel : public Panel {
public:
    LayerPanel();
    void OnRender() override;

private:
    void RenderLayerItem(Layer::Ptr layer, int index);
    void RenderLayerContextMenu(Layer::Ptr layer);
    void HandleDragDrop(Layer::Ptr layer, int index);
    
    Layer::Ptr m_DraggedLayer;
    int m_DragTargetIndex = -1;
    bool m_ShowBlendOptions = false;
};

class ToolOptionsPanel : public Panel {
public:
    ToolOptionsPanel();
    void OnRender() override;
};

class ColorPanel : public Panel {
public:
    ColorPanel();
    void OnRender() override;

private:
    void RenderColorWheel();
    void RenderColorSliders();
    void RenderSwatches();
    
    int m_Mode = 0; // 0: HSV wheel, 1: RGB sliders, 2: HSL sliders
    std::vector<glm::vec4> m_Swatches;
};

class HistogramPanel : public Panel {
public:
    HistogramPanel();
    void OnRender() override;

private:
    std::shared_ptr<Histogram> m_Histogram;
    bool m_ShowRed = true;
    bool m_ShowGreen = true;
    bool m_ShowBlue = true;
    bool m_ShowLuminance = true;
};

class NodeEditorPanel : public Panel {
public:
    NodeEditorPanel();
    void OnRender() override;
    void OnUpdate(float deltaTime) override;

private:
    void RenderNode(Node::Ptr node);
    void RenderConnections();
    void RenderContextMenu();
    void HandleNodeDragging();
    void HandleConnection();
    
    glm::vec2 m_ViewOffset = glm::vec2(0.0f);
    float m_ViewZoom = 1.0f;
    
    std::shared_ptr<NodePin> m_DraggedPin;
    glm::vec2 m_DragEndPos;
    bool m_IsConnecting = false;
    
    bool m_ShowMinimap = true;
    bool m_ShowGrid = true;
};

class PropertiesPanel : public Panel {
public:
    PropertiesPanel();
    void OnRender() override;

private:
    void RenderLayerProperties(Layer::Ptr layer);
    void RenderNodeProperties(Node::Ptr node);
    void RenderFilterProperties(Filter::Ptr filter);
};

class HistoryPanel : public Panel {
public:
    HistoryPanel();
    void OnRender() override;
};

class NavigatorPanel : public Panel {
public:
    NavigatorPanel();
    void OnRender() override;
};

class InfoPanel : public Panel {
public:
    InfoPanel();
    void OnRender() override;

private:
    glm::ivec2 m_CursorPosition;
    glm::vec4 m_PixelColor;
    int m_SelectionWidth = 0;
    int m_SelectionHeight = 0;
};

} // namespace ProImageEditor