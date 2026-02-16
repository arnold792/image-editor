#pragma once

#include <string>
#include <memory>
#include <vector>
#include <functional>
#include <unordered_map>
#include <glm/glm.hpp>

struct ImGuiContext;

namespace ProImageEditor {

class Window;
class Layer;
class Node;
class Tool;
class Filter;

struct UITheme {
    glm::vec4 background = glm::vec4(0.1f, 0.1f, 0.1f, 1.0f);
    glm::vec4 panel = glm::vec4(0.15f, 0.15f, 0.15f, 1.0f);
    glm::vec4 panelHeader = glm::vec4(0.2f, 0.2f, 0.2f, 1.0f);
    glm::vec4 text = glm::vec4(0.9f, 0.9f, 0.9f, 1.0f);
    glm::vec4 textDisabled = glm::vec4(0.5f, 0.5f, 0.5f, 1.0f);
    glm::vec4 accent = glm::vec4(0.26f, 0.59f, 0.98f, 1.0f);
    glm::vec4 accentHover = glm::vec4(0.36f, 0.69f, 1.0f, 1.0f);
    glm::vec4 border = glm::vec4(0.25f, 0.25f, 0.25f, 1.0f);
    glm::vec4 selection = glm::vec4(0.26f, 0.59f, 0.98f, 0.3f);
    
    float borderRadius = 4.0f;
    float padding = 8.0f;
    float itemSpacing = 4.0f;
    float fontSize = 14.0f;
};

class Panel {
public:
    using Ptr = std::shared_ptr<Panel>;
    
    Panel(const std::string& name, const std::string& title);
    virtual ~Panel() = default;
    
    const std::string& GetName() const { return m_Name; }
    const std::string& GetTitle() const { return m_Title; }
    
    bool IsVisible() const { return m_Visible; }
    void SetVisible(bool visible) { m_Visible = visible; }
    
    virtual void OnRender() = 0;
    virtual void OnUpdate(float deltaTime) {}

protected:
    std::string m_Name;
    std::string m_Title;
    bool m_Visible = true;
};

class UIManager {
public:
    UIManager();
    ~UIManager();
    
    void Initialize(Window& window);
    void Shutdown();
    
    void BeginFrame();
    void EndFrame();
    void Render();
    
    // Theme
    void SetTheme(const UITheme& theme);
    const UITheme& GetTheme() const { return m_Theme; }
    void ApplyTheme();
    
    // Panels
    void RegisterPanel(Panel::Ptr panel);
    void UnregisterPanel(const std::string& name);
    Panel::Ptr GetPanel(const std::string& name);
    
    template<typename T>
    std::shared_ptr<T> GetPanel(const std::string& name) {
        return std::dynamic_pointer_cast<T>(GetPanel(name));
    }
    
    // Layout
    void SaveLayout(const std::string& name);
    void LoadLayout(const std::string& name);
    void ResetLayout();
    
    // Dialogs
    void ShowMessageBox(const std::string& title, const std::string& message);
    bool ShowConfirmDialog(const std::string& title, const std::string& message);
    std::string ShowFileDialog(const std::string& title, const std::vector<std::string>& filters, bool save = false);
    
    // Notifications
    void ShowNotification(const std::string& message, float duration = 3.0f);
    
    // Modals
    void PushModal(const std::string& name, std::function<void()> renderFunc);
    void PopModal();
    
    // Input state
    bool WantCaptureMouse() const;
    bool WantCaptureKeyboard() const;

private:
    void RenderMenuBar();
    void RenderToolbar(float x, float y, float w, float h);
    void RenderStatusBar(float x, float y, float w, float h);
    void RenderNotifications(float deltaTime);
    void RenderModals();
    
    ImGuiContext* m_ImGuiContext = nullptr;
    UITheme m_Theme;
    
    std::vector<Panel::Ptr> m_Panels;
    std::unordered_map<std::string, Panel::Ptr> m_PanelMap;
    
    struct Notification {
        std::string message;
        float remainingTime;
    };
    std::vector<Notification> m_Notifications;
    
    struct Modal {
        std::string name;
        std::function<void()> renderFunc;
    };
    std::vector<Modal> m_ModalStack;
};

} // namespace ProImageEditor