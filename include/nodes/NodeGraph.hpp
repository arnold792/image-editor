#pragma once

#include "Node.hpp"
#include <vector>
#include <unordered_set>
#include <memory>
#include <functional>

namespace ProImageEditor {

struct NodeConnection {
    uint64_t sourceNodeID;
    uint64_t sourcePin;
    uint64_t destNodeID;
    uint64_t destPin;
    
    bool operator==(const NodeConnection& other) const {
        return sourceNodeID == other.sourceNodeID && 
               sourcePin == other.sourcePin &&
               destNodeID == other.destNodeID && 
               destPin == other.destPin;
    }
};

class NodeGraph {
public:
    using GraphChangedCallback = std::function<void()>;
    using ProcessCompleteCallback = std::function<void(std::shared_ptr<Texture>)>;
    
    NodeGraph(const std::string& name = "Node Graph");
    ~NodeGraph();
    
    // Node management
    void AddNode(Node::Ptr node);
    void RemoveNode(Node::Ptr node);
    void RemoveNode(uint64_t nodeID);
    
    Node::Ptr GetNode(uint64_t id) const;
    const std::vector<Node::Ptr>& GetNodes() const { return m_Nodes; }
    
    // Connections
    bool Connect(uint64_t sourceNode, const std::string& sourcePin,
                 uint64_t destNode, const std::string& destPin);
    bool Connect(std::shared_ptr<NodePin> source, std::shared_ptr<NodePin> dest);
    void Disconnect(std::shared_ptr<NodePin> pin);
    void DisconnectAll(Node::Ptr node);
    
    bool CanConnect(std::shared_ptr<NodePin> source, std::shared_ptr<NodePin> dest) const;
    bool WouldCreateCycle(std::shared_ptr<NodePin> source, std::shared_ptr<NodePin> dest) const;
    
    const std::vector<NodeConnection>& GetConnections() const { return m_Connections; }
    
    // Output node
    void SetOutputNode(Node::Ptr node) { m_OutputNode = node; }
    Node::Ptr GetOutputNode() const { return m_OutputNode; }
    
    // Processing
    void Process();
    void ProcessAsync(ProcessCompleteCallback callback);
    bool IsProcessing() const { return m_IsProcessing; }
    void CancelProcessing();
    
    // Get processing order
    std::vector<Node::Ptr> GetTopologicalOrder() const;
    
    // Selection
    std::vector<Node::Ptr> GetSelectedNodes() const;
    void SelectNode(Node::Ptr node, bool addToSelection = false);
    void DeselectAll();
    void SelectAll();
    void DeleteSelected();
    
    // Clipboard
    void CopySelected();
    void Paste();
    void Cut();
    void Duplicate();
    
    // View state
    glm::vec2 GetViewOffset() const { return m_ViewOffset; }
    void SetViewOffset(const glm::vec2& offset) { m_ViewOffset = offset; }
    float GetViewZoom() const { return m_ViewZoom; }
    void SetViewZoom(float zoom) { m_ViewZoom = glm::clamp(zoom, 0.1f, 4.0f); }
    
    // Dirty tracking
    void MarkDirty() { m_Dirty = true; }
    bool IsDirty() const { return m_Dirty; }
    
    // Callbacks
    void SetChangedCallback(GraphChangedCallback callback) { m_OnChanged = callback; }
    
    // Serialization
    void Serialize(class Serializer& serializer) const;
    void Deserialize(class Deserializer& deserializer);
    
    void Clear();
    const std::string& GetName() const { return m_Name; }
    void SetName(const std::string& name) { m_Name = name; }

private:
    void TopologicalSortUtil(Node::Ptr node, 
                             std::unordered_set<uint64_t>& visited,
                             std::vector<Node::Ptr>& sorted) const;
    void PropagateValues();
    
    std::string m_Name;
    std::vector<Node::Ptr> m_Nodes;
    std::vector<NodeConnection> m_Connections;
    Node::Ptr m_OutputNode;
    
    glm::vec2 m_ViewOffset = glm::vec2(0.0f);
    float m_ViewZoom = 1.0f;
    
    bool m_Dirty = false;
    bool m_IsProcessing = false;
    
    GraphChangedCallback m_OnChanged;
    
    // Clipboard
    std::vector<Node::Ptr> m_Clipboard;
};

} // namespace ProImageEditor