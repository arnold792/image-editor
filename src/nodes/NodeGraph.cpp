#include "nodes/NodeGraph.hpp"
#include <algorithm>
#include <queue>

namespace ProImageEditor {

NodeGraph::NodeGraph(const std::string& name)
    : m_Name(name)
{
}

NodeGraph::~NodeGraph() {
    Clear();
}

void NodeGraph::AddNode(Node::Ptr node) {
    node->SetGraph(this);
    m_Nodes.push_back(node);
    MarkDirty();
}

void NodeGraph::RemoveNode(Node::Ptr node) {
    // Disconnect all pins
    DisconnectAll(node);
    
    // Remove from nodes list
    auto it = std::find(m_Nodes.begin(), m_Nodes.end(), node);
    if (it != m_Nodes.end()) {
        (*it)->SetGraph(nullptr);
        m_Nodes.erase(it);
    }
    
    // Clear output node if this was it
    if (m_OutputNode == node) {
        m_OutputNode = nullptr;
    }
    
    MarkDirty();
}

void NodeGraph::RemoveNode(uint64_t nodeID) {
    auto node = GetNode(nodeID);
    if (node) {
        RemoveNode(node);
    }
}

Node::Ptr NodeGraph::GetNode(uint64_t id) const {
    for (const auto& node : m_Nodes) {
        if (node->GetID() == id) {
            return node;
        }
    }
    return nullptr;
}

bool NodeGraph::Connect(uint64_t sourceNode, const std::string& sourcePin,
                        uint64_t destNode, const std::string& destPin) {
    auto srcNode = GetNode(sourceNode);
    auto dstNode = GetNode(destNode);
    
    if (!srcNode || !dstNode) return false;
    
    auto srcPin = srcNode->GetOutputPin(sourcePin);
    auto dstPin = dstNode->GetInputPin(destPin);
    
    return Connect(srcPin, dstPin);
}

bool NodeGraph::Connect(std::shared_ptr<NodePin> source, std::shared_ptr<NodePin> dest) {
    if (!CanConnect(source, dest)) {
        return false;
    }
    
    // Disconnect existing connection on input
    if (dest->GetDirection() == PinDirection::Input && dest->IsConnected()) {
        Disconnect(dest);
    }
    
    source->Connect(dest);
    
    // Add to connections list
    NodeConnection conn;
    conn.sourceNodeID = source->GetOwner()->GetID();
    conn.sourcePin = source->GetID();
    conn.destNodeID = dest->GetOwner()->GetID();
    conn.destPin = dest->GetID();
    m_Connections.push_back(conn);
    
    // Mark destination node as dirty
    dest->GetOwner()->MarkDirty();
    
    MarkDirty();
    return true;
}

void NodeGraph::Disconnect(std::shared_ptr<NodePin> pin) {
    pin->DisconnectAll();
    
    // Remove from connections list
    uint64_t pinID = pin->GetID();
    m_Connections.erase(
        std::remove_if(m_Connections.begin(), m_Connections.end(),
            [pinID](const NodeConnection& conn) {
                return conn.sourcePin == pinID || conn.destPin == pinID;
            }),
        m_Connections.end()
    );
    
    MarkDirty();
}

void NodeGraph::DisconnectAll(Node::Ptr node) {
    for (auto& pin : node->GetInputPins()) {
        Disconnect(pin);
    }
    for (auto& pin : node->GetOutputPins()) {
        Disconnect(pin);
    }
}

bool NodeGraph::CanConnect(std::shared_ptr<NodePin> source, std::shared_ptr<NodePin> dest) const {
    if (!source || !dest) return false;
    if (source->GetOwner() == dest->GetOwner()) return false;
    if (source->GetDirection() == dest->GetDirection()) return false;
    
    // Type compatibility check
    if (source->GetType() != dest->GetType() && 
        source->GetType() != PinType::Any && 
        dest->GetType() != PinType::Any) {
        return false;
    }
    
    // Check for cycles
    if (WouldCreateCycle(source, dest)) {
        return false;
    }
    
    return true;
}

bool NodeGraph::WouldCreateCycle(std::shared_ptr<NodePin> source, std::shared_ptr<NodePin> dest) const {
    // BFS from dest node to see if we can reach source node
    std::queue<Node*> toVisit;
    std::unordered_set<uint64_t> visited;
    
    toVisit.push(source->GetOwner());
    
    while (!toVisit.empty()) {
        Node* current = toVisit.front();
        toVisit.pop();
        
        if (visited.count(current->GetID())) continue;
        visited.insert(current->GetID());
        
        if (current == dest->GetOwner()) {
            return true; // Cycle detected
        }
        
        // Add all nodes connected to outputs
        for (const auto& pin : current->GetOutputPins()) {
            for (const auto& conn : pin->GetConnections()) {
                if (auto locked = conn.lock()) {
                    toVisit.push(locked->GetOwner());
                }
            }
        }
    }
    
    return false;
}

void NodeGraph::Process() {
    // Get topological order
    auto order = GetTopologicalOrder();
    
    // Process nodes in order
    for (auto& node : order) {
        // Propagate values from connected input pins
        for (auto& inputPin : node->GetInputPins()) {
            if (inputPin->IsConnected()) {
                auto& connections = inputPin->GetConnections();
                if (!connections.empty()) {
                    if (auto sourcePin = connections[0].lock()) {
                        inputPin->SetValue(sourcePin->GetValue());
                    }
                }
            }
        }
        
        // Process the node
        node->Process();
    }
    
    m_Dirty = false;
}

std::vector<Node::Ptr> NodeGraph::GetTopologicalOrder() const {
    std::vector<Node::Ptr> sorted;
    std::unordered_set<uint64_t> visited;
    
    for (const auto& node : m_Nodes) {
        TopologicalSortUtil(node, visited, sorted);
    }
    
    std::reverse(sorted.begin(), sorted.end());
    return sorted;
}

void NodeGraph::TopologicalSortUtil(Node::Ptr node,
                                     std::unordered_set<uint64_t>& visited,
                                     std::vector<Node::Ptr>& sorted) const {
    if (visited.count(node->GetID())) return;
    visited.insert(node->GetID());
    
    // Visit all dependent nodes (nodes connected to outputs)
    for (const auto& pin : node->GetOutputPins()) {
        for (const auto& conn : pin->GetConnections()) {
            if (auto destPin = conn.lock()) {
                auto destNode = GetNode(destPin->GetOwner()->GetID());
                if (destNode) {
                    TopologicalSortUtil(destNode, visited, sorted);
                }
            }
        }
    }
    
    sorted.push_back(node);
}

std::vector<Node::Ptr> NodeGraph::GetSelectedNodes() const {
    std::vector<Node::Ptr> selected;
    for (const auto& node : m_Nodes) {
        if (node->IsSelected()) {
            selected.push_back(node);
        }
    }
    return selected;
}

void NodeGraph::SelectNode(Node::Ptr node, bool addToSelection) {
    if (!addToSelection) {
        DeselectAll();
    }
    node->SetSelected(true);
}

void NodeGraph::DeselectAll() {
    for (auto& node : m_Nodes) {
        node->SetSelected(false);
    }
}

void NodeGraph::SelectAll() {
    for (auto& node : m_Nodes) {
        node->SetSelected(true);
    }
}

void NodeGraph::DeleteSelected() {
    auto selected = GetSelectedNodes();
    for (auto& node : selected) {
        RemoveNode(node);
    }
}

void NodeGraph::Clear() {
    m_Connections.clear();
    for (auto& node : m_Nodes) {
        node->SetGraph(nullptr);
    }
    m_Nodes.clear();
    m_OutputNode = nullptr;
    m_Dirty = false;
}

} // namespace ProImageEditor
