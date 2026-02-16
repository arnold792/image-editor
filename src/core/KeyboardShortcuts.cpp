#include "core/KeyboardShortcuts.hpp"

#include "core/Application.hpp"
#include "image/ImageIO.hpp"
#include "layers/LayerStack.hpp"
#include "tools/Tool.hpp"
#include "tools/ToolManager.hpp"
#include "utils/CommandHistory.hpp"
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <fstream>
#include <iostream>
#include <sstream>

namespace ProImageEditor {

namespace {
std::string GetCategoryFromId(const std::string& id) {
    const size_t dot = id.find('.');
    if (dot == std::string::npos) {
        return "general";
    }
    return id.substr(0, dot);
}
} // namespace

KeyboardShortcuts& KeyboardShortcuts::Get() {
    static KeyboardShortcuts instance;
    return instance;
}

void KeyboardShortcuts::RegisterShortcut(const std::string& id, int key, KeyModifier modifiers,
                                         const std::string& description, std::function<void()> callback) {
    auto existing = m_Shortcuts.find(id);
    if (existing != m_Shortcuts.end()) {
        m_KeyToId.erase(MakeKey(existing->second.key, existing->second.modifiers));
    }

    KeyBinding binding;
    binding.key = key;
    binding.modifiers = modifiers;
    binding.description = description;
    binding.callback = std::move(callback);
    binding.enabled = true;

    m_Shortcuts[id] = std::move(binding);
    m_KeyToId[MakeKey(key, modifiers)] = id;
    m_Categories[GetCategoryFromId(id)].push_back(id);
}

void KeyboardShortcuts::UnregisterShortcut(const std::string& id) {
    const auto it = m_Shortcuts.find(id);
    if (it == m_Shortcuts.end()) {
        return;
    }

    m_KeyToId.erase(MakeKey(it->second.key, it->second.modifiers));
    m_Shortcuts.erase(it);
}

bool KeyboardShortcuts::ProcessKeyPress(int key, int mods) {
    const KeyModifier modifiers = GetModifiersFromGLFW(mods);
    const uint64_t keyHash = MakeKey(key, modifiers);

    const auto it = m_KeyToId.find(keyHash);
    if (it == m_KeyToId.end()) {
        return false;
    }

    const auto shortcutIt = m_Shortcuts.find(it->second);
    if (shortcutIt == m_Shortcuts.end() || !shortcutIt->second.enabled || !shortcutIt->second.callback) {
        return false;
    }

    shortcutIt->second.callback();
    return true;
}

void KeyboardShortcuts::SetEnabled(const std::string& id, bool enabled) {
    const auto it = m_Shortcuts.find(id);
    if (it != m_Shortcuts.end()) {
        it->second.enabled = enabled;
    }
}

void KeyboardShortcuts::EnableCategory(const std::string& category, bool enabled) {
    const auto categoryIt = m_Categories.find(category);
    if (categoryIt == m_Categories.end()) {
        return;
    }

    for (const auto& id : categoryIt->second) {
        SetEnabled(id, enabled);
    }
}

const KeyBinding* KeyboardShortcuts::GetShortcut(const std::string& id) const {
    const auto it = m_Shortcuts.find(id);
    if (it == m_Shortcuts.end()) {
        return nullptr;
    }
    return &it->second;
}

std::vector<KeyBinding> KeyboardShortcuts::GetAllShortcuts() const {
    std::vector<KeyBinding> shortcuts;
    shortcuts.reserve(m_Shortcuts.size());
    for (const auto& [id, binding] : m_Shortcuts) {
        (void)id;
        shortcuts.push_back(binding);
    }
    return shortcuts;
}

std::vector<KeyBinding> KeyboardShortcuts::GetShortcutsByCategory(const std::string& category) const {
    std::vector<KeyBinding> result;
    const auto categoryIt = m_Categories.find(category);
    if (categoryIt == m_Categories.end()) {
        return result;
    }

    for (const auto& id : categoryIt->second) {
        const auto shortcutIt = m_Shortcuts.find(id);
        if (shortcutIt != m_Shortcuts.end()) {
            result.push_back(shortcutIt->second);
        }
    }

    return result;
}

void KeyboardShortcuts::SaveToFile(const std::string& filepath) {
    std::ofstream out(filepath);
    if (!out) {
        return;
    }

    for (const auto& [id, binding] : m_Shortcuts) {
        out << id << " " << binding.key << " " << static_cast<int>(binding.modifiers) << " "
            << (binding.enabled ? 1 : 0) << "\n";
    }
}

void KeyboardShortcuts::LoadFromFile(const std::string& filepath) {
    std::ifstream in(filepath);
    if (!in) {
        return;
    }

    std::string id;
    int key = 0;
    int modifiers = 0;
    int enabled = 0;
    while (in >> id >> key >> modifiers >> enabled) {
        auto it = m_Shortcuts.find(id);
        if (it == m_Shortcuts.end()) {
            continue;
        }

        m_KeyToId.erase(MakeKey(it->second.key, it->second.modifiers));
        it->second.key = key;
        it->second.modifiers = static_cast<KeyModifier>(modifiers);
        it->second.enabled = (enabled != 0);
        m_KeyToId[MakeKey(it->second.key, it->second.modifiers)] = id;
    }
}

KeyModifier KeyboardShortcuts::GetModifiersFromGLFW(int mods) {
    KeyModifier result = KeyModifier::None;

    if (mods & GLFW_MOD_CONTROL) result = result | KeyModifier::Ctrl;
    if (mods & GLFW_MOD_SHIFT) result = result | KeyModifier::Shift;
    if (mods & GLFW_MOD_ALT) result = result | KeyModifier::Alt;
    if (mods & GLFW_MOD_SUPER) result = result | KeyModifier::Super;

    return result;
}

uint64_t KeyboardShortcuts::MakeKey(int key, KeyModifier modifiers) {
    return (static_cast<uint64_t>(key) << 32) | static_cast<uint32_t>(modifiers);
}

void KeyboardShortcuts::RegisterDefaultShortcuts() {
    RegisterShortcut("file.new", GLFW_KEY_N, KeyModifier::Ctrl,
                     "New Project", []() { Application::Get().NewProject(2048, 2048, 16); });

    RegisterShortcut("file.open", GLFW_KEY_O, KeyModifier::Ctrl, "Open File", []() {
        const auto filepath = ImageIO::OpenFileDialog("Open Image");
        if (!filepath.empty()) {
            auto image = ImageIO::LoadImage(filepath);
            if (image) {
                Application::Get().GetLayerStack().CreateLayerFromImage(image, filepath);
            }
        }
    });

    RegisterShortcut("file.save", GLFW_KEY_S, KeyModifier::Ctrl, "Save Project", []() {
        Application::Get().SaveProject("untitled.pie");
    });

    RegisterShortcut("file.save_as", GLFW_KEY_S, KeyModifier::Ctrl | KeyModifier::Shift, "Save As", []() {
        const auto filepath = ImageIO::SaveFileDialog("Save Project");
        if (!filepath.empty()) {
            Application::Get().SaveProject(filepath);
        }
    });

    RegisterShortcut("file.export", GLFW_KEY_E, KeyModifier::Ctrl | KeyModifier::Shift, "Export Image", []() {
        const auto filepath = ImageIO::SaveFileDialog("Export Image", ImageFormat::PNG);
        if (!filepath.empty()) {
            Application::Get().ExportImage(filepath, ImageIO::GetFormatExtension(ImageIO::DetectFormat(filepath)));
        }
    });

    RegisterShortcut("file.import", GLFW_KEY_I, KeyModifier::Ctrl | KeyModifier::Shift, "Import as Layer", []() {
        ImageIO::HandleFileDrop(ImageIO::OpenMultipleFilesDialog("Import Images"));
    });

    RegisterShortcut("edit.undo", GLFW_KEY_Z, KeyModifier::Ctrl, "Undo", []() {
        Application::Get().GetCommandHistory().Undo();
    });

    RegisterShortcut("edit.redo", GLFW_KEY_Z, KeyModifier::Ctrl | KeyModifier::Shift, "Redo", []() {
        Application::Get().GetCommandHistory().Redo();
    });

    RegisterShortcut("edit.redo_alt", GLFW_KEY_Y, KeyModifier::Ctrl, "Redo (Alt)", []() {
        Application::Get().GetCommandHistory().Redo();
    });

    RegisterShortcut("layer.new", GLFW_KEY_N, KeyModifier::Ctrl | KeyModifier::Shift, "New Layer", []() {
        Application::Get().GetLayerStack().CreateLayer();
    });

    RegisterShortcut("layer.duplicate", GLFW_KEY_J, KeyModifier::Ctrl, "Duplicate Layer", []() {
        auto& stack = Application::Get().GetLayerStack();
        if (auto layer = stack.GetActiveLayer()) {
            stack.DuplicateLayer(layer);
        }
    });

    RegisterShortcut("layer.delete", GLFW_KEY_DELETE, KeyModifier::None, "Delete Layer", []() {
        auto& stack = Application::Get().GetLayerStack();
        if (auto layer = stack.GetActiveLayer()) {
            stack.RemoveLayer(layer);
        }
    });

    RegisterShortcut("layer.merge_down", GLFW_KEY_E, KeyModifier::Ctrl, "Merge Down", []() {
        auto& stack = Application::Get().GetLayerStack();
        if (auto layer = stack.GetActiveLayer()) {
            stack.MergeDown(layer);
        }
    });

    RegisterShortcut("layer.flatten", GLFW_KEY_F, KeyModifier::Ctrl | KeyModifier::Shift, "Flatten Image", []() {
        Application::Get().GetLayerStack().FlattenImage();
    });

    RegisterShortcut("select.all", GLFW_KEY_A, KeyModifier::Ctrl, "Select All", []() {
        Application::Get().GetLayerStack().SelectAll();
    });

    RegisterShortcut("select.deselect", GLFW_KEY_D, KeyModifier::Ctrl, "Deselect", []() {
        Application::Get().GetLayerStack().DeselectAll();
    });

    RegisterShortcut("tool.brush", GLFW_KEY_B, KeyModifier::None, "Brush Tool", []() {
        Application::Get().GetToolManager().SetActiveTool(ToolType::Brush);
    });

    RegisterShortcut("tool.eraser", GLFW_KEY_E, KeyModifier::None, "Eraser Tool", []() {
        Application::Get().GetToolManager().SetActiveTool(ToolType::Eraser);
    });

    RegisterShortcut("tool.clone", GLFW_KEY_S, KeyModifier::None, "Clone Tool", []() {
        Application::Get().GetToolManager().SetActiveTool(ToolType::Clone);
    });

    RegisterShortcut("tool.select_rect", GLFW_KEY_M, KeyModifier::None, "Rectangle Select", []() {
        Application::Get().GetToolManager().SetActiveTool(ToolType::RectSelect);
    });

    RegisterShortcut("tool.select_lasso", GLFW_KEY_L, KeyModifier::None, "Lasso Select", []() {
        Application::Get().GetToolManager().SetActiveTool(ToolType::LassoSelect);
    });

    RegisterShortcut("tool.magic_wand", GLFW_KEY_W, KeyModifier::None, "Magic Wand", []() {
        Application::Get().GetToolManager().SetActiveTool(ToolType::MagicWand);
    });

    RegisterShortcut("tool.eyedropper", GLFW_KEY_I, KeyModifier::None, "Eyedropper", []() {
        Application::Get().GetToolManager().SetActiveTool(ToolType::ColorPicker);
    });

    RegisterShortcut("color.swap", GLFW_KEY_X, KeyModifier::None, "Swap Foreground/Background", []() {
        Application::Get().GetToolManager().SwapColors();
    });

    RegisterShortcut("color.default", GLFW_KEY_D, KeyModifier::None, "Default Colors", []() {
        std::cout << "Default colors shortcut triggered." << std::endl;
    });

    std::cout << "Default keyboard shortcuts registered" << std::endl;
}

} // namespace ProImageEditor
