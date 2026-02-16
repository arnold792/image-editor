#pragma once

#include <string>
#include <memory>
#include <vector>
#include <glm/glm.hpp>
#include "image/Image.hpp"
#include "graphics/Framebuffer.hpp"
#include "BlendModes.hpp"

namespace ProImageEditor {

// Forward declarations
class LayerMask;
class Filter;
class LayerGroup;

enum class LayerType {
    Raster,
    Adjustment,
    Group,
    Text,
    Shape,
    SmartObject
};

struct LayerTransform {
    glm::vec2 position = glm::vec2(0.0f);
    glm::vec2 scale = glm::vec2(1.0f);
    float rotation = 0.0f;
    glm::vec2 pivot = glm::vec2(0.5f);
    
    glm::mat4 GetMatrix() const;
    glm::mat4 GetInverseMatrix() const;
};

class Layer : public std::enable_shared_from_this<Layer> {
public:
    using Ptr = std::shared_ptr<Layer>;
    
    static Ptr Create(const std::string& name, uint32_t width, uint32_t height);
    static Ptr CreateAdjustment(const std::string& name);
    
    Layer(const std::string& name, LayerType type = LayerType::Raster);
    virtual ~Layer() = default;
    
    // Core properties
    const std::string& GetName() const { return m_Name; }
    void SetName(const std::string& name) { m_Name = name; }
    
    LayerType GetType() const { return m_Type; }
    uint64_t GetID() const { return m_ID; }
    
    // Visibility and locking
    bool IsVisible() const { return m_Visible; }
    void SetVisible(bool visible) { m_Visible = visible; }
    
    bool IsLocked() const { return m_Locked; }
    void SetLocked(bool locked) { m_Locked = locked; }
    
    bool IsExpanded() const { return m_Expanded; }
    void SetExpanded(bool expanded) { m_Expanded = expanded; }
    
    // Opacity and blending
    float GetOpacity() const { return m_Opacity; }
    void SetOpacity(float opacity) { m_Opacity = glm::clamp(opacity, 0.0f, 1.0f); }
    
    BlendMode GetBlendMode() const { return m_BlendMode; }
    void SetBlendMode(BlendMode mode) { m_BlendMode = mode; }
    
    // Transform
    LayerTransform& GetTransform() { return m_Transform; }
    const LayerTransform& GetTransform() const { return m_Transform; }
    void SetTransform(const LayerTransform& transform) { m_Transform = transform; }
    
    // Bounds
    virtual glm::ivec4 GetBounds() const;
    void SetBounds(int x, int y, int width, int height);
    
    // Content access
    std::shared_ptr<Image> GetImage() { return m_Image; }
    std::shared_ptr<Image> GetImage() const { return m_Image; }
    void SetImage(std::shared_ptr<Image> image) { m_Image = image; }
    
    std::shared_ptr<Framebuffer> GetFramebuffer() { return m_Framebuffer; }
    void EnsureFramebuffer();
    
    // Masking
    bool HasMask() const { return m_Mask != nullptr; }
    std::shared_ptr<LayerMask> GetMask() { return m_Mask; }
    void SetMask(std::shared_ptr<LayerMask> mask) { m_Mask = mask; }
    void CreateMask(bool revealAll = true);
    void DeleteMask();
    bool IsMaskEnabled() const { return m_MaskEnabled; }
    void SetMaskEnabled(bool enabled) { m_MaskEnabled = enabled; }
    
    // Clipping
    bool IsClippingMask() const { return m_IsClippingMask; }
    void SetClippingMask(bool isClipping) { m_IsClippingMask = isClipping; }
    
    // Effects/Filters
    const std::vector<std::shared_ptr<Filter>>& GetFilters() const { return m_Filters; }
    void AddFilter(std::shared_ptr<Filter> filter);
    void RemoveFilter(size_t index);
    void MoveFilter(size_t from, size_t to);
    void ClearFilters();
    
    // Hierarchy
    std::shared_ptr<LayerGroup> GetParent() const { return m_Parent.lock(); }
    void SetParent(std::shared_ptr<LayerGroup> parent) { m_Parent = parent; }
    int GetDepth() const { return m_Depth; }
    void SetDepth(int depth) { m_Depth = depth; }
    
    // Rendering
    virtual void Render(std::shared_ptr<Framebuffer> target);
    virtual void RenderPreview(std::shared_ptr<Framebuffer> target, float scale);
    
    // Selection
    bool IsSelected() const { return m_Selected; }
    void SetSelected(bool selected) { m_Selected = selected; }
    
    // Dirty tracking
    bool IsDirty() const { return m_Dirty; }
    void MarkDirty() { m_Dirty = true; }
    void ClearDirty() { m_Dirty = false; }
    
    // Serialization
    virtual void Serialize(class Serializer& serializer) const;
    virtual void Deserialize(class Deserializer& deserializer);

protected:
    std::string m_Name;
    LayerType m_Type;
    uint64_t m_ID;
    
    bool m_Visible = true;
    bool m_Locked = false;
    bool m_Expanded = true;
    bool m_Selected = false;
    
    float m_Opacity = 1.0f;
    BlendMode m_BlendMode = BlendMode::Normal;
    
    LayerTransform m_Transform;
    glm::ivec4 m_Bounds = glm::ivec4(0);
    
    std::shared_ptr<Image> m_Image;
    std::shared_ptr<Framebuffer> m_Framebuffer;
    std::shared_ptr<LayerMask> m_Mask;
    bool m_MaskEnabled = true;
    bool m_IsClippingMask = false;
    
    std::vector<std::shared_ptr<Filter>> m_Filters;
    
    std::weak_ptr<LayerGroup> m_Parent;
    int m_Depth = 0;
    
    bool m_Dirty = true;
    
    static uint64_t s_NextID;
};

class LayerGroup : public Layer {
public:
    using Ptr = std::shared_ptr<LayerGroup>;
    
    static Ptr Create(const std::string& name);
    
    LayerGroup(const std::string& name);
    
    // Child management
    const std::vector<Layer::Ptr>& GetChildren() const { return m_Children; }
    void AddChild(Layer::Ptr layer);
    void RemoveChild(Layer::Ptr layer);
    void RemoveChildAt(size_t index);
    void InsertChild(size_t index, Layer::Ptr layer);
    void MoveChild(size_t from, size_t to);
    Layer::Ptr GetChildAt(size_t index) const;
    size_t GetChildCount() const { return m_Children.size(); }
    int GetChildIndex(Layer::Ptr layer) const;
    
    // Pass through blending
    bool IsPassThrough() const { return m_PassThrough; }
    void SetPassThrough(bool passThrough) { m_PassThrough = passThrough; }
    
    // Override bounds
    glm::ivec4 GetBounds() const override;
    
    // Rendering
    void Render(std::shared_ptr<Framebuffer> target) override;

private:
    std::vector<Layer::Ptr> m_Children;
    bool m_PassThrough = true;
};

class AdjustmentLayer : public Layer {
public:
    using Ptr = std::shared_ptr<AdjustmentLayer>;
    
    static Ptr Create(const std::string& name, std::shared_ptr<Filter> filter);
    
    AdjustmentLayer(const std::string& name, std::shared_ptr<Filter> filter);
    
    std::shared_ptr<Filter> GetAdjustment() { return m_Adjustment; }
    void SetAdjustment(std::shared_ptr<Filter> filter) { m_Adjustment = filter; }
    
    void Render(std::shared_ptr<Framebuffer> target) override;

private:
    std::shared_ptr<Filter> m_Adjustment;
};

} // namespace ProImageEditor