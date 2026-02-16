#pragma once

#include <string>
#include <functional>
#include <memory>
#include <vector>
#include <glm/glm.hpp>

struct GLFWwindow;

namespace ProImageEditor {

struct WindowProps {
    std::string title;
    uint32_t width;
    uint32_t height;
    bool vsync;
    bool maximized;
    int glMajor;
    int glMinor;
};

// Input event structures
struct KeyEvent {
    int key;
    int scancode;
    int action;
    int mods;
};

struct MouseButtonEvent {
    int button;
    int action;
    int mods;
    double x, y;
};

struct MouseMoveEvent {
    double x, y;
    double deltaX, deltaY;
};

struct ScrollEvent {
    double xOffset, yOffset;
};

struct TabletEvent {
    float pressure;
    float tiltX, tiltY;
    float rotation;
};

class Window {
public:
    using KeyCallback = std::function<void(const KeyEvent&)>;
    using MouseButtonCallback = std::function<void(const MouseButtonEvent&)>;
    using MouseMoveCallback = std::function<void(const MouseMoveEvent&)>;
    using ScrollCallback = std::function<void(const ScrollEvent&)>;
    using ResizeCallback = std::function<void(uint32_t, uint32_t)>;
    using DropCallback = std::function<void(const std::vector<std::string>&)>;

    Window(const WindowProps& props);
    ~Window();
    
    void PollEvents();
    void SwapBuffers();
    
    bool ShouldClose() const;
    void SetShouldClose(bool close);
    
    uint32_t GetWidth() const { return m_Data.width; }
    uint32_t GetHeight() const { return m_Data.height; }
    float GetAspectRatio() const { return static_cast<float>(m_Data.width) / m_Data.height; }
    
    glm::vec2 GetMousePosition() const;
    bool IsKeyPressed(int key) const;
    bool IsMouseButtonPressed(int button) const;
    
    void SetVSync(bool enabled);
    bool IsVSync() const { return m_Data.vsync; }
    
    void SetTitle(const std::string& title);
    void SetCursor(int cursorType);
    void SetCursorVisible(bool visible);
    
    GLFWwindow* GetNativeWindow() const { return m_Window; }
    
    // Event callbacks
    void SetKeyCallback(KeyCallback callback) { m_KeyCallback = callback; }
    void SetMouseButtonCallback(MouseButtonCallback callback) { m_MouseButtonCallback = callback; }
    void SetMouseMoveCallback(MouseMoveCallback callback) { m_MouseMoveCallback = callback; }
    void SetScrollCallback(ScrollCallback callback) { m_ScrollCallback = callback; }
    void SetResizeCallback(ResizeCallback callback) { m_ResizeCallback = callback; }
    void SetDropCallback(DropCallback callback) { m_DropCallback = callback; }
    
    // Tablet support
    bool HasTabletSupport() const { return m_HasTablet; }
    TabletEvent GetTabletState() const { return m_TabletState; }

private:
    void InitializeCallbacks();
    
    GLFWwindow* m_Window = nullptr;
    
    struct WindowData {
        std::string title;
        uint32_t width, height;
        bool vsync;
    } m_Data;
    
    double m_LastMouseX = 0, m_LastMouseY = 0;
    bool m_HasTablet = false;
    TabletEvent m_TabletState{};
    
    KeyCallback m_KeyCallback;
    MouseButtonCallback m_MouseButtonCallback;
    MouseMoveCallback m_MouseMoveCallback;
    ScrollCallback m_ScrollCallback;
    ResizeCallback m_ResizeCallback;
    DropCallback m_DropCallback;
};

} // namespace ProImageEditor
