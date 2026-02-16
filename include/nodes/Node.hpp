#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <variant>
#include <any>
#include <glm/glm.hpp>

namespace ProImageEditor {

// Forward declarations
class NodeGraph;
class NodePin;
class Texture;

enum class PinType {
    Image,
    Float,
    Int,
    Bool,
    Vec2,
    Vec3,
    Vec4,
    Color,
    Mask,
    Any
};

enum class PinDirection {
    Input,
    Output
};

struct PinValue {
    std::variant<
        std::shared_ptr<Texture>,
        float,
        int,
        bool,
        glm::vec2,
        glm::vec3,
        glm::vec4
    > value;
    
    template<typename T>
    T Get() const { return std::get<T>(value); }
    
    template<typename T>
    void Set(T val) { value = val; }
};

class NodePin : public std::enable_shared_from_this<NodePin> {
public:
    NodePin(const std::string& name, PinType type, PinDirection direction);
    
    const std::string& GetName() const { return m_Name; }
    PinType GetType() const { return m_Type; }
    PinDirection GetDirection() const { return m_Direction; }
    
    bool IsConnected() const { return !m_Connections.empty(); }
    const std::vector<std::weak_ptr<NodePin>>& GetConnections() const { return m_Connections; }
    
    void Connect(std::shared_ptr<NodePin> other);
    void Disconnect(std::shared_ptr<NodePin> other);
    void DisconnectAll();
    
    PinValue GetValue() const { return m_Value; }
    void SetValue(const PinValue& value) { m_Value = value; }
    
    class Node* GetOwner() const { return m_Owner; }
    void SetOwner(class Node* owner) { m_Owner = owner; }
    
    uint64_t GetID() const { return m_ID; }

private:
    std::string m_Name;
    PinType m_Type;
    PinDirection m_Direction;
    PinValue m_Value;
    std::vector<std::weak_ptr<NodePin>> m_Connections;
    class Node* m_Owner = nullptr;
    uint64_t m_ID;
    
    static uint64_t s_NextID;
};

class Node : public std::enable_shared_from_this<Node> {
public:
    using Ptr = std::shared_ptr<Node>;
    using ProcessCallback = std::function<void(Node&)>;
    
    Node(const std::string& name, const std::string& category = "General");
    virtual ~Node() = default;
    
    // Identification
    const std::string& GetName() const { return m_Name; }
    void SetName(const std::string& name) { m_Name = name; }
    const std::string& GetCategory() const { return m_Category; }
    uint64_t GetID() const { return m_ID; }
    
    // Pins
    void AddInputPin(const std::string& name, PinType type);
    void AddOutputPin(const std::string& name, PinType type);
    
    std::shared_ptr<NodePin> GetInputPin(size_t index) const;
    std::shared_ptr<NodePin> GetInputPin(const std::string& name) const;
    std::shared_ptr<NodePin> GetOutputPin(size_t index) const;
    std::shared_ptr<NodePin> GetOutputPin(const std::string& name) const;
    
    const std::vector<std::shared_ptr<NodePin>>& GetInputPins() const { return m_Inputs; }
    const std::vector<std::shared_ptr<NodePin>>& GetOutputPins() const { return m_Outputs; }
    
    // UI position
    glm::vec2 GetPosition() const { return m_Position; }
    void SetPosition(const glm::vec2& pos) { m_Position = pos; }
    glm::vec2 GetSize() const { return m_Size; }
    void SetSize(const glm::vec2& size) { m_Size = size; }
    
    // Processing
    virtual void Process();
    bool IsDirty() const { return m_Dirty; }
    void MarkDirty() { m_Dirty = true; }
    void ClearDirty() { m_Dirty = false; }
    
    // Preview
    std::shared_ptr<Texture> GetPreviewTexture() const { return m_PreviewTexture; }
    void SetPreviewEnabled(bool enabled) { m_PreviewEnabled = enabled; }
    bool IsPreviewEnabled() const { return m_PreviewEnabled; }
    
    // Selection
    bool IsSelected() const { return m_Selected; }
    void SetSelected(bool selected) { m_Selected = selected; }
    
    // Serialization
    virtual void Serialize(class Serializer& serializer) const;
    virtual void Deserialize(class Deserializer& deserializer);
    
    // UI rendering (called by node editor)
    virtual void RenderContent();
    virtual void RenderProperties();
    
    // Graph
    NodeGraph* GetGraph() const { return m_Graph; }
    void SetGraph(NodeGraph* graph) { m_Graph = graph; }

protected:
    std::string m_Name;
    std::string m_Category;
    uint64_t m_ID;
    
    std::vector<std::shared_ptr<NodePin>> m_Inputs;
    std::vector<std::shared_ptr<NodePin>> m_Outputs;
    
    glm::vec2 m_Position = glm::vec2(0.0f);
    glm::vec2 m_Size = glm::vec2(200.0f, 100.0f);
    
    bool m_Dirty = true;
    bool m_Selected = false;
    bool m_PreviewEnabled = true;
    
    std::shared_ptr<Texture> m_PreviewTexture;
    NodeGraph* m_Graph = nullptr;
    
    static uint64_t s_NextID;
};

// Node factory registration
using NodeFactoryFunc = std::function<Node::Ptr()>;

class NodeFactory {
public:
    static NodeFactory& Get();
    
    void Register(const std::string& typeName, const std::string& category, NodeFactoryFunc factory);
    Node::Ptr Create(const std::string& typeName);
    
    std::vector<std::string> GetNodeTypes() const;
    std::vector<std::string> GetNodeTypesInCategory(const std::string& category) const;
    std::vector<std::string> GetCategories() const;

private:
    struct NodeTypeInfo {
        std::string category;
        NodeFactoryFunc factory;
    };
    std::unordered_map<std::string, NodeTypeInfo> m_Factories;
};

// Registration macro
#define REGISTER_NODE(TypeName, Category) \
    static bool _registered_##TypeName = []() { \
        NodeFactory::Get().Register(#TypeName, Category, []() { return std::make_shared<TypeName>(); }); \
        return true; \
    }()

} // namespace ProImageEditor