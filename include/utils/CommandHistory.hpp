#pragma once

#include <memory>
#include <vector>
#include <string>
#include <functional>
#include <stack>
#include <cstdint>

#include <glm/vec4.hpp>               // for glm::ivec4
#include "layers/Layer.hpp"             // full Layer class (includes LayerTransform)
#include "filters/Filter.hpp"           // full Filter class

namespace ProImageEditor {

//----------------------------
// Base Command
//----------------------------
class Command {
public:
    using Ptr = std::shared_ptr<Command>;

    explicit Command(const std::string& description)
        : m_Description(description) {}
    virtual ~Command() = default;

    virtual void Execute() = 0;
    virtual void Undo() = 0;
    virtual void Redo() { Execute(); }

    // Merge consecutive similar commands (optional)
    virtual bool CanMergeWith(const Command& other) const { return false; }
    virtual void MergeWith(const Command& other) {}

    const std::string& GetDescription() const { return m_Description; }

    // Memory estimate for history management
    virtual size_t GetMemorySize() const { return sizeof(*this); }

protected:
    std::string m_Description;
};

//----------------------------
// Command History Manager
//----------------------------
class CommandHistory {
public:
    using HistoryChangedCallback = std::function<void()>;

    CommandHistory(size_t maxCommands = 100, size_t maxMemoryMB = 500)
        : m_MaxCommands(maxCommands), m_MaxMemoryMB(maxMemoryMB) {}
    ~CommandHistory() = default;

    void Execute(Command::Ptr command);

    bool CanUndo() const { return !m_UndoStack.empty(); }
    bool CanRedo() const { return !m_RedoStack.empty(); }

    void Undo();
    void Redo();
    void Clear();

    void UndoMultiple(int count);
    void RedoMultiple(int count);

    size_t GetUndoCount() const { return m_UndoStack.size(); }
    size_t GetRedoCount() const { return m_RedoStack.size(); }

    std::vector<std::string> GetUndoDescriptions() const;
    std::vector<std::string> GetRedoDescriptions() const;

    void SetHistoryChangedCallback(HistoryChangedCallback callback) { m_OnChanged = callback; }

    size_t GetTotalMemoryUsage() const;
    void SetMaxCommands(size_t max) { m_MaxCommands = max; TrimHistory(); }
    void SetMaxMemory(size_t maxMB) { m_MaxMemoryMB = maxMB; TrimHistory(); }

    void MarkSavePoint();
    bool IsAtSavePoint() const { return m_SavePointIndex == static_cast<int>(m_UndoStack.size() - 1); }
    bool HasChangedSinceSave() const { return !IsAtSavePoint(); }

private:
    void TrimHistory();
    void NotifyChanged();

    std::vector<Command::Ptr> m_UndoStack;
    std::vector<Command::Ptr> m_RedoStack;

    size_t m_MaxCommands;
    size_t m_MaxMemoryMB;

    int m_SavePointIndex = -1;
    HistoryChangedCallback m_OnChanged;
};

//----------------------------
// Layer Commands
//----------------------------
class LayerCommand : public Command {
public:
    enum class Type {
        Create,
        Delete,
        Move,
        Duplicate,
        Merge
    };

    LayerCommand(const std::string& description, Type type)
        : Command(description), m_Type(type) {}

    void Execute() override {}
    void Undo() override {}

private:
    Type m_Type;
};

//----------------------------
// Image Edit Commands
//----------------------------
class ImageEditCommand : public Command {
public:
    ImageEditCommand(const std::string& description, std::shared_ptr<Layer> layer,
                     const glm::ivec4& affectedRegion)
        : Command(description), m_Layer(layer), m_AffectedRegion(affectedRegion) {}

    void Execute() override;
    void Undo() override;
    size_t GetMemorySize() const override;

private:
    std::weak_ptr<Layer> m_Layer;
    glm::ivec4 m_AffectedRegion;
    std::vector<uint8_t> m_OriginalData;
    std::vector<uint8_t> m_NewData;
};

//----------------------------
// Filter Commands
//----------------------------
class FilterCommand : public Command {
public:
    FilterCommand(const std::string& description, std::shared_ptr<Layer> layer,
                  std::shared_ptr<Filter> filter)
        : Command(description), m_Layer(layer), m_Filter(filter) {}

    void Execute() override;
    void Undo() override;
    size_t GetMemorySize() const override;

private:
    std::weak_ptr<Layer> m_Layer;
    std::shared_ptr<Filter> m_Filter;
    std::vector<uint8_t> m_OriginalData;
};

//----------------------------
// Transform Commands
//----------------------------
class TransformCommand : public Command {
public:
    TransformCommand(const std::string& description, std::shared_ptr<Layer> layer,
                     const LayerTransform& oldTransform,
                     const LayerTransform& newTransform)
        : Command(description), m_Layer(layer), m_OldTransform(oldTransform), m_NewTransform(newTransform) {}

    void Execute() override;
    void Undo() override;

private:
    std::weak_ptr<Layer> m_Layer;
    LayerTransform m_OldTransform;
    LayerTransform m_NewTransform;
};

//----------------------------
// Compound Commands (group of commands)
//----------------------------
class CompoundCommand : public Command {
public:
    explicit CompoundCommand(const std::string& description)
        : Command(description) {}

    void AddCommand(Command::Ptr command) { m_Commands.push_back(command); }

    void Execute() override {
        for (auto& cmd : m_Commands) cmd->Execute();
    }
    void Undo() override {
        for (auto it = m_Commands.rbegin(); it != m_Commands.rend(); ++it) (*it)->Undo();
    }
    size_t GetMemorySize() const override {
        size_t total = sizeof(*this);
        for (auto& cmd : m_Commands) total += cmd->GetMemorySize();
        return total;
    }

private:
    std::vector<Command::Ptr> m_Commands;
};

} // namespace ProImageEditor
