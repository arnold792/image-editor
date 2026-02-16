#include "core/Window.hpp"

#include <glad/glad.h>     // Must be included before GLFW
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <iostream>
#include <stdexcept>
#include <vector>

namespace ProImageEditor {

//----------------------------
// GLFW Error Callback
//----------------------------
static void GLFWErrorCallback(int error, const char* description) {
    std::cerr << "GLFW Error " << error << ": " << description << std::endl;
}

//----------------------------
// Constructor
//----------------------------
Window::Window(const WindowProps& props) {
    m_Data.title = props.title;
    m_Data.width = props.width;
    m_Data.height = props.height;
    m_Data.vsync = props.vsync;

    // Initialize GLFW
    if (!glfwInit()) {
        throw std::runtime_error("Failed to initialize GLFW");
    }

    glfwSetErrorCallback(GLFWErrorCallback);

    // Set OpenGL version and profile
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, props.glMajor);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, props.glMinor);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

    // Create window
    m_Window = glfwCreateWindow(
        static_cast<int>(props.width),
        static_cast<int>(props.height),
        props.title.c_str(),
        nullptr,
        nullptr
    );

    if (!m_Window) {
        glfwTerminate();
        throw std::runtime_error("Failed to create GLFW window");
    }

    glfwMakeContextCurrent(m_Window);

    // Initialize GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        glfwDestroyWindow(m_Window);
        glfwTerminate();
        throw std::runtime_error("Failed to initialize GLAD");
    }

    SetVSync(props.vsync);

    if (props.maximized) {
        glfwMaximizeWindow(m_Window);
    }

    // Store this pointer for callbacks
    glfwSetWindowUserPointer(m_Window, this);

    InitializeCallbacks();

    std::cout << "Window created: " << props.width << "x" << props.height << std::endl;
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "GLSL Version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;
}

//----------------------------
// Destructor
//----------------------------
Window::~Window() {
    if (m_Window) {
        glfwDestroyWindow(m_Window);
    }
    glfwTerminate();
}

//----------------------------
// Initialize all GLFW callbacks
//----------------------------
void Window::InitializeCallbacks() {
    // Framebuffer resize
    glfwSetFramebufferSizeCallback(m_Window, [](GLFWwindow* window, int width, int height) {
        auto* win = static_cast<Window*>(glfwGetWindowUserPointer(window));
        win->m_Data.width = static_cast<uint32_t>(width);
        win->m_Data.height = static_cast<uint32_t>(height);

        if (win->m_ResizeCallback) {
            win->m_ResizeCallback(static_cast<uint32_t>(width), static_cast<uint32_t>(height));
        }
    });

    // Key input
    glfwSetKeyCallback(m_Window, [](GLFWwindow* window, int key, int scancode, int action, int mods) {
        auto* win = static_cast<Window*>(glfwGetWindowUserPointer(window));
        if (win->m_KeyCallback) {
            KeyEvent event{key, scancode, action, mods};
            win->m_KeyCallback(event);
        }
    });

    // Mouse button input
    glfwSetMouseButtonCallback(m_Window, [](GLFWwindow* window, int button, int action, int mods) {
        auto* win = static_cast<Window*>(glfwGetWindowUserPointer(window));
        double x, y;
        glfwGetCursorPos(window, &x, &y);
        if (win->m_MouseButtonCallback) {
            MouseButtonEvent event{button, action, mods, x, y};
            win->m_MouseButtonCallback(event);
        }
    });

    // Mouse movement
    glfwSetCursorPosCallback(m_Window, [](GLFWwindow* window, double x, double y) {
        auto* win = static_cast<Window*>(glfwGetWindowUserPointer(window));
        double deltaX = x - win->m_LastMouseX;
        double deltaY = y - win->m_LastMouseY;
        win->m_LastMouseX = x;
        win->m_LastMouseY = y;

        if (win->m_MouseMoveCallback) {
            MouseMoveEvent event{x, y, deltaX, deltaY};
            win->m_MouseMoveCallback(event);
        }
    });

    // Scroll
    glfwSetScrollCallback(m_Window, [](GLFWwindow* window, double xOffset, double yOffset) {
        auto* win = static_cast<Window*>(glfwGetWindowUserPointer(window));
        if (win->m_ScrollCallback) {
            ScrollEvent event{xOffset, yOffset};
            win->m_ScrollCallback(event);
        }
    });

    // File drop
    glfwSetDropCallback(m_Window, [](GLFWwindow* window, int count, const char** paths) {
        auto* win = static_cast<Window*>(glfwGetWindowUserPointer(window));
        if (win->m_DropCallback) {
            std::vector<std::string> files;
            for (int i = 0; i < count; ++i) {
                files.push_back(paths[i]);
            }
            win->m_DropCallback(files);
        }
    });
}

//----------------------------
// Poll events
//----------------------------
void Window::PollEvents() {
    glfwPollEvents();
}

//----------------------------
// Swap buffers
//----------------------------
void Window::SwapBuffers() {
    glfwSwapBuffers(m_Window);
}

//----------------------------
// Window control
//----------------------------
bool Window::ShouldClose() const {
    return glfwWindowShouldClose(m_Window);
}

void Window::SetShouldClose(bool close) {
    glfwSetWindowShouldClose(m_Window, close ? GLFW_TRUE : GLFW_FALSE);
}

//----------------------------
// Mouse & keyboard
//----------------------------
glm::vec2 Window::GetMousePosition() const {
    double x, y;
    glfwGetCursorPos(m_Window, &x, &y);
    return glm::vec2(static_cast<float>(x), static_cast<float>(y));
}

bool Window::IsKeyPressed(int key) const {
    return glfwGetKey(m_Window, key) == GLFW_PRESS;
}

bool Window::IsMouseButtonPressed(int button) const {
    return glfwGetMouseButton(m_Window, button) == GLFW_PRESS;
}

//----------------------------
// VSync
//----------------------------
void Window::SetVSync(bool enabled) {
    glfwSwapInterval(enabled ? 1 : 0);
    m_Data.vsync = enabled;
}

//----------------------------
// Title & cursor
//----------------------------
void Window::SetTitle(const std::string& title) {
    m_Data.title = title;
    glfwSetWindowTitle(m_Window, title.c_str());
}

void Window::SetCursor(int cursorType) {
    glfwSetInputMode(m_Window, GLFW_CURSOR, cursorType);
}

void Window::SetCursorVisible(bool visible) {
    glfwSetInputMode(m_Window, GLFW_CURSOR, visible ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_HIDDEN);
}

} // namespace ProImageEditor
