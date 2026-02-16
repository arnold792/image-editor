#include "ui/UIManager.hpp"
#include "core/Application.hpp"
#include "core/Window.hpp"
#include "image/ImageIO.hpp"
#include "layers/LayerStack.hpp"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <GLFW/glfw3.h>
#include <algorithm>
#include <iostream>
#include <cmath>

namespace ProImageEditor {

// ---- Panel base ----
Panel::Panel(const std::string& name, const std::string& title)
    : m_Name(name), m_Title(title) {}

// ---- UIManager ----
UIManager::UIManager() = default;
UIManager::~UIManager() = default;

void UIManager::Initialize(Window& window) {
    IMGUI_CHECKVERSION();
    m_ImGuiContext = ImGui::CreateContext();
    ImGui::SetCurrentContext(m_ImGuiContext);

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.FontGlobalScale = 1.0f;

    ImGui_ImplGlfw_InitForOpenGL(window.GetNativeWindow(), true);
    ImGui_ImplOpenGL3_Init("#version 450");

    ApplyTheme();

    std::cout << "UIManager initialized (ImGui)" << std::endl;
}

void UIManager::Shutdown() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    if (m_ImGuiContext) {
        ImGui::DestroyContext(m_ImGuiContext);
        m_ImGuiContext = nullptr;
    }
}

void UIManager::ApplyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowRounding    = m_Theme.borderRadius;
    style.ChildRounding     = m_Theme.borderRadius;
    style.FrameRounding     = m_Theme.borderRadius;
    style.GrabRounding      = m_Theme.borderRadius;
    style.TabRounding       = m_Theme.borderRadius;
    style.PopupRounding     = m_Theme.borderRadius;

    style.WindowPadding     = ImVec2(m_Theme.padding, m_Theme.padding);
    style.FramePadding      = ImVec2(6.0f, 4.0f);
    style.ItemSpacing       = ImVec2(m_Theme.itemSpacing, m_Theme.itemSpacing);
    style.ItemInnerSpacing  = ImVec2(4.0f, 4.0f);
    style.WindowBorderSize  = 1.0f;
    style.FrameBorderSize   = 0.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg]          = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
    c[ImGuiCol_ChildBg]           = ImVec4(0.12f, 0.12f, 0.14f, 1.00f);
    c[ImGuiCol_PopupBg]           = ImVec4(0.14f, 0.14f, 0.16f, 0.96f);
    c[ImGuiCol_Border]            = ImVec4(0.25f, 0.25f, 0.28f, 0.60f);
    c[ImGuiCol_FrameBg]           = ImVec4(0.18f, 0.18f, 0.20f, 1.00f);
    c[ImGuiCol_FrameBgHovered]    = ImVec4(0.24f, 0.24f, 0.28f, 1.00f);
    c[ImGuiCol_FrameBgActive]     = ImVec4(0.30f, 0.30f, 0.36f, 1.00f);
    c[ImGuiCol_TitleBg]           = ImVec4(0.08f, 0.08f, 0.10f, 1.00f);
    c[ImGuiCol_TitleBgActive]     = ImVec4(0.12f, 0.12f, 0.14f, 1.00f);
    c[ImGuiCol_MenuBarBg]         = ImVec4(0.12f, 0.12f, 0.14f, 1.00f);
    c[ImGuiCol_Tab]               = ImVec4(0.14f, 0.14f, 0.16f, 1.00f);
    c[ImGuiCol_TabHovered]        = ImVec4(0.26f, 0.59f, 0.98f, 0.60f);
    c[ImGuiCol_TabActive]         = ImVec4(0.20f, 0.46f, 0.78f, 1.00f);
    c[ImGuiCol_Header]            = ImVec4(0.20f, 0.20f, 0.24f, 1.00f);
    c[ImGuiCol_HeaderHovered]     = ImVec4(0.26f, 0.59f, 0.98f, 0.40f);
    c[ImGuiCol_HeaderActive]      = ImVec4(0.26f, 0.59f, 0.98f, 0.60f);
    c[ImGuiCol_Button]            = ImVec4(0.22f, 0.22f, 0.26f, 1.00f);
    c[ImGuiCol_ButtonHovered]     = ImVec4(0.26f, 0.59f, 0.98f, 0.60f);
    c[ImGuiCol_ButtonActive]      = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    c[ImGuiCol_SliderGrab]        = ImVec4(0.26f, 0.59f, 0.98f, 0.70f);
    c[ImGuiCol_SliderGrabActive]  = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    c[ImGuiCol_CheckMark]         = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    c[ImGuiCol_Separator]         = ImVec4(0.25f, 0.25f, 0.28f, 0.50f);
    c[ImGuiCol_Text]              = ImVec4(0.90f, 0.90f, 0.92f, 1.00f);
    c[ImGuiCol_TextDisabled]      = ImVec4(0.50f, 0.50f, 0.52f, 1.00f);
}

void UIManager::SetTheme(const UITheme& theme) {
    m_Theme = theme;
    ApplyTheme();
}

void UIManager::BeginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void UIManager::EndFrame() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void UIManager::Render() {
    ImGuiIO& io = ImGui::GetIO();
    float screenW = io.DisplaySize.x;
    float screenH = io.DisplaySize.y;

    // ===== Main menu bar (always at top) =====
    float menuBarH = 0.0f;
    if (ImGui::BeginMainMenuBar()) {
        menuBarH = ImGui::GetWindowSize().y;
        RenderMenuBar();
        ImGui::EndMainMenuBar();
    }

    // Layout constants
    float toolbarW  = 48.0f;
    float rightW    = 280.0f;
    float statusH   = 26.0f;
    float canvasX   = toolbarW;
    float canvasY   = menuBarH;
    float canvasW   = screenW - toolbarW - rightW;
    float canvasH   = screenH - menuBarH - statusH;

    // ===== Toolbar (left) =====
    RenderToolbar(0, menuBarH, toolbarW, screenH - menuBarH - statusH);

    // ===== Canvas (center) =====
    ImGui::SetNextWindowPos(ImVec2(canvasX, canvasY));
    ImGui::SetNextWindowSize(ImVec2(canvasW, canvasH));
    ImGui::Begin("Canvas", nullptr,
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar);
    {
        ImVec2 avail = ImGui::GetContentRegionAvail();
        if (avail.x > 0 && avail.y > 0) {
            ImGui::InvisibleButton("##canvas", avail);
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 p0 = ImGui::GetItemRectMin();
            ImVec2 p1 = ImGui::GetItemRectMax();
            // Checkerboard background
            float gridSz = 16.0f;
            for (float y = p0.y; y < p1.y; y += gridSz) {
                for (float x = p0.x; x < p1.x; x += gridSz) {
                    int ix = (int)((x - p0.x) / gridSz);
                    int iy = (int)((y - p0.y) / gridSz);
                    ImU32 col = ((ix + iy) % 2 == 0) ? IM_COL32(50,50,54,255) : IM_COL32(40,40,44,255);
                    dl->AddRectFilled(ImVec2(x, y),
                        ImVec2(std::min(x + gridSz, p1.x), std::min(y + gridSz, p1.y)), col);
                }
            }
            // Center text
            const char* msg = "Open or create an image (File > New / Open)";
            ImVec2 tsz = ImGui::CalcTextSize(msg);
            dl->AddText(ImVec2((p0.x+p1.x-tsz.x)*0.5f, (p0.y+p1.y-tsz.y)*0.5f),
                        IM_COL32(140,140,150,200), msg);
        }
    }
    ImGui::End();

    // ===== Right panels =====
    float rightX = screenW - rightW;
    float panelY = menuBarH;
    float layerH = canvasH * 0.35f;
    float propsH = canvasH * 0.30f;
    float colorH = canvasH * 0.35f;

    // --- Layers ---
    ImGui::SetNextWindowPos(ImVec2(rightX, panelY));
    ImGui::SetNextWindowSize(ImVec2(rightW, layerH));
    ImGui::Begin("Layers", nullptr,
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
    {
        if (ImGui::Button("+ New Layer", ImVec2(-1, 0))) {}
        ImGui::SameLine();
        ImGui::Separator();
        for (int i = 0; i < 3; ++i) {
            char buf[64];
            snprintf(buf, sizeof(buf), "  Layer %d", i + 1);
            bool sel = (i == 0);
            ImGui::PushID(i);
            if (ImGui::Selectable(buf, sel)) {}
            ImGui::PopID();
        }
        ImGui::Separator();
        static float opacity = 1.0f;
        ImGui::SliderFloat("Opacity", &opacity, 0.0f, 1.0f);
        static int blendMode = 0;
        const char* blendModes[] = {"Normal","Multiply","Screen","Overlay",
                                     "Soft Light","Hard Light","Darken","Lighten"};
        ImGui::Combo("Blend", &blendMode, blendModes, IM_ARRAYSIZE(blendModes));
    }
    ImGui::End();
    panelY += layerH;

    // --- Properties ---
    ImGui::SetNextWindowPos(ImVec2(rightX, panelY));
    ImGui::SetNextWindowSize(ImVec2(rightW, propsH));
    ImGui::Begin("Properties", nullptr,
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
    {
        ImGui::Text("Transform");
        ImGui::Separator();
        static float pos[2] = {0, 0};
        ImGui::DragFloat2("Position", pos, 1.0f);
        static float scl[2] = {100, 100};
        ImGui::DragFloat2("Scale %%", scl, 0.5f, 1.0f, 1000.0f);
        static float rot = 0.0f;
        ImGui::DragFloat("Rotation", &rot, 0.5f, -360, 360);
        ImGui::Separator();
        ImGui::Text("Filters");
        if (ImGui::Button("Brightness/Contrast", ImVec2(-1, 0))) {}
        if (ImGui::Button("Hue/Saturation",      ImVec2(-1, 0))) {}
        if (ImGui::Button("Gaussian Blur",        ImVec2(-1, 0))) {}
        if (ImGui::Button("Sharpen",              ImVec2(-1, 0))) {}
    }
    ImGui::End();
    panelY += propsH;

    // --- Color ---
    ImGui::SetNextWindowPos(ImVec2(rightX, panelY));
    ImGui::SetNextWindowSize(ImVec2(rightW, colorH));
    ImGui::Begin("Color", nullptr,
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
    {
        static float color[4] = {1.0f, 0.3f, 0.2f, 1.0f};
        ImGui::ColorPicker4("##picker", color,
            ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_AlphaBar);
    }
    ImGui::End();

    // ===== Status bar =====
    RenderStatusBar(0, screenH - statusH, screenW, statusH);

    // ===== Registered panels =====
    for (auto& panel : m_Panels) {
        if (panel->IsVisible()) {
            ImGui::Begin(panel->GetTitle().c_str(), nullptr);
            panel->OnRender();
            ImGui::End();
        }
    }

    RenderNotifications(io.DeltaTime);
    RenderModals();
}

// ---------- Menu bar content -----------------------------------------
void UIManager::RenderMenuBar() {
    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("New", "Ctrl+N")) {
            Application::Get().NewProject(2048, 2048, 16);
        }
        if (ImGui::MenuItem("Open", "Ctrl+O")) {
            auto filepath = ImageIO::OpenFileDialog("Open Image");
            if (!filepath.empty()) {
                auto image = ImageIO::LoadImage(filepath);
                if (image) {
                    Application::Get().GetLayerStack().CreateLayerFromImage(image, filepath);
                }
            }
        }
        if (ImGui::MenuItem("Import as Layer", "Ctrl+Shift+I")) {
            auto files = ImageIO::OpenMultipleFilesDialog("Import Images");
            ImageIO::HandleFileDrop(files);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Save", "Ctrl+S")) {
            Application::Get().SaveProject("untitled.pie");
        }
        if (ImGui::MenuItem("Save As...", "Ctrl+Shift+S")) {
            auto filepath = ImageIO::SaveFileDialog("Save Project");
            if (!filepath.empty()) {
                Application::Get().SaveProject(filepath);
            }
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Export As...", "Ctrl+Shift+E")) {
            auto filepath = ImageIO::SaveFileDialog("Export Image", ImageFormat::PNG);
            if (!filepath.empty()) {
                Application::Get().ExportImage(filepath, ImageIO::GetFormatExtension(ImageIO::DetectFormat(filepath)));
            }
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Quit", "Alt+F4")) {
            Application::Get().RequestQuit();
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Edit")) {
        ImGui::MenuItem("Undo", "Ctrl+Z");
        ImGui::MenuItem("Redo", "Ctrl+Y");
        ImGui::Separator();
        ImGui::MenuItem("Cut",   "Ctrl+X");
        ImGui::MenuItem("Copy",  "Ctrl+C");
        ImGui::MenuItem("Paste", "Ctrl+V");
        ImGui::Separator();
        ImGui::MenuItem("Preferences...");
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Image")) {
        ImGui::MenuItem("Resize Canvas...");
        ImGui::MenuItem("Crop to Selection");
        ImGui::Separator();
        ImGui::MenuItem("Rotate 90 CW");
        ImGui::MenuItem("Rotate 90 CCW");
        ImGui::MenuItem("Flip Horizontal");
        ImGui::MenuItem("Flip Vertical");
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Layer")) {
        ImGui::MenuItem("New Layer", "Ctrl+Shift+N");
        ImGui::MenuItem("Duplicate Layer");
        ImGui::MenuItem("Delete Layer");
        ImGui::Separator();
        ImGui::MenuItem("Merge Down");
        ImGui::MenuItem("Flatten Image");
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Filter")) {
        if (ImGui::BeginMenu("Blur")) {
            ImGui::MenuItem("Gaussian Blur");
            ImGui::MenuItem("Box Blur");
            ImGui::MenuItem("Motion Blur");
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Sharpen")) {
            ImGui::MenuItem("Unsharp Mask");
            ImGui::MenuItem("High Pass");
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Color")) {
            ImGui::MenuItem("Brightness / Contrast");
            ImGui::MenuItem("Hue / Saturation");
            ImGui::MenuItem("Color Balance");
            ImGui::MenuItem("Levels");
            ImGui::MenuItem("Curves");
            ImGui::EndMenu();
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("View")) {
        ImGui::MenuItem("Zoom In",  "Ctrl++");
        ImGui::MenuItem("Zoom Out", "Ctrl+-");
        ImGui::MenuItem("Fit to Window", "Ctrl+0");
        ImGui::Separator();
        ImGui::MenuItem("Show Grid");
        ImGui::MenuItem("Show Rulers");
        ImGui::MenuItem("Show Guides");
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Window")) {
        ImGui::MenuItem("Layers");
        ImGui::MenuItem("Properties");
        ImGui::MenuItem("Color");
        ImGui::MenuItem("Histogram");
        ImGui::MenuItem("History");
        ImGui::MenuItem("Node Editor");
        ImGui::Separator();
        ImGui::MenuItem("Reset Layout");
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Help")) {
        ImGui::MenuItem("Documentation");
        ImGui::MenuItem("Keyboard Shortcuts");
        ImGui::Separator();
        ImGui::MenuItem("About Pro Image Editor");
        ImGui::EndMenu();
    }
}

// ---------- Toolbar --------------------------------------------------
void UIManager::RenderToolbar(float x, float y, float w, float h) {
    ImGui::SetNextWindowPos(ImVec2(x, y));
    ImGui::SetNextWindowSize(ImVec2(w, h));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4, 8));
    ImGui::Begin("##Toolbar", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoCollapse);
    ImGui::PopStyleVar();

    struct ToolDef { const char* icon; const char* tooltip; };
    static const ToolDef tools[] = {
        {"V","Move (V)"}, {"M","Marquee (M)"}, {"L","Lasso (L)"},
        {"W","Magic Wand (W)"}, {"C","Crop (C)"}, {"I","Eyedropper (I)"},
        {"B","Brush (B)"}, {"E","Eraser (E)"}, {"G","Gradient (G)"},
        {"S","Stamp (S)"}, {"T","Text (T)"}, {"P","Pen (P)"},
        {"H","Hand (H)"}, {"Z","Zoom (Z)"},
    };
    static int active = 0;
    for (int i = 0; i < (int)(sizeof(tools)/sizeof(tools[0])); ++i) {
        bool sel = (active == i);
        if (sel) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.26f,0.59f,0.98f,0.70f));
        if (ImGui::Button(tools[i].icon, ImVec2(36, 36))) active = i;
        if (sel) ImGui::PopStyleColor();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tools[i].tooltip);
    }
    ImGui::End();
}

// ---------- Status bar -----------------------------------------------
void UIManager::RenderStatusBar(float x, float y, float w, float h) {
    ImGui::SetNextWindowPos(ImVec2(x, y));
    ImGui::SetNextWindowSize(ImVec2(w, h));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 4));
    ImGui::Begin("##StatusBar", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoCollapse);
    ImGui::PopStyleVar();

    ImGui::Text("Ready");
    ImGui::SameLine(200);
    ImGui::Text("2048 x 2048  |  16-bit  |  RGBA");
    ImGui::SameLine(500);
    ImGui::Text("Zoom: 100%%");
    ImGui::SameLine(ImGui::GetWindowWidth() - 160);
    ImGui::Text("FPS: %.0f", ImGui::GetIO().Framerate);
    ImGui::End();
}

// ---------- Notifications --------------------------------------------
void UIManager::RenderNotifications(float dt) {
    for (int i = (int)m_Notifications.size() - 1; i >= 0; --i) {
        m_Notifications[i].remainingTime -= dt;
        if (m_Notifications[i].remainingTime <= 0) {
            m_Notifications.erase(m_Notifications.begin() + i);
        }
    }
}

// ---------- Modals ---------------------------------------------------
void UIManager::RenderModals() {
    for (auto& modal : m_ModalStack) {
        if (ImGui::BeginPopupModal(modal.name.c_str(), nullptr,
                                   ImGuiWindowFlags_AlwaysAutoResize)) {
            modal.renderFunc();
            ImGui::EndPopup();
        }
    }
}

// ---------- Panel / Dialog helpers -----------------------------------
void UIManager::RegisterPanel(Panel::Ptr panel) {
    m_Panels.push_back(panel);
    m_PanelMap[panel->GetName()] = panel;
}

void UIManager::UnregisterPanel(const std::string& name) {
    m_PanelMap.erase(name);
    m_Panels.erase(std::remove_if(m_Panels.begin(), m_Panels.end(),
        [&](const Panel::Ptr& p) { return p->GetName() == name; }),
        m_Panels.end());
}

Panel::Ptr UIManager::GetPanel(const std::string& name) {
    auto it = m_PanelMap.find(name);
    return it != m_PanelMap.end() ? it->second : nullptr;
}

void UIManager::SaveLayout(const std::string&) {}
void UIManager::LoadLayout(const std::string&) {}
void UIManager::ResetLayout() {}

void UIManager::ShowMessageBox(const std::string&, const std::string&) {}
bool UIManager::ShowConfirmDialog(const std::string&, const std::string&) { return false; }
std::string UIManager::ShowFileDialog(const std::string&, const std::vector<std::string>&, bool) { return ""; }

void UIManager::ShowNotification(const std::string& message, float duration) {
    m_Notifications.push_back({message, duration});
}

void UIManager::PushModal(const std::string& name, std::function<void()> renderFunc) {
    m_ModalStack.push_back({name, renderFunc});
    ImGui::OpenPopup(name.c_str());
}

void UIManager::PopModal() {
    if (!m_ModalStack.empty()) m_ModalStack.pop_back();
}

bool UIManager::WantCaptureMouse() const {
    return ImGui::GetIO().WantCaptureMouse;
}

bool UIManager::WantCaptureKeyboard() const {
    return ImGui::GetIO().WantCaptureKeyboard;
}

} // namespace ProImageEditor
