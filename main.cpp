#include "core/Application.hpp"
#include <iostream>
#include <exception>

int main(int argc, char** argv) {
    try {
        ProImageEditor::ApplicationConfig config;
        config.title = "Pro Image Editor";
        config.width = 1920;
        config.height = 1080;
        config.vsync = true;
        config.maximized = false;
        config.openGLMajor = 4;
        config.openGLMinor = 5;
        config.shaderPath = "shaders/";
        config.pluginPath = "plugins/";
        config.undoHistoryLimit = 100;
        config.maxTextureSize = 16384;
        config.enableHDR = true;
        
        auto& app = ProImageEditor::Application::Get();
        app.Initialize(config);
        app.Run();
        app.Shutdown();
        
        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return -1;
    }
    catch (...) {
        std::cerr << "Unknown fatal error occurred" << std::endl;
        return -1;
    }
}
