#pragma once

#include <string>
#include <memory>
#include <vector>
#include <glm/glm.hpp>
#include "layers/Layer.hpp"

namespace ProImageEditor {

// Forward declarations
class Layer;
class Image;
class Texture;

enum class ToolType {
    Brush,
    Clone,
    Eraser,
    RectSelect,
    LassoSelect,
    PolygonSelect,
    MagicWand,
    Selection,
    Transform,
    ColorPicker,
    Custom
};

struct ToolContext {
    glm::vec2 canvasPosition;
    glm::vec2 canvasVelocity;
    glm::vec2 screenPosition;
    float pressure = 1.0f;
    float tilt = 0.0f;
    int button = -1;  // 0=left, 1=middle, 2=right
    bool leftMouseDown = false;
    bool rightMouseDown = false;
    bool shiftHeld = false;
    bool ctrlHeld = false;
    bool altHeld = false;
    std::shared_ptr<Layer> activeLayer;
    float deltaTime = 0.0f;
    bool isTablet = false;
};

class Tool : public std::enable_shared_from_this<Tool> {
public:
    using Ptr = std::shared_ptr<Tool>;
    
    explicit Tool(const std::string& name, ToolType type = ToolType::Custom);
    virtual ~Tool() = default;
    
    // Basic info
    const std::string& GetName() const { return m_Name; }
    ToolType GetType() const { return m_Type; }
    
    // Activation/deactivation
    virtual void OnActivate() {}
    virtual void OnDeactivate() {}
    virtual void OnActivate(const ToolContext& /*ctx*/) {}
    virtual void OnDeactivate(const ToolContext& /*ctx*/) {}
    
    // Input handling
    virtual void OnMouseDown(const ToolContext& /*ctx*/) {}
    virtual void OnMouseMove(const ToolContext& /*ctx*/) {}
    virtual void OnMouseUp(const ToolContext& /*ctx*/) {}
    virtual void OnMouseEnter(const ToolContext& /*ctx*/) {}
    virtual void OnMouseLeave(const ToolContext& /*ctx*/) {}
    
    // Keyboard
    virtual void OnKeyDown(int /*keyCode*/) {}
    virtual void OnKeyUp(int /*keyCode*/) {}
    
    // Rendering
    virtual void Render() {}
    virtual void Update(float /*deltaTime*/) {}
    virtual void RenderUI() {}
    virtual void RenderOverlay() {}
    virtual void RenderOptions() {}
    
    // Settings
    virtual void ResetSettings() {}
    virtual bool NeedsCursor() const { return true; }
    
    // State
    bool IsActive() const { return m_IsActive; }
    void SetActive(bool active) { m_IsActive = active; }

protected:
    std::string m_Name;
    ToolType m_Type;
    bool m_IsActive = false;
};

} // namespace ProImageEditor