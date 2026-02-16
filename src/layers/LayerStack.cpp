#include "layers/LayerStack.hpp"
#include "graphics/Renderer.hpp"
#include "graphics/ShaderLibrary.hpp"
#include <algorithm>

namespace ProImageEditor {

LayerStack::LayerStack(uint32_t canvasWidth, uint32_t canvasHeight)
    : m_CanvasWidth(canvasWidth)
    , m_CanvasHeight(canvasHeight)
{
    // Create composite buffer
    FramebufferSpecification spec;
    spec.width = canvasWidth;
    spec.height = canvasHeight;
    spec.attachments.push_back({TextureFormat::RGBA16F});
    
    m_CompositeBuffer = Framebuffer::Create(spec);
    m_TempBuffer = Framebuffer::Create(spec);
}

LayerStack::~LayerStack() = default;

void LayerStack::ResizeCanvas(uint32_t width, uint32_t height, int anchorX, int anchorY) {
    m_CanvasWidth = width;
    m_CanvasHeight = height;
    
    m_CompositeBuffer->Resize(width, height);
    m_TempBuffer->Resize(width, height);
    
    MarkAllDirty();
}

Layer::Ptr LayerStack::CreateLayer(const std::string& name) {
    auto layer = Layer::Create(name.empty() ? "Layer " + std::to_string(m_Layers.size() + 1) : name,
                               m_CanvasWidth, m_CanvasHeight);
    AddLayer(layer);
    return layer;
}

Layer::Ptr LayerStack::CreateLayerFromImage(std::shared_ptr<Image> image, const std::string& name) {
    auto layer = Layer::Create(name.empty() ? "Imported Layer" : name,
                               image->GetWidth(), image->GetHeight());
    layer->SetImage(image);
    AddLayer(layer);
    return layer;
}

LayerGroup::Ptr LayerStack::CreateGroup(const std::string& name) {
    auto group = LayerGroup::Create(name.empty() ? "Group " + std::to_string(m_Layers.size() + 1) : name);
    AddLayer(group);
    return group;
}

AdjustmentLayer::Ptr LayerStack::CreateAdjustmentLayer(const std::string& name, std::shared_ptr<Filter> filter) {
    auto layer = AdjustmentLayer::Create(name, filter);
    AddLayer(layer);
    return layer;
}

void LayerStack::AddLayer(Layer::Ptr layer, int index) {
    if (index < 0 || index >= static_cast<int>(m_Layers.size())) {
        m_Layers.push_back(layer);
    } else {
        m_Layers.insert(m_Layers.begin() + index, layer);
    }
    
    UpdateLayerDepths();
    NotifyStructureChanged();
    
    if (!m_ActiveLayer) {
        SetActiveLayer(layer);
    }
}

void LayerStack::RemoveLayer(Layer::Ptr layer) {
    auto it = std::find(m_Layers.begin(), m_Layers.end(), layer);
    if (it != m_Layers.end()) {
        m_Layers.erase(it);
        
        // Update active layer if needed
        if (m_ActiveLayer == layer) {
            m_ActiveLayer = m_Layers.empty() ? nullptr : m_Layers.back();
        }
        
        // Remove from selection
        auto selIt = std::find(m_SelectedLayers.begin(), m_SelectedLayers.end(), layer);
        if (selIt != m_SelectedLayers.end()) {
            m_SelectedLayers.erase(selIt);
        }
        
        UpdateLayerDepths();
        NotifyStructureChanged();
    }
}

void LayerStack::RemoveLayerAt(size_t index) {
    if (index < m_Layers.size()) {
        RemoveLayer(m_Layers[index]);
    }
}

void LayerStack::MoveLayer(size_t from, size_t to) {
    if (from < m_Layers.size() && to < m_Layers.size() && from != to) {
        auto layer = m_Layers[from];
        m_Layers.erase(m_Layers.begin() + from);
        m_Layers.insert(m_Layers.begin() + to, layer);
        
        UpdateLayerDepths();
        NotifyStructureChanged();
    }
}

Layer::Ptr LayerStack::DuplicateLayer(Layer::Ptr layer) {
    auto duplicate = Layer::Create(layer->GetName() + " copy", m_CanvasWidth, m_CanvasHeight);
    
    if (layer->GetImage()) {
        duplicate->SetImage(layer->GetImage()->Clone());
    }
    
    duplicate->SetOpacity(layer->GetOpacity());
    duplicate->SetBlendMode(layer->GetBlendMode());
    duplicate->SetTransform(layer->GetTransform());
    
    // Find position of original layer
    auto it = std::find(m_Layers.begin(), m_Layers.end(), layer);
    int index = static_cast<int>(std::distance(m_Layers.begin(), it));
    
    AddLayer(duplicate, index + 1);
    return duplicate;
}

void LayerStack::MergeLayers(const std::vector<Layer::Ptr>& layers) {
    if (layers.empty()) {
        return;
    }

    auto merged = Layer::Create("Merged Layer", m_CanvasWidth, m_CanvasHeight);
    for (const auto& layer : layers) {
        if (layer == m_ActiveLayer && layer->GetImage()) {
            merged->SetImage(layer->GetImage()->Clone());
        }
    }

    if (!merged->GetImage()) {
        merged->SetImage(std::make_shared<Image>(m_CanvasWidth, m_CanvasHeight, BitDepth::Bit16, ChannelLayout::RGBA));
    }

    for (const auto& layer : layers) {
        RemoveLayer(layer);
    }
    AddLayer(merged);
    SetActiveLayer(merged);
}

Layer::Ptr LayerStack::MergeDown(Layer::Ptr layer) {
    if (!layer) {
        return nullptr;
    }

    const auto it = std::find(m_Layers.begin(), m_Layers.end(), layer);
    if (it == m_Layers.end() || it == m_Layers.begin()) {
        return nullptr;
    }

    Layer::Ptr below = *(it - 1);
    Layer::Ptr merged = Layer::Create(layer->GetName() + " merged", m_CanvasWidth, m_CanvasHeight);

    if (layer->GetImage()) {
        merged->SetImage(layer->GetImage()->Clone());
    } else if (below->GetImage()) {
        merged->SetImage(below->GetImage()->Clone());
    }

    if (!merged->GetImage()) {
        merged->SetImage(std::make_shared<Image>(m_CanvasWidth, m_CanvasHeight, BitDepth::Bit16, ChannelLayout::RGBA));
    }

    const int insertIndex = static_cast<int>(std::distance(m_Layers.begin(), it - 1));
    RemoveLayer(layer);
    RemoveLayer(below);
    AddLayer(merged, insertIndex);
    SetActiveLayer(merged);
    return merged;
}

Layer::Ptr LayerStack::FlattenImage() {
    auto flattened = Layer::Create("Flattened", m_CanvasWidth, m_CanvasHeight);
    
    // Render all layers to composite
    Render();
    
    // Read back from composite buffer
    auto image = std::make_shared<Image>(m_CanvasWidth, m_CanvasHeight, BitDepth::Bit16, ChannelLayout::RGBA);
    // Note: Would need to implement GPU readback here
    
    flattened->SetImage(image);
    
    // Clear all layers and add flattened
    m_Layers.clear();
    m_SelectedLayers.clear();
    AddLayer(flattened);
    
    return flattened;
}

Layer::Ptr LayerStack::GetLayer(size_t index) const {
    if (index < m_Layers.size()) {
        return m_Layers[index];
    }
    return nullptr;
}

Layer::Ptr LayerStack::GetLayerByID(uint64_t id) const {
    for (const auto& layer : m_Layers) {
        if (layer->GetID() == id) {
            return layer;
        }
    }
    return nullptr;
}

Layer::Ptr LayerStack::GetLayerByName(const std::string& name) const {
    for (const auto& layer : m_Layers) {
        if (layer->GetName() == name) {
            return layer;
        }
    }
    return nullptr;
}

std::vector<Layer::Ptr> LayerStack::GetFlattenedLayers() const {
    std::vector<Layer::Ptr> result;
    
    std::function<void(const std::vector<Layer::Ptr>&)> flatten;
    flatten = [&result, &flatten](const std::vector<Layer::Ptr>& layers) {
        for (const auto& layer : layers) {
            result.push_back(layer);
            
            if (auto group = std::dynamic_pointer_cast<LayerGroup>(layer)) {
                flatten(group->GetChildren());
            }
        }
    };
    
    flatten(m_Layers);
    return result;
}

void LayerStack::SetActiveLayer(Layer::Ptr layer) {
    m_ActiveLayer = layer;
    NotifyLayerChanged(layer);
}

int LayerStack::GetActiveLayerIndex() const {
    auto it = std::find(m_Layers.begin(), m_Layers.end(), m_ActiveLayer);
    if (it != m_Layers.end()) {
        return static_cast<int>(std::distance(m_Layers.begin(), it));
    }
    return -1;
}

void LayerStack::SelectLayer(Layer::Ptr layer, bool addToSelection) {
    if (!addToSelection) {
        for (auto& l : m_SelectedLayers) {
            l->SetSelected(false);
        }
        m_SelectedLayers.clear();
    }
    
    if (std::find(m_SelectedLayers.begin(), m_SelectedLayers.end(), layer) == m_SelectedLayers.end()) {
        m_SelectedLayers.push_back(layer);
        layer->SetSelected(true);
    }
    
    SetActiveLayer(layer);
}

void LayerStack::DeselectLayer(Layer::Ptr layer) {
    auto it = std::find(m_SelectedLayers.begin(), m_SelectedLayers.end(), layer);
    if (it != m_SelectedLayers.end()) {
        (*it)->SetSelected(false);
        m_SelectedLayers.erase(it);
    }
}

void LayerStack::SelectAll() {
    m_SelectedLayers.clear();
    for (auto& layer : m_Layers) {
        layer->SetSelected(true);
        m_SelectedLayers.push_back(layer);
    }
}

void LayerStack::DeselectAll() {
    for (auto& layer : m_SelectedLayers) {
        layer->SetSelected(false);
    }
    m_SelectedLayers.clear();
}

void LayerStack::InvertSelection() {
    for (auto& layer : m_Layers) {
        const bool selected = std::find(m_SelectedLayers.begin(), m_SelectedLayers.end(), layer) != m_SelectedLayers.end();
        layer->SetSelected(!selected);
    }

    m_SelectedLayers.clear();
    for (auto& layer : m_Layers) {
        if (layer->IsSelected()) {
            m_SelectedLayers.push_back(layer);
        }
    }
}

void LayerStack::Render() {
    RenderToFramebuffer(m_CompositeBuffer);
}

void LayerStack::RenderToFramebuffer(std::shared_ptr<Framebuffer> target) {
    target->Bind();
    target->Clear(glm::vec4(0.0f, 0.0f, 0.0f, 0.0f));
    
    // Render layers from bottom to top
    for (auto& layer : m_Layers) {
        if (layer->IsVisible() && layer->GetOpacity() > 0.0f) {
            layer->Render(target);
        }
    }
    
    target->Unbind();
    m_NeedsRecomposite = false;
}

void LayerStack::MarkAllDirty() {
    for (auto& layer : m_Layers) {
        layer->MarkDirty();
    }
    m_NeedsRecomposite = true;
}

void LayerStack::UpdateLayerDepths() {
    int depth = 0;
    std::function<void(Layer::Ptr, int)> updateDepth;
    updateDepth = [&updateDepth](Layer::Ptr layer, int d) {
        layer->SetDepth(d);
        
        if (auto group = std::dynamic_pointer_cast<LayerGroup>(layer)) {
            for (auto& child : group->GetChildren()) {
                updateDepth(child, d + 1);
            }
        }
    };
    
    for (auto& layer : m_Layers) {
        updateDepth(layer, 0);
    }
}

void LayerStack::NotifyLayerChanged(Layer::Ptr layer) {
    if (m_OnLayerChanged) {
        m_OnLayerChanged(layer);
    }
    m_NeedsRecomposite = true;
}

void LayerStack::NotifyStructureChanged() {
    if (m_OnStructureChanged) {
        m_OnStructureChanged();
    }
    m_NeedsRecomposite = true;
}

} // namespace ProImageEditor
