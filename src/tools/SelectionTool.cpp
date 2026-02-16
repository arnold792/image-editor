#include "tools/SelectionTool.hpp"
#include "core/Application.hpp"
#include "graphics/Renderer.hpp"
#include "graphics/ShaderLibrary.hpp"
#include "glad/glad.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <queue>

namespace ProImageEditor {

// SelectionState implementation
void SelectionState::Clear() {
    hasSelection = false;
    bounds = glm::ivec4(0);
}

void SelectionState::Invert() {
}

void SelectionState::SelectAll(uint32_t width, uint32_t height) {
    hasSelection = true;
    bounds = glm::ivec4(0, 0, width, height);
}

std::shared_ptr<SelectionState> SelectionState::Clone() const {
    auto clone = std::make_shared<SelectionState>();
    clone->hasSelection = hasSelection;
    clone->bounds = bounds;
    clone->featherRadius = featherRadius;
    return clone;
}

// Selection implementation
Selection::Selection(uint32_t width, uint32_t height)
    : m_Width(width)
    , m_Height(height)
{
    EnsureFramebuffer();
    
    ShaderSource marchingSource;
    marchingSource.vertexSource = R"(
        #version 450 core
        out vec2 v_TexCoord;
        void main() {
            vec2 positions[3] = vec2[3](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
            vec2 texCoords[3] = vec2[3](vec2(0.0, 0.0), vec2(2.0, 0.0), vec2(0.0, 2.0));
            gl_Position = vec4(positions[gl_VertexID], 0.0, 1.0);
            v_TexCoord = texCoords[gl_VertexID];
        }
    )";
    
    marchingSource.fragmentSource = R"(
        #version 450 core
        in vec2 v_TexCoord;
        out vec4 fragColor;
        
        uniform sampler2D u_Mask;
        uniform float u_Time;
        uniform vec2 u_TexelSize;
        
        void main() {
            float mask = texture(u_Mask, v_TexCoord).r;
            
            float left = texture(u_Mask, v_TexCoord - vec2(u_TexelSize.x, 0.0)).r;
            float right = texture(u_Mask, v_TexCoord + vec2(u_TexelSize.x, 0.0)).r;
            float up = texture(u_Mask, v_TexCoord + vec2(0.0, u_TexelSize.y)).r;
            float down = texture(u_Mask, v_TexCoord - vec2(0.0, u_TexelSize.y)).r;
            
            bool isEdge = (mask > 0.5 && (left < 0.5 || right < 0.5 || up < 0.5 || down < 0.5));
            
            if (isEdge) {
                float pattern = fract((v_TexCoord.x + v_TexCoord.y) * 20.0 - u_Time * 2.0);
                float ant = step(0.5, pattern);
                fragColor = vec4(vec3(ant), 1.0);
            } else {
                discard;
            }
        }
    )";
    
    m_MarchingAntsShader = std::make_shared<Shader>("MarchingAnts", marchingSource);
}

Selection::~Selection() = default;

void Selection::EnsureFramebuffer() {
    if (!m_MaskBuffer || m_MaskBuffer->GetWidth() != m_Width || m_MaskBuffer->GetHeight() != m_Height) {
        FramebufferSpecification spec;
        spec.width = m_Width;
        spec.height = m_Height;
        spec.attachments.push_back({TextureFormat::R8});
        m_MaskBuffer = Framebuffer::Create(spec);
    }
}

void Selection::Clear() {
    m_State.Clear();
    m_MaskBuffer->Bind();
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    m_MaskBuffer->Unbind();
}

void Selection::SelectAll() {
    m_State.SelectAll(m_Width, m_Height);
    m_MaskBuffer->Bind();
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    m_MaskBuffer->Unbind();
}

void Selection::SetFromRect(const glm::ivec4& rect, SelectionMode mode) {
    EnsureFramebuffer();
    
    m_MaskBuffer->Bind();
    
    if (mode == SelectionMode::New) {
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    
    glEnable(GL_SCISSOR_TEST);
    glScissor(rect.x, rect.y, rect.z, rect.w);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
    
    m_MaskBuffer->Unbind();
    
    m_State.hasSelection = true;
    UpdateBounds();
}

void Selection::SetFromEllipse(const glm::ivec4& bounds, SelectionMode mode) {
    EnsureFramebuffer();
    
    m_State.hasSelection = true;
    UpdateBounds();
}

void Selection::SetFromPath(const std::vector<glm::vec2>& points, SelectionMode mode) {
    if (points.size() < 3) return;
    
    EnsureFramebuffer();
    
    m_State.hasSelection = true;
    UpdateBounds();
}

void Selection::SetFromColor(std::shared_ptr<Texture> image, const glm::vec4& color,
                             float tolerance, bool contiguous, SelectionMode mode) {
    EnsureFramebuffer();
    
    m_State.hasSelection = true;
    UpdateBounds();
}

void Selection::Invert() {
    m_State.Invert();
}

void Selection::Feather(float radius) {
    if (radius <= 0.0f) return;
    
    m_State.featherRadius = radius;
}

void Selection::Expand(int pixels) {
}

void Selection::Contract(int pixels) {
}

void Selection::UpdateBounds() {
}

bool Selection::IsPointSelected(const glm::vec2& point) const {
    if (!m_State.hasSelection) return false;
    
    float value = GetSelectionValue(point);
    return value > 0.5f;
}

float Selection::GetSelectionValue(const glm::vec2& point) const {
    if (!m_State.hasSelection) return 0.0f;
    
    return 1.0f;
}

void Selection::RenderMarchingAnts(std::shared_ptr<Framebuffer> target, float time) {
    if (!m_State.hasSelection) return;
    
    target->Bind();
    
    m_MarchingAntsShader->Bind();
    m_MarchingAntsShader->SetFloat("u_Time", time);
    m_MarchingAntsShader->SetFloat2("u_TexelSize", glm::vec2(1.0f / m_Width, 1.0f / m_Height));
    
    m_MaskBuffer->GetColorTexture(0)->Bind(0);
    m_MarchingAntsShader->SetInt("u_Mask", 0);
    
    Renderer::Get().DrawFullscreenQuad(m_MarchingAntsShader);
    
    target->Unbind();
}

// RectSelectTool implementation
RectSelectTool::RectSelectTool()
    : Tool("Rectangle Select", ToolType::RectSelect)
{
}

void RectSelectTool::OnMouseDown(const ToolContext& ctx) {
    m_StartPoint = ctx.canvasPosition;
    m_CurrentPoint = ctx.canvasPosition;
    m_IsSelecting = true;
    
    if (ctx.shiftHeld) {
        m_Mode = SelectionMode::Add;
    } else if (ctx.altHeld) {
        m_Mode = SelectionMode::Subtract;
    } else if (ctx.shiftHeld && ctx.altHeld) {
        m_Mode = SelectionMode::Intersect;
    } else {
        m_Mode = SelectionMode::New;
    }
}

void RectSelectTool::OnMouseMove(const ToolContext& ctx) {
    if (m_IsSelecting) {
        m_CurrentPoint = ctx.canvasPosition;
        
        if (ctx.shiftHeld && !m_FixedRatio) {
            float size = std::max(std::abs(m_CurrentPoint.x - m_StartPoint.x),
                                  std::abs(m_CurrentPoint.y - m_StartPoint.y));
            m_CurrentPoint.x = m_StartPoint.x + (m_CurrentPoint.x > m_StartPoint.x ? size : -size);
            m_CurrentPoint.y = m_StartPoint.y + (m_CurrentPoint.y > m_StartPoint.y ? size : -size);
        }
    }
}

void RectSelectTool::OnMouseUp(const ToolContext& ctx) {
    if (m_IsSelecting) {
        m_IsSelecting = false;
        
        glm::vec2 min = glm::min(m_StartPoint, m_CurrentPoint);
        glm::vec2 max = glm::max(m_StartPoint, m_CurrentPoint);
        
        glm::ivec4 rect(
            static_cast<int>(min.x),
            static_cast<int>(min.y),
            static_cast<int>(max.x - min.x),
            static_cast<int>(max.y - min.y)
        );
    }
}

void RectSelectTool::RenderOverlay() {
    if (m_IsSelecting) {
        glm::vec2 min = glm::min(m_StartPoint, m_CurrentPoint);
        glm::vec2 max = glm::max(m_StartPoint, m_CurrentPoint);
    }
}

void RectSelectTool::RenderOptions() {
}

// LassoTool implementation
LassoTool::LassoTool()
    : Tool("Lasso", ToolType::LassoSelect)
{
}

void LassoTool::OnMouseDown(const ToolContext& ctx) {
    m_Points.clear();
    m_Points.push_back(ctx.canvasPosition);
    m_IsSelecting = true;
    
    if (ctx.shiftHeld) {
        m_Mode = SelectionMode::Add;
    } else if (ctx.altHeld) {
        m_Mode = SelectionMode::Subtract;
    } else {
        m_Mode = SelectionMode::New;
    }
}

void LassoTool::OnMouseMove(const ToolContext& ctx) {
    if (m_IsSelecting) {
        if (m_Points.empty() || glm::length(ctx.canvasPosition - m_Points.back()) > 2.0f) {
            m_Points.push_back(ctx.canvasPosition);
        }
    }
}

void LassoTool::OnMouseUp(const ToolContext& ctx) {
    if (m_IsSelecting) {
        m_IsSelecting = false;
        
        if (m_Points.size() >= 3) {
        }
    }
}

void LassoTool::RenderOverlay() {
    if (m_IsSelecting && m_Points.size() >= 2) {
    }
}

void LassoTool::RenderOptions() {
}

// PolygonSelectTool implementation
PolygonSelectTool::PolygonSelectTool()
    : Tool("Polygon Select", ToolType::PolygonSelect)
{
}

void PolygonSelectTool::OnMouseDown(const ToolContext& ctx) {
    if (!m_IsSelecting) {
        m_Points.clear();
        m_IsSelecting = true;
        
        if (ctx.shiftHeld) {
            m_Mode = SelectionMode::Add;
        } else if (ctx.altHeld) {
            m_Mode = SelectionMode::Subtract;
        } else {
            m_Mode = SelectionMode::New;
        }
    }
    
    if (m_Points.size() >= 3) {
        float dist = glm::length(ctx.canvasPosition - m_Points[0]);
        if (dist < 10.0f) {
            FinishSelection();
            return;
        }
    }
    
    m_Points.push_back(ctx.canvasPosition);
}

void PolygonSelectTool::OnMouseMove(const ToolContext& ctx) {
    m_CurrentPoint = ctx.canvasPosition;
}

void PolygonSelectTool::OnKeyDown(int key) {
    if (key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER) {
        FinishSelection();
    } else if (key == GLFW_KEY_ESCAPE) {
        CancelSelection();
    } else if (key == GLFW_KEY_BACKSPACE && !m_Points.empty()) {
        m_Points.pop_back();
    }
}

void PolygonSelectTool::FinishSelection() {
    if (m_Points.size() >= 3) {
    }
    
    m_IsSelecting = false;
    m_Points.clear();
}

void PolygonSelectTool::CancelSelection() {
    m_IsSelecting = false;
    m_Points.clear();
}

void PolygonSelectTool::RenderOverlay() {
    if (m_IsSelecting && !m_Points.empty()) {
    }
}

void PolygonSelectTool::RenderOptions() {
}

// MagicWandTool implementation
MagicWandTool::MagicWandTool()
    : Tool("Magic Wand", ToolType::MagicWand)
{
}

void MagicWandTool::OnMouseDown(const ToolContext& ctx) {
    if (ctx.shiftHeld) {
        m_Mode = SelectionMode::Add;
    } else if (ctx.altHeld) {
        m_Mode = SelectionMode::Subtract;
    } else {
        m_Mode = SelectionMode::New;
    }
    
    if (ctx.activeLayer && ctx.activeLayer->GetImage()) {
        auto image = ctx.activeLayer->GetImage();
        int x = static_cast<int>(ctx.canvasPosition.x);
        int y = static_cast<int>(ctx.canvasPosition.y);
        
        if (x >= 0 && x < static_cast<int>(image->GetWidth()) &&
            y >= 0 && y < static_cast<int>(image->GetHeight())) {
            
            glm::vec4 sampleColor = image->GetPixel(x, y);
        }
    }
}

void MagicWandTool::RenderOptions() {
}

} // namespace ProImageEditor
