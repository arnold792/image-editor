#include "core/Application.hpp"
#include "core/Window.hpp"
#include "core/Timer.hpp"
#include "graphics/Renderer.hpp"
#include "graphics/ShaderLibrary.hpp"
#include "layers/LayerStack.hpp"
#include "nodes/NodeGraph.hpp"
#include "tools/ToolManager.hpp"
#include "ui/UIManager.hpp"
#include "utils/CommandHistory.hpp"
#include "core/KeyboardShortcuts.hpp"
#include "image/ImageIO.hpp"
#include <iostream>
#include <chrono>

namespace ProImageEditor {

// ---------- helper: returns elapsed ms since tp ----------------------
static float ElapsedMs(std::chrono::high_resolution_clock::time_point tp) {
    auto now = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<float, std::milli>(now - tp).count();
}

Application& Application::Get() {
    static Application instance;
    return instance;
}

void Application::Initialize(const ApplicationConfig& config) {
    auto t0 = std::chrono::high_resolution_clock::now();
    m_Config = config;

    std::cout << "=== Initializing Pro Image Editor ===" << std::endl;

    // ---- Window ----
    auto tStep = std::chrono::high_resolution_clock::now();
    WindowProps windowProps{};
    windowProps.title = config.title;
    windowProps.width = config.width;
    windowProps.height = config.height;
    windowProps.vsync = config.vsync;
    windowProps.maximized = config.maximized;
    windowProps.glMajor = config.openGLMajor;
    windowProps.glMinor = config.openGLMinor;
    m_Window = std::make_unique<Window>(windowProps);
    std::cout << "  [OK] Window created          (" << ElapsedMs(tStep) << " ms)" << std::endl;

    // ---- Renderer ----
    tStep = std::chrono::high_resolution_clock::now();
    Renderer::Get().Initialize();
    std::cout << "  [OK] Renderer initialized    (" << ElapsedMs(tStep) << " ms)" << std::endl;

    // ---- Shaders ----
    tStep = std::chrono::high_resolution_clock::now();
    ShaderLibrary::Get().LoadFromDirectory(config.shaderPath);
    std::cout << "  [OK] Shaders loaded          (" << ElapsedMs(tStep) << " ms)" << std::endl;

    // ---- Subsystems ----
    tStep = std::chrono::high_resolution_clock::now();
    m_LayerStack = std::make_unique<LayerStack>(2048, 2048);
    m_NodeGraph = std::make_unique<NodeGraph>("Main Graph");
    m_ToolManager = std::make_unique<ToolManager>();
    m_CommandHistory = std::make_unique<CommandHistory>(config.undoHistoryLimit);
    std::cout << "  [OK] Subsystems initialized  (" << ElapsedMs(tStep) << " ms)" << std::endl;

    // ---- UI / ImGui ----
    tStep = std::chrono::high_resolution_clock::now();
    m_UIManager = std::make_unique<UIManager>();
    m_UIManager->Initialize(*m_Window);
    std::cout << "  [OK] UI Manager initialized  (" << ElapsedMs(tStep) << " ms)" << std::endl;

    // ---- Window callbacks ----
    m_Window->SetResizeCallback([this](uint32_t width, uint32_t height) {
        if (width == 0 || height == 0) {
            m_Minimized = true;
            return;
        }
        m_Minimized = false;
        Renderer::Get().SetViewport(0, 0, width, height);
    });

    m_Window->SetDropCallback([](const std::vector<std::string>& files) {
        ImageIO::HandleFileDrop(files);
    });

    KeyboardShortcuts::Get().RegisterDefaultShortcuts();
    std::cout << "  [OK] Keyboard shortcuts ready" << std::endl;

    m_LastFrameTime = std::chrono::high_resolution_clock::now();
    m_Running = true;

    std::cout << "=== Initialization complete in " << ElapsedMs(t0) << " ms ===" << std::endl;
}

void Application::Run() {
    std::cout << "Entering main loop..." << std::endl;

    auto lastTime = std::chrono::high_resolution_clock::now();
    int  frames = 0;
    float timer = 0.0f;

    while (m_Running && !m_Window->ShouldClose()) {
        UpdateTiming();
        ProcessEvents();

        if (!m_Minimized) {
            Update(m_DeltaTime);
            Render();
        }

        frames++;
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<float> diff = end - lastTime;
        timer += diff.count();
        lastTime = end;

        if (timer >= 1.0f) {
            std::cout << "FPS: " << frames
                      << " | Frame Time: " << (1000.0f / frames) << " ms"
                      << std::endl;
            frames = 0;
            timer  = 0.0f;
        }
    }
}

void Application::Shutdown() {
    std::cout << "Shutting down..." << std::endl;

    if (m_UIManager) {
        m_UIManager->Shutdown();
        m_UIManager.reset();
    }

    Renderer::Get().Shutdown();

    m_NodeGraph.reset();
    m_LayerStack.reset();
    m_CommandHistory.reset();
    m_ToolManager.reset();
    m_Window.reset();

    std::cout << "Shutdown complete" << std::endl;
}

void Application::ProcessEvents() {
    m_Window->PollEvents();
}

void Application::Update(float deltaTime) {
    for (auto& callback : m_UpdateCallbacks) {
        callback(deltaTime);
    }
}

void Application::Render() {
    Renderer::Get().BeginFrame();

    // Composite layers if needed
    if (m_LayerStack->NeedsRecomposite()) {
        m_LayerStack->Render();
    }

    // --- ImGui UI --- (drawn on top)
    if (m_UIManager) {
        m_UIManager->BeginFrame();
        m_UIManager->Render();
        m_UIManager->EndFrame();
    }

    Renderer::Get().EndFrame();
    m_Window->SwapBuffers();
}

void Application::UpdateTiming() {
    auto currentTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<float> delta = currentTime - m_LastFrameTime;
    m_DeltaTime = delta.count();
    m_FPS = 1.0f / (m_DeltaTime > 0.00001f ? m_DeltaTime : 0.00001f);
    m_LastFrameTime = currentTime;
}

void Application::AddUpdateCallback(UpdateCallback callback) {
    m_UpdateCallbacks.push_back(callback);
}

void Application::NewProject(uint32_t width, uint32_t height, int bitDepth) {
    (void)bitDepth;
    m_LayerStack = std::make_unique<LayerStack>(width, height);
    m_LayerStack->CreateLayer("Background");
}

void Application::OpenProject(const std::string& path) {
    auto image = ImageIO::LoadImage(path);
    if (!image) {
        std::cerr << "Open failed: " << path << std::endl;
        return;
    }

    NewProject(image->GetWidth(), image->GetHeight(), 16);
    m_LayerStack->CreateLayerFromImage(image, "Opened");
}

void Application::SaveProject(const std::string& path) {
    if (!m_LayerStack) {
        return;
    }

    auto active = m_LayerStack->GetActiveLayer();
    if (!active || !active->GetImage()) {
        std::cerr << "No active image to save." << std::endl;
        return;
    }

    if (!ImageIO::SaveImage(active->GetImage(), path)) {
        std::cerr << "Save failed: " << path << std::endl;
    }
}

void Application::ExportImage(const std::string& path, const std::string& format) {
    if (!m_LayerStack) {
        return;
    }

    auto active = m_LayerStack->GetActiveLayer();
    if (!active || !active->GetImage()) {
        std::cerr << "No active image to export." << std::endl;
        return;
    }

    ImageExportOptions options;
    if (!format.empty()) {
        options.format = ImageIO::DetectFormat(path);
    }
    if (!ImageIO::SaveImage(active->GetImage(), path, options)) {
        std::cerr << "Export failed: " << path << std::endl;
    }
}

} // namespace ProImageEditor
