#pragma once

#include "Layer.hpp"
#include <vector>
#include <functional>
#include <memory>

namespace ProImageEditor {

class LayerStack {
public:
    using LayerChangedCallback = std::function<void(Layer::Ptr)>;
    using StructureChangedCallback = std::function<void()>;
    
    LayerStack(uint32_t canvasWidth, uint32_t canvasHeight);
    ~LayerStack();
    
    // Canvas properties
    uint32_t GetCanvasWidth() const { return m_CanvasWidth; }
    uint32_t GetCanvasHeight() const { return m_CanvasHeight; }
    void ResizeCanvas(uint32_t width, uint32_t height, int anchorX = 0, int anchorY = 0);
    
    // Layer management
    Layer::Ptr CreateLayer(const std::string& name = "New Layer");
    Layer::Ptr CreateLayerFromImage(std::shared_ptr<Image> image, const std::string& name = "");
    LayerGroup::Ptr CreateGroup(const std::string& name = "New Group");
    AdjustmentLayer::Ptr CreateAdjustmentLayer(const std::string& name, std::shared_ptr<Filter> filter);
    
    void AddLayer(Layer::Ptr layer, int index = -1);
    void RemoveLayer(Layer::Ptr layer);
    void RemoveLayerAt(size_t index);
    
    void MoveLayer(size_t from, size_t to);
    void MoveLayerToGroup(Layer::Ptr layer, LayerGroup::Ptr group, int index = -1);
    
    Layer::Ptr DuplicateLayer(Layer::Ptr layer);
    void MergeLayers(const std::vector<Layer::Ptr>& layers);
    Layer::Ptr MergeDown(Layer::Ptr layer);
    Layer::Ptr FlattenImage();
    
    // Layer access
    Layer::Ptr GetLayer(size_t index) const;
    Layer::Ptr GetLayerByID(uint64_t id) const;
    Layer::Ptr GetLayerByName(const std::string& name) const;
    size_t GetLayerCount() const { return m_Layers.size(); }
    const std::vector<Layer::Ptr>& GetLayers() const { return m_Layers; }
    
    // Flat list including group contents
    std::vector<Layer::Ptr> GetFlattenedLayers() const;
    
    // Active layer
    Layer::Ptr GetActiveLayer() const { return m_ActiveLayer; }
    void SetActiveLayer(Layer::Ptr layer);
    int GetActiveLayerIndex() const;
    
    // Selection
    const std::vector<Layer::Ptr>& GetSelectedLayers() const { return m_SelectedLayers; }
    void SelectLayer(Layer::Ptr layer, bool addToSelection = false);
    void DeselectLayer(Layer::Ptr layer);
    void SelectAll();
    void DeselectAll();
    void InvertSelection();
    
    // Rendering
    void Render();
    void RenderToFramebuffer(std::shared_ptr<Framebuffer> target);
    std::shared_ptr<Framebuffer> GetCompositeFramebuffer() { return m_CompositeBuffer; }
    
    // Callbacks
    void SetLayerChangedCallback(LayerChangedCallback callback) { m_OnLayerChanged = callback; }
    void SetStructureChangedCallback(StructureChangedCallback callback) { m_OnStructureChanged = callback; }
    
    // Dirty tracking
    void MarkAllDirty();
    bool NeedsRecomposite() const { return m_NeedsRecomposite; }

private:
    void UpdateLayerDepths();
    void NotifyLayerChanged(Layer::Ptr layer);
    void NotifyStructureChanged();
    void CompositeIntoBuffer(std::shared_ptr<Framebuffer> target, 
                             const std::vector<Layer::Ptr>& layers);
    
    uint32_t m_CanvasWidth;
    uint32_t m_CanvasHeight;
    
    std::vector<Layer::Ptr> m_Layers;
    Layer::Ptr m_ActiveLayer;
    std::vector<Layer::Ptr> m_SelectedLayers;
    
    std::shared_ptr<Framebuffer> m_CompositeBuffer;
    std::shared_ptr<Framebuffer> m_TempBuffer;
    bool m_NeedsRecomposite = true;
    
    LayerChangedCallback m_OnLayerChanged;
    StructureChangedCallback m_OnStructureChanged;
};

} // namespace ProImageEditor