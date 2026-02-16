#include "layers/Layer.hpp"
#include "layers/LayerMask.hpp"
#include "filters/Filter.hpp"
#include "graphics/Renderer.hpp"
#include "graphics/ShaderLibrary.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>

namespace ProImageEditor {

uint64_t Layer::s_NextID = 1;

Layer::Ptr Layer::Create(const std::string& name, uint32_t width, uint32_t height) {
    auto layer = std::make_shared<Layer>(name, LayerType::Raster);
    layer->m_Image = std::make_shared<Image>(width, height, BitDepth::Bit16, ChannelLayout::RGBA);
    layer->m_Bounds = glm::ivec4(0, 0, width, height);
    return layer;
}

Layer::Ptr Layer::CreateAdjustment(const std::string& name) {
    return std::make_shared<Layer>(name, LayerType::Adjustment);
}

Layer::Layer(const std::string& name, LayerType type)
    : m_Name(name)
    , m_Type(type)
    , m_ID(s_NextID++)
{
}

glm::ivec4 Layer::GetBounds() const {
    return m_Bounds;
}

void Layer::SetBounds(int x, int y, int width, int height) {
    m_Bounds = glm::ivec4(x, y, width, height);
}

void Layer::EnsureFramebuffer() {
    if (!m_Framebuffer || 
        m_Framebuffer->GetWidth() != static_cast<uint32_t>(m_Bounds.z) ||
        m_Framebuffer->GetHeight() != static_cast<uint32_t>(m_Bounds.w)) {
        
        FramebufferSpecification spec;
        spec.width = static_cast<uint32_t>(m_Bounds.z);
        spec.height = static_cast<uint32_t>(m_Bounds.w);
        spec.attachments.push_back({TextureFormat::RGBA16F});
        
        m_Framebuffer = Framebuffer::Create(spec);
    }
}

void Layer::CreateMask(bool revealAll) {
    m_Mask = std::make_shared<LayerMask>(m_Bounds.z, m_Bounds.w, revealAll);
    m_MaskEnabled = true;
}

void Layer::DeleteMask() {
    m_Mask.reset();
    m_MaskEnabled = false;
}

void Layer::AddFilter(std::shared_ptr<Filter> filter) {
    m_Filters.push_back(filter);
    MarkDirty();
}

void Layer::RemoveFilter(size_t index) {
    if (index < m_Filters.size()) {
        m_Filters.erase(m_Filters.begin() + index);
        MarkDirty();
    }
}

void Layer::MoveFilter(size_t from, size_t to) {
    if (from < m_Filters.size() && to < m_Filters.size() && from != to) {
        auto filter = m_Filters[from];
        m_Filters.erase(m_Filters.begin() + from);
        m_Filters.insert(m_Filters.begin() + to, filter);
        MarkDirty();
    }
}

void Layer::ClearFilters() {
    m_Filters.clear();
    MarkDirty();
}

void Layer::Render(std::shared_ptr<Framebuffer> target) {
    if (!m_Visible || m_Opacity <= 0.0f) {
        return;
    }
    
    EnsureFramebuffer();
    
    // Upload image to GPU if needed
    if (m_Image && m_Image->IsGPUDirty()) {
        m_Image->UploadToGPU();
    }
    
    // Apply filters
    if (!m_Filters.empty() && m_Image) {
        m_Framebuffer->Bind();
        m_Framebuffer->Clear(glm::vec4(0.0f));
        
        auto currentInput = m_Image->GetTexture();
        
        for (auto& filter : m_Filters) {
            if (filter->IsEnabled()) {
                filter->Apply(currentInput, m_Framebuffer);
                currentInput = m_Framebuffer->GetColorTexture(0);
            }
        }
    } else if (m_Image) {
        // Just render the image directly
        m_Framebuffer->Bind();
        m_Framebuffer->Clear(glm::vec4(0.0f));
        
        auto shader = ShaderLibrary::Get().GetShader("Textured");
        Renderer::Get().DrawFullscreenQuad(shader, m_Image->GetTexture());
    }
    
    m_Dirty = false;
}

void Layer::RenderPreview(std::shared_ptr<Framebuffer> target, float scale) {
    // Render a scaled-down preview
    Render(target);
}

glm::mat4 LayerTransform::GetMatrix() const {
    glm::mat4 result(1.0f);
    
    // Translate to pivot
    result = glm::translate(result, glm::vec3(position + pivot, 0.0f));
    
    // Rotate
    result = glm::rotate(result, glm::radians(rotation), glm::vec3(0.0f, 0.0f, 1.0f));
    
    // Scale
    result = glm::scale(result, glm::vec3(scale, 1.0f));
    
    // Translate back from pivot
    result = glm::translate(result, glm::vec3(-pivot, 0.0f));
    
    return result;
}

glm::mat4 LayerTransform::GetInverseMatrix() const {
    return glm::inverse(GetMatrix());
}

// LayerGroup implementation
LayerGroup::Ptr LayerGroup::Create(const std::string& name) {
    return std::make_shared<LayerGroup>(name);
}

LayerGroup::LayerGroup(const std::string& name)
    : Layer(name, LayerType::Group)
{
}

void LayerGroup::AddChild(Layer::Ptr layer) {
    layer->SetParent(std::static_pointer_cast<LayerGroup>(shared_from_this()));
    m_Children.push_back(layer);
    MarkDirty();
}

void LayerGroup::RemoveChild(Layer::Ptr layer) {
    auto it = std::find(m_Children.begin(), m_Children.end(), layer);
    if (it != m_Children.end()) {
        (*it)->SetParent(nullptr);
        m_Children.erase(it);
        MarkDirty();
    }
}

void LayerGroup::RemoveChildAt(size_t index) {
    if (index < m_Children.size()) {
        m_Children[index]->SetParent(nullptr);
        m_Children.erase(m_Children.begin() + index);
        MarkDirty();
    }
}

void LayerGroup::InsertChild(size_t index, Layer::Ptr layer) {
    layer->SetParent(std::static_pointer_cast<LayerGroup>(shared_from_this()));
    if (index >= m_Children.size()) {
        m_Children.push_back(layer);
    } else {
        m_Children.insert(m_Children.begin() + index, layer);
    }
    MarkDirty();
}

void LayerGroup::MoveChild(size_t from, size_t to) {
    if (from < m_Children.size() && to < m_Children.size() && from != to) {
        auto layer = m_Children[from];
        m_Children.erase(m_Children.begin() + from);
        m_Children.insert(m_Children.begin() + to, layer);
        MarkDirty();
    }
}

Layer::Ptr LayerGroup::GetChildAt(size_t index) const {
    if (index < m_Children.size()) {
        return m_Children[index];
    }
    return nullptr;
}

int LayerGroup::GetChildIndex(Layer::Ptr layer) const {
    auto it = std::find(m_Children.begin(), m_Children.end(), layer);
    if (it != m_Children.end()) {
        return static_cast<int>(std::distance(m_Children.begin(), it));
    }
    return -1;
}

glm::ivec4 LayerGroup::GetBounds() const {
    if (m_Children.empty()) {
        return glm::ivec4(0);
    }
    
    glm::ivec4 bounds = m_Children[0]->GetBounds();
    int minX = bounds.x;
    int minY = bounds.y;
    int maxX = bounds.x + bounds.z;
    int maxY = bounds.y + bounds.w;
    
    for (size_t i = 1; i < m_Children.size(); i++) {
        glm::ivec4 childBounds = m_Children[i]->GetBounds();
        minX = std::min(minX, childBounds.x);
        minY = std::min(minY, childBounds.y);
        maxX = std::max(maxX, childBounds.x + childBounds.z);
        maxY = std::max(maxY, childBounds.y + childBounds.w);
    }
    
    return glm::ivec4(minX, minY, maxX - minX, maxY - minY);
}

void LayerGroup::Render(std::shared_ptr<Framebuffer> target) {
    if (!m_Visible || m_Opacity <= 0.0f) {
        return;
    }
    
    // Render children in order
    for (auto& child : m_Children) {
        child->Render(target);
    }
}

// AdjustmentLayer implementation
AdjustmentLayer::Ptr AdjustmentLayer::Create(const std::string& name, std::shared_ptr<Filter> filter) {
    return std::make_shared<AdjustmentLayer>(name, filter);
}

AdjustmentLayer::AdjustmentLayer(const std::string& name, std::shared_ptr<Filter> filter)
    : Layer(name, LayerType::Adjustment)
    , m_Adjustment(filter)
{
}

void AdjustmentLayer::Render(std::shared_ptr<Framebuffer> target) {
    if (!m_Visible || m_Opacity <= 0.0f || !m_Adjustment) {
        return;
    }
    
    // Apply adjustment to the current composite
    m_Adjustment->ApplyInPlace(target);
}

void Layer::Serialize(Serializer& /*serializer*/) const {
    // TODO: Implement serialization
}

void Layer::Deserialize(Deserializer& /*deserializer*/) {
    // TODO: Implement deserialization
}

} // namespace ProImageEditor
