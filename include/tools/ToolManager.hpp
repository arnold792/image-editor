#pragma once

#include "Tool.hpp"
#include <map>
#include <glm/glm.hpp>

namespace ProImageEditor {

class ToolManager {
public:
    ToolManager();
    ~ToolManager();
    
    void RegisterTool(Tool::Ptr tool);
    Tool::Ptr GetTool(ToolType type) const;
    
    void SetActiveTool(ToolType type);
    void SetActiveTool(Tool::Ptr tool);
    Tool::Ptr GetActiveTool() const { return m_ActiveTool; }
    
    void OnMouseDown(const ToolContext& ctx);
    void OnMouseMove(const ToolContext& ctx);
    void OnMouseUp(const ToolContext& ctx);
    void OnMouseScroll(const ToolContext& ctx, float delta);
    void OnKeyDown(int key, int mods);
    void OnKeyUp(int key, int mods);
    
    void Update(float deltaTime);
    void Render();
    
    // Colors
    const glm::vec4& GetForegroundColor() const { return m_ForegroundColor; }
    const glm::vec4& GetBackgroundColor() const { return m_BackgroundColor; }
    void SetForegroundColor(const glm::vec4& color) { m_ForegroundColor = color; }
    void SetBackgroundColor(const glm::vec4& color) { m_BackgroundColor = color; }
    void SwapColors();

private:
    std::map<ToolType, Tool::Ptr> m_Tools;
    Tool::Ptr m_ActiveTool;
    
    glm::vec4 m_ForegroundColor = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    glm::vec4 m_BackgroundColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
};

} // namespace ProImageEditor
