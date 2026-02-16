#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include <cstdint>

namespace ProImageEditor {

enum class KeyModifier {
    None = 0,
    Ctrl = 1 << 0,
    Shift = 1 << 1,
    Alt = 1 << 2,
    Super = 1 << 3
};

inline KeyModifier operator|(KeyModifier a, KeyModifier b) {
    return static_cast<KeyModifier>(static_cast<int>(a) | static_cast<int>(b));
}

inline bool operator&(KeyModifier a, KeyModifier b) {
    return (static_cast<int>(a) & static_cast<int>(b)) != 0;
}

struct KeyBinding {
    int key = 0;
    KeyModifier modifiers = KeyModifier::None;
    std::string description;
    std::function<void()> callback;
    bool enabled = true;
};

class KeyboardShortcuts {
public:
    static KeyboardShortcuts& Get();

    void RegisterShortcut(const std::string& id, int key, KeyModifier modifiers,
                          const std::string& description, std::function<void()> callback);
    void UnregisterShortcut(const std::string& id);

    bool ProcessKeyPress(int key, int mods);

    void SetEnabled(const std::string& id, bool enabled);
    void EnableCategory(const std::string& category, bool enabled);

    const KeyBinding* GetShortcut(const std::string& id) const;
    std::vector<KeyBinding> GetAllShortcuts() const;
    std::vector<KeyBinding> GetShortcutsByCategory(const std::string& category) const;

    void SaveToFile(const std::string& filepath);
    void LoadFromFile(const std::string& filepath);

    void RegisterDefaultShortcuts();

private:
    KeyboardShortcuts() = default;

    KeyModifier GetModifiersFromGLFW(int mods);
    uint64_t MakeKey(int key, KeyModifier modifiers);

    std::unordered_map<std::string, KeyBinding> m_Shortcuts;
    std::unordered_map<uint64_t, std::string> m_KeyToId;
    std::unordered_map<std::string, std::vector<std::string>> m_Categories;
};

} // namespace ProImageEditor
