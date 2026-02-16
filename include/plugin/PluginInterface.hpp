#pragma once

#include <string>
#include <memory>
#include <functional>
#include <vector>
#include <glm/glm.hpp>

namespace ProImageEditor {

// Version info
struct PluginVersion {
    int major = 1;
    int minor = 0;
    int patch = 0;
    
    std::string ToString() const {
        return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch);
    }
};

// Plugin metadata
struct PluginInfo {
    std::string name;
    std::string author;
    std::string description;
    PluginVersion version;
    std::string category;
    std::vector<std::string> tags;
};

// Forward declarations for types plugins can use
class Texture;
class Shader;
class Framebuffer;
class Layer;
class Filter;
class Node;

// Host API that plugins can call
class PluginHostAPI {
public:
    virtual ~PluginHostAPI() = default;
    
    // Shader compilation
    virtual std::shared_ptr<Shader> CompileShader(const std::string& vertexSource, 
                                                   const std::string& fragmentSource) = 0;
    virtual std::shared_ptr<Shader> LoadShader(const std::string& path) = 0;
    
    // Texture operations
    virtual std::shared_ptr<Texture> CreateTexture(uint32_t width, uint32_t height, int channels) = 0;
    virtual std::shared_ptr<Framebuffer> CreateFramebuffer(uint32_t width, uint32_t height) = 0;
    
    // Rendering helpers
    virtual void RenderFullscreenQuad(std::shared_ptr<Shader> shader) = 0;
    virtual void BindTexture(std::shared_ptr<Texture> texture, int slot) = 0;
    
    // UI helpers
    virtual void ShowNotification(const std::string& message) = 0;
    virtual void LogMessage(const std::string& message) = 0;
    virtual void LogWarning(const std::string& message) = 0;
    virtual void LogError(const std::string& message) = 0;
    
    // Settings persistence
    virtual void SavePluginSetting(const std::string& pluginName, const std::string& key, const std::string& value) = 0;
    virtual std::string LoadPluginSetting(const std::string& pluginName, const std::string& key, const std::string& defaultValue) = 0;
};

// Base plugin interface
class IPlugin {
public:
    virtual ~IPlugin() = default;
    
    virtual PluginInfo GetInfo() const = 0;
    virtual bool Initialize(PluginHostAPI* host) = 0;
    virtual void Shutdown() = 0;
    
    virtual void OnProjectOpened() {}
    virtual void OnProjectClosed() {}
};

// Filter plugin interface
class IFilterPlugin : public IPlugin {
public:
    virtual std::shared_ptr<Filter> CreateFilter() = 0;
};

// Node plugin interface
class INodePlugin : public IPlugin {
public:
    virtual std::vector<std::shared_ptr<Node>> CreateNodes() = 0;
};

// Tool plugin interface
class IToolPlugin : public IPlugin {
public:
    virtual std::shared_ptr<class Tool> CreateTool() = 0;
};

// Import/Export plugin interface
class IIOPlugin : public IPlugin {
public:
    struct FormatInfo {
        std::string name;
        std::string extension;
        bool canRead;
        bool canWrite;
    };
    
    virtual std::vector<FormatInfo> GetSupportedFormats() const = 0;
    virtual std::shared_ptr<class Image> Import(const std::string& path) = 0;
    virtual bool Export(std::shared_ptr<class Image> image, const std::string& path) = 0;
};

// Plugin entry point function types
typedef IPlugin* (*CreatePluginFunc)();
typedef void (*DestroyPluginFunc)(IPlugin*);

} // namespace ProImageEditor

// Macros for plugin implementation
#define DECLARE_PLUGIN(PluginClass) \
    extern "C" { \
        __declspec(dllexport) ProImageEditor::IPlugin* CreatePlugin() { \
            return new PluginClass(); \
        } \
        __declspec(dllexport) void DestroyPlugin(ProImageEditor::IPlugin* plugin) { \
            delete plugin; \
        } \
    }

#ifdef _WIN32
    #define PLUGIN_EXPORT __declspec(dllexport)
#else
    #define PLUGIN_EXPORT __attribute__((visibility("default")))
#endif