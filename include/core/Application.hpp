#pragma once

#include <memory>
#include <string>
#include <vector>
#include <functional>
#include <chrono>

namespace ProImageEditor {

// Forward declarations
class Window;
class Renderer;
class LayerStack;
class NodeGraph;
class ToolManager;
class UIManager;
class PluginManager;
class CommandHistory;
class Project;

struct ApplicationConfig {
    std::string title = "Pro Image Editor";
    uint32_t width = 1920;
    uint32_t height = 1080;
    bool vsync = true;
    bool maximized = false;
    int openGLMajor = 4;
    int openGLMinor = 5;
    std::string shaderPath = "shaders/";
    std::string pluginPath = "plugins/";
    size_t undoHistoryLimit = 100;
    size_t maxTextureSize = 16384;
    bool enableHDR = true;
};

class Application {
public:
    static Application& Get();
    
    void Initialize(const ApplicationConfig& config);
    void Run();
    void Shutdown();
    
    // Subsystem access
    Window& GetWindow() { return *m_Window; }
    LayerStack& GetLayerStack() { return *m_LayerStack; }
    NodeGraph& GetNodeGraph() { return *m_NodeGraph; }
    ToolManager& GetToolManager() { return *m_ToolManager; }
    CommandHistory& GetCommandHistory() { return *m_CommandHistory; }
    
    // Project management
    void NewProject(uint32_t width, uint32_t height, int bitDepth = 16);
    void OpenProject(const std::string& path);
    void SaveProject(const std::string& path);
    void ExportImage(const std::string& path, const std::string& format);
    
    // Event callbacks
    using UpdateCallback = std::function<void(float deltaTime)>;
    void AddUpdateCallback(UpdateCallback callback);
    
    const ApplicationConfig& GetConfig() const { return m_Config; }
    float GetDeltaTime() const { return m_DeltaTime; }
    float GetFPS() const { return m_FPS; }
    
    bool IsRunning() const { return m_Running; }
    void RequestQuit() { m_Running = false; }

private:
    Application() = default;
    ~Application() = default;
    
    void ProcessEvents();
    void Update(float deltaTime);
    void Render();
    void UpdateTiming();
    
    ApplicationConfig m_Config;
    bool m_Running = false;
    bool m_Minimized = false;
    
    float m_DeltaTime = 0.0f;
    float m_FPS = 0.0f;
    std::chrono::high_resolution_clock::time_point m_LastFrameTime;
    
    std::unique_ptr<Window> m_Window;
    std::unique_ptr<UIManager> m_UIManager;
    std::unique_ptr<LayerStack> m_LayerStack;
    std::unique_ptr<NodeGraph> m_NodeGraph;
    std::unique_ptr<ToolManager> m_ToolManager;
    std::unique_ptr<CommandHistory> m_CommandHistory;
    
    std::vector<UpdateCallback> m_UpdateCallbacks;
};

} // namespace ProImageEditor
