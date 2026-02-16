#include "tools/Tool.hpp"

namespace ProImageEditor {

Tool::Tool(const std::string& name, ToolType type)
    : m_Name(name)
    , m_Type(type) {}

} // namespace ProImageEditor
