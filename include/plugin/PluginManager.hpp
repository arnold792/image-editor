#pragma once

#include "PluginInterface.hpp"
#include <vector>
#include <memory>
#include <unordered_map>
#include <filesystem>

namespace ProImageEditor {

struct LoadedPlugin {
    std::string path;
    void* handle = nullptr;
    IPlugin* plugin = nullptr;
    PluginInfo info;
    bool enabled = true;
    
    CreatePluginFunc createFunc = nullptr;
    DestroyPluginFunc destroyFunc = nullptr;
};

class PluginManager {
public:
    PluginManager();
    ~PluginManager();
    
    void Initialize(const std::string& pluginDirectory);
    void Shutdown();
    
    // Plugin loading
    bool LoadPlugin(const std::string& path);
    void LoadAllPlugins(const std::string& directory);
    void UnloadPlugin(const std::string& name);
    void ReloadPlugin(const std::string& name);
    
    // Plugin access
    const std::vector<LoadedPlugin>& GetLoadedPlugins() const { return m_Plugins; }
    LoadedPlugin* GetPlugin(const std::string& name);
    
    // Enable/disable
    void EnablePlugin(const std::string& name, bool enabled);
    bool IsPluginEnabled(const std::string& name) const;
    
    // Filter plugins
    std::vector<std::shared_ptr<Filter>> CreateFiltersFromPlugins();
    
    // Node plugins
    void RegisterNodesFromPlugins();
    
    // Dynamic shader loading
    std::shared_ptr<Shader> LoadUserShader(const std::string& path);
    std::shared_ptr<Shader> CompileUserShader(const std::string& name, const std::string& source);
    
    // Host API implementation
    class PluginHostAPIImpl : public PluginHostAPI {
    public:
        PluginHostAPIImpl(PluginManager& manager);
        
        std::shared_ptr<Shader> CompileShader(const std::string& vertexSource, 
                                               const std::string& fragmentSource) override;
        std::shared_ptr<Shader> LoadShader(const std::string& path) override;
        std::shared_ptr<Texture> CreateTexture(uint32_t width, uint32_t height, int channels) override;
        std::shared_ptr<Framebuffer> CreateFramebuffer(uint32_t width, uint32_t height) override;
        void RenderFullscreenQuad(std::shared_ptr<Shader> shader) override;
        void BindTexture(std::shared_ptr<Texture> texture, int slot) override;
        void ShowNotification(const std::string& message) override;
        void LogMessage(const std::string& message) override;
        void LogWarning(const std::string& message) override;
        void LogError(const std::string& message) override;
        void SavePluginSetting(const std::string& pluginName, const std::string& key, const std::string& value) override;
        std::string LoadPluginSetting(const std::string& pluginName, const std::string& key, const std::string& defaultValue) override;
        
    private:
        PluginManager& m_Manager;
    };

private:
    void* LoadLibrary(const std::string& path);
    void UnloadLibrary(void* handle);
    void* GetFunction(void* handle, const std::string& name);
    
    std::vector<LoadedPlugin> m_Plugins;
    std::unique_ptr<PluginHostAPIImpl> m_HostAPI;
    std::string m_PluginDirectory;
    
    // User shader cache
    std::unordered_map<std::string, std::shared_ptr<Shader>> m_UserShaders;
};

} // namespace ProImageEditor