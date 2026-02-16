#include "utils/CommandHistory.hpp"
#include "layers/Layer.hpp"
#include "filters/Filter.hpp"
#include <algorithm>
#include <numeric>
#include <cstring>

namespace ProImageEditor {

void CommandHistory::Execute(Command::Ptr command) {
    if (!m_UndoStack.empty() && m_UndoStack.back()->CanMergeWith(*command)) {
        m_UndoStack.back()->MergeWith(*command);
    } else {
        command->Execute();
        m_UndoStack.push_back(command);
    }
    
    m_RedoStack.clear();
    
    TrimHistory();
    
    NotifyChanged();
}

void CommandHistory::Undo() {
    if (m_UndoStack.empty()) return;
    
    auto command = m_UndoStack.back();
    m_UndoStack.pop_back();
    
    command->Undo();
    m_RedoStack.push_back(command);
    
    NotifyChanged();
}

void CommandHistory::Redo() {
    if (m_RedoStack.empty()) return;
    
    auto command = m_RedoStack.back();
    m_RedoStack.pop_back();
    
    command->Redo();
    m_UndoStack.push_back(command);
    
    NotifyChanged();
}

void CommandHistory::Clear() {
    m_UndoStack.clear();
    m_RedoStack.clear();
    m_SavePointIndex = -1;
    NotifyChanged();
}

void CommandHistory::UndoMultiple(int count) {
    for (int i = 0; i < count && CanUndo(); i++) {
        Undo();
    }
}

void CommandHistory::RedoMultiple(int count) {
    for (int i = 0; i < count && CanRedo(); i++) {
        Redo();
    }
}

std::vector<std::string> CommandHistory::GetUndoDescriptions() const {
    std::vector<std::string> descriptions;
    for (const auto& cmd : m_UndoStack) {
        descriptions.push_back(cmd->GetDescription());
    }
    return descriptions;
}

std::vector<std::string> CommandHistory::GetRedoDescriptions() const {
    std::vector<std::string> descriptions;
    for (const auto& cmd : m_RedoStack) {
        descriptions.push_back(cmd->GetDescription());
    }
    return descriptions;
}

size_t CommandHistory::GetTotalMemoryUsage() const {
    size_t total = 0;
    for (const auto& cmd : m_UndoStack) {
        total += cmd->GetMemorySize();
    }
    for (const auto& cmd : m_RedoStack) {
        total += cmd->GetMemorySize();
    }
    return total;
}

void CommandHistory::MarkSavePoint() {
    m_SavePointIndex = static_cast<int>(m_UndoStack.size());
}

void CommandHistory::TrimHistory() {
    while (m_UndoStack.size() > m_MaxCommands) {
        m_UndoStack.erase(m_UndoStack.begin());
        if (m_SavePointIndex > 0) m_SavePointIndex--;
    }
    
    size_t maxBytes = m_MaxMemoryMB * 1024 * 1024;
    while (GetTotalMemoryUsage() > maxBytes && m_UndoStack.size() > 1) {
        m_UndoStack.erase(m_UndoStack.begin());
        if (m_SavePointIndex > 0) m_SavePointIndex--;
    }
}

void CommandHistory::NotifyChanged() {
    if (m_OnChanged) {
        m_OnChanged();
    }
}

// ImageEditCommand implementation
void ImageEditCommand::Execute() {
    if (auto locked = m_Layer.lock()) {
        if (auto image = locked->GetImage()) {
            int x = std::max(0, m_AffectedRegion.x);
            int y = std::max(0, m_AffectedRegion.y);
            int w = std::min(m_AffectedRegion.z, static_cast<int>(image->GetWidth()) - x);
            int h = std::min(m_AffectedRegion.w, static_cast<int>(image->GetHeight()) - y);
            
            size_t pixelSize = image->GetBytesPerPixel();
            m_NewData.resize(w * h * pixelSize);
            
            const uint8_t* src = static_cast<const uint8_t*>(image->GetData());
            uint8_t* dst = m_NewData.data();
            
            size_t srcRowSize = image->GetWidth() * pixelSize;
            size_t dstRowSize = w * pixelSize;
            
            for (int row = 0; row < h; row++) {
                std::memcpy(
                    dst + row * dstRowSize,
                    src + (y + row) * srcRowSize + x * pixelSize,
                    dstRowSize
                );
            }
        }
    }
}

void ImageEditCommand::Undo() {
    if (auto locked = m_Layer.lock()) {
        if (auto image = locked->GetImage()) {
            int x = std::max(0, m_AffectedRegion.x);
            int y = std::max(0, m_AffectedRegion.y);
            int w = std::min(m_AffectedRegion.z, static_cast<int>(image->GetWidth()) - x);
            int h = std::min(m_AffectedRegion.w, static_cast<int>(image->GetHeight()) - y);
            
            size_t pixelSize = image->GetBytesPerPixel();
            
            uint8_t* dst = static_cast<uint8_t*>(image->GetData());
            const uint8_t* src = m_OriginalData.data();
            
            size_t dstRowSize = image->GetWidth() * pixelSize;
            size_t srcRowSize = w * pixelSize;
            
            for (int row = 0; row < h; row++) {
                std::memcpy(
                    dst + (y + row) * dstRowSize + x * pixelSize,
                    src + row * srcRowSize,
                    srcRowSize
                );
            }
            
            image->InvalidateGPU();
            locked->MarkDirty();
        }
    }
}

size_t ImageEditCommand::GetMemorySize() const {
    return sizeof(*this) + m_OriginalData.size() + m_NewData.size();
}

// FilterCommand implementation
void FilterCommand::Execute() {
}

void FilterCommand::Undo() {
    if (auto locked = m_Layer.lock()) {
        if (auto image = locked->GetImage()) {
            std::memcpy(image->GetData(), m_OriginalData.data(), m_OriginalData.size());
            image->InvalidateGPU();
            locked->MarkDirty();
        }
    }
}

size_t FilterCommand::GetMemorySize() const {
    return sizeof(*this) + m_OriginalData.size();
}

// TransformCommand implementation
void TransformCommand::Execute() {
    if (auto locked = m_Layer.lock()) {
        locked->SetTransform(m_NewTransform);
    }
}

void TransformCommand::Undo() {
    if (auto locked = m_Layer.lock()) {
        locked->SetTransform(m_OldTransform);
    }
}

} // namespace ProImageEditor
