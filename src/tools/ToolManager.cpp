#include "tools/ToolManager.hpp"
#include "tools/BrushTool.hpp"
#include "tools/SelectionTool.hpp"

namespace ProImageEditor {

ToolManager::ToolManager() {
    // Register default tools
    RegisterTool(std::make_shared<BrushTool>());
    RegisterTool(std::make_shared<EraserTool>());
    RegisterTool(std::make_shared<CloneStampTool>());
    RegisterTool(std::make_shared<RectSelectTool>());
    RegisterTool(std::make_shared<LassoTool>());
    RegisterTool(std::make_shared<PolygonSelectTool>());
    RegisterTool(std::make_shared<MagicWandTool>());
    
    // Set default tool
    SetActiveTool(ToolType::Brush);
}

ToolManager::~ToolManager() {
    if (m_ActiveTool) {
        m_ActiveTool->OnDeactivate();
    }
}

void ToolManager::RegisterTool(Tool::Ptr tool) {
    m_Tools[tool->GetType()] = tool;
}

Tool::Ptr ToolManager::GetTool(ToolType type) const {
    auto it = m_Tools.find(type);
    if (it != m_Tools.end()) {
        return it->second;
    }
    return nullptr;
}

void ToolManager::SetActiveTool(ToolType type) {
    auto tool = GetTool(type);
    if (tool) {
        SetActiveTool(tool);
    }
}

void ToolManager::SetActiveTool(Tool::Ptr tool) {
    if (m_ActiveTool) {
        m_ActiveTool->OnDeactivate();
        m_ActiveTool->SetActive(false);
    }
    
    m_ActiveTool = tool;
    
    if (m_ActiveTool) {
        m_ActiveTool->SetActive(true);
        m_ActiveTool->OnActivate();
    }
}

void ToolManager::OnMouseDown(const ToolContext& ctx) {
    if (m_ActiveTool) {
        m_ActiveTool->OnMouseDown(ctx);
    }
}

void ToolManager::OnMouseMove(const ToolContext& ctx) {
    if (m_ActiveTool) {
        m_ActiveTool->OnMouseMove(ctx);
    }
}

void ToolManager::OnMouseUp(const ToolContext& ctx) {
    if (m_ActiveTool) {
        m_ActiveTool->OnMouseUp(ctx);
    }
}

void ToolManager::OnMouseScroll(const ToolContext& ctx, float delta) {
    (void)ctx;
    (void)delta;
}

void ToolManager::OnKeyDown(int key, int mods) {
    if (m_ActiveTool) {
        m_ActiveTool->OnKeyDown(key);
    }
}

void ToolManager::OnKeyUp(int key, int mods) {
    if (m_ActiveTool) {
        m_ActiveTool->OnKeyUp(key);
    }
}

void ToolManager::Update(float deltaTime) {
    if (m_ActiveTool) {
        m_ActiveTool->Update(deltaTime);
    }
}

void ToolManager::Render() {
    if (m_ActiveTool) {
        m_ActiveTool->Render();
    }
}

void ToolManager::SwapColors() {
    std::swap(m_ForegroundColor, m_BackgroundColor);
}

} // namespace ProImageEditor
