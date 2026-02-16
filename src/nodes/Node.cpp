#include "nodes/Node.hpp"
#include "nodes/NodeGraph.hpp"
#include <algorithm>

namespace ProImageEditor {

uint64_t NodePin::s_NextID = 1;
uint64_t Node::s_NextID = 1;

NodePin::NodePin(const std::string& name, PinType type, PinDirection direction)
    : m_Name(name)
    , m_Type(type)
    , m_Direction(direction)
    , m_ID(s_NextID++)
{
}

void NodePin::Connect(std::shared_ptr<NodePin> other) {
    if (!other) return;
    
    // Check if already connected
    for (auto& conn : m_Connections) {
        if (auto locked = conn.lock()) {
            if (locked == other) return;
        }
    }
    
    m_Connections.push_back(other);
    
    // Add reverse connection
    other->m_Connections.push_back(shared_from_this());
}

void NodePin::Disconnect(std::shared_ptr<NodePin> other) {
    if (!other) return;
    
    m_Connections.erase(
        std::remove_if(m_Connections.begin(), m_Connections.end(),
            [&other](const std::weak_ptr<NodePin>& conn) {
                auto locked = conn.lock();
                return !locked || locked == other;
            }),
        m_Connections.end()
    );
    
    // Remove reverse connection
    other->m_Connections.erase(
        std::remove_if(other->m_Connections.begin(), other->m_Connections.end(),
            [this](const std::weak_ptr<NodePin>& conn) {
                auto locked = conn.lock();
                return !locked || locked.get() == this;
            }),
        other->m_Connections.end()
    );
}

void NodePin::DisconnectAll() {
    for (auto& conn : m_Connections) {
        if (auto locked = conn.lock()) {
            locked->m_Connections.erase(
                std::remove_if(locked->m_Connections.begin(), locked->m_Connections.end(),
                    [this](const std::weak_ptr<NodePin>& c) {
                        auto l = c.lock();
                        return !l || l.get() == this;
                    }),
                locked->m_Connections.end()
            );
        }
    }
    m_Connections.clear();
}

// Node implementation
Node::Node(const std::string& name, const std::string& category)
    : m_Name(name)
    , m_Category(category)
    , m_ID(s_NextID++)
{
}

void Node::AddInputPin(const std::string& name, PinType type) {
    auto pin = std::make_shared<NodePin>(name, type, PinDirection::Input);
    pin->SetOwner(this);
    m_Inputs.push_back(pin);
}

void Node::AddOutputPin(const std::string& name, PinType type) {
    auto pin = std::make_shared<NodePin>(name, type, PinDirection::Output);
    pin->SetOwner(this);
    m_Outputs.push_back(pin);
}

std::shared_ptr<NodePin> Node::GetInputPin(size_t index) const {
    if (index < m_Inputs.size()) {
        return m_Inputs[index];
    }
    return nullptr;
}

std::shared_ptr<NodePin> Node::GetInputPin(const std::string& name) const {
    for (const auto& pin : m_Inputs) {
        if (pin->GetName() == name) {
            return pin;
        }
    }
    return nullptr;
}

std::shared_ptr<NodePin> Node::GetOutputPin(size_t index) const {
    if (index < m_Outputs.size()) {
        return m_Outputs[index];
    }
    return nullptr;
}

std::shared_ptr<NodePin> Node::GetOutputPin(const std::string& name) const {
    for (const auto& pin : m_Outputs) {
        if (pin->GetName() == name) {
            return pin;
        }
    }
    return nullptr;
}

void Node::Process() {
    m_Dirty = false;
}

void Node::RenderContent() {
    // Default implementation - override in derived classes
}

void Node::RenderProperties() {
    // Default implementation - override to add property panel UI
}

// NodeFactory implementation
NodeFactory& NodeFactory::Get() {
    static NodeFactory instance;
    return instance;
}

void NodeFactory::Register(const std::string& typeName, const std::string& category, NodeFactoryFunc factory) {
    m_Factories[typeName] = { category, factory };
}

Node::Ptr NodeFactory::Create(const std::string& typeName) {
    auto it = m_Factories.find(typeName);
    if (it != m_Factories.end()) {
        return it->second.factory();
    }
    return nullptr;
}

std::vector<std::string> NodeFactory::GetNodeTypes() const {
    std::vector<std::string> types;
    for (const auto& [name, info] : m_Factories) {
        types.push_back(name);
    }
    return types;
}

std::vector<std::string> NodeFactory::GetNodeTypesInCategory(const std::string& category) const {
    std::vector<std::string> types;
    for (const auto& [name, info] : m_Factories) {
        if (info.category == category) {
            types.push_back(name);
        }
    }
    return types;
}

std::vector<std::string> NodeFactory::GetCategories() const {
    std::vector<std::string> categories;
    for (const auto& [name, info] : m_Factories) {
        if (std::find(categories.begin(), categories.end(), info.category) == categories.end()) {
            categories.push_back(info.category);
        }
    }
    return categories;
}

void Node::Serialize(Serializer& /*serializer*/) const {
    // TODO: Implement serialization
}

void Node::Deserialize(Deserializer& /*deserializer*/) {
    // TODO: Implement deserialization
}

} // namespace ProImageEditor
