#pragma once

#include "Node.hpp"
#include "graphics/Shader.hpp"
#include "graphics/Framebuffer.hpp"

namespace ProImageEditor {

// ============== Input/Output Nodes ==============

class ImageInputNode : public Node {
public:
    ImageInputNode();
    void Process() override;
    void RenderProperties() override;
    
    void SetImage(std::shared_ptr<Texture> image);

private:
    std::shared_ptr<Texture> m_Image;
};

class ImageOutputNode : public Node {
public:
    ImageOutputNode();
    void Process() override;
    void RenderProperties() override;
    
    std::shared_ptr<Texture> GetResult() const { return m_Result; }

private:
    std::shared_ptr<Texture> m_Result;
};

// ============== Color Adjustment Nodes ==============

class BrightnessContrastNode : public Node {
public:
    BrightnessContrastNode();
    void Process() override;
    void RenderProperties() override;

private:
    float m_Brightness = 0.0f;
    float m_Contrast = 0.0f;
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

class HSLAdjustNode : public Node {
public:
    HSLAdjustNode();
    void Process() override;
    void RenderProperties() override;

private:
    float m_Hue = 0.0f;
    float m_Saturation = 0.0f;
    float m_Lightness = 0.0f;
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

class CurvesNode : public Node {
public:
    CurvesNode();
    void Process() override;
    void RenderProperties() override;
    void RenderContent() override;

private:
    struct Curve {
        std::vector<glm::vec2> points;
        std::vector<float> lut; // Look-up table
        void RecalculateLUT();
    };
    
    Curve m_RGB;
    Curve m_Red;
    Curve m_Green;
    Curve m_Blue;
    int m_ActiveCurve = 0;
    
    std::shared_ptr<Texture> m_LUTTexture;
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

class LevelsNode : public Node {
public:
    LevelsNode();
    void Process() override;
    void RenderProperties() override;

private:
    glm::vec3 m_InputBlack = glm::vec3(0.0f);
    glm::vec3 m_InputWhite = glm::vec3(1.0f);
    glm::vec3 m_Gamma = glm::vec3(1.0f);
    glm::vec3 m_OutputBlack = glm::vec3(0.0f);
    glm::vec3 m_OutputWhite = glm::vec3(1.0f);
    
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

class ColorBalanceNode : public Node {
public:
    ColorBalanceNode();
    void Process() override;
    void RenderProperties() override;

private:
    glm::vec3 m_Shadows = glm::vec3(0.0f);
    glm::vec3 m_Midtones = glm::vec3(0.0f);
    glm::vec3 m_Highlights = glm::vec3(0.0f);
    bool m_PreserveLuminosity = true;
    
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

// ============== Filter Nodes ==============

class BlurNode : public Node {
public:
    enum class BlurType {
        Gaussian,
        Box,
        Motion,
        Radial,
        Surface
    };
    
    BlurNode();
    void Process() override;
    void RenderProperties() override;

private:
    BlurType m_Type = BlurType::Gaussian;
    float m_Radius = 5.0f;
    float m_Angle = 0.0f;
    glm::vec2 m_Center = glm::vec2(0.5f);
    
    std::shared_ptr<Shader> m_HorizontalShader;
    std::shared_ptr<Shader> m_VerticalShader;
    std::shared_ptr<Framebuffer> m_TempBuffer;
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

class SharpenNode : public Node {
public:
    SharpenNode();
    void Process() override;
    void RenderProperties() override;

private:
    float m_Amount = 1.0f;
    float m_Radius = 1.0f;
    float m_Threshold = 0.0f;
    
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

class EdgeDetectNode : public Node {
public:
    enum class Method {
        Sobel,
        Prewitt,
        Laplacian,
        Canny
    };
    
    EdgeDetectNode();
    void Process() override;
    void RenderProperties() override;

private:
    Method m_Method = Method::Sobel;
    float m_Threshold = 0.1f;
    
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

class NoiseNode : public Node {
public:
    enum class NoiseType {
        Perlin,
        Simplex,
        Worley,
        Value,
        White
    };
    
    NoiseNode();
    void Process() override;
    void RenderProperties() override;

private:
    NoiseType m_Type = NoiseType::Perlin;
    float m_Scale = 10.0f;
    int m_Octaves = 4;
    float m_Persistence = 0.5f;
    float m_Lacunarity = 2.0f;
    glm::vec2 m_Offset = glm::vec2(0.0f);
    int m_Seed = 0;
    
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

// ============== Blend Nodes ==============

class BlendNode : public Node {
public:
    BlendNode();
    void Process() override;
    void RenderProperties() override;

private:
    BlendMode m_BlendMode = BlendMode::Normal;
    float m_Opacity = 1.0f;
    
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

class MaskNode : public Node {
public:
    MaskNode();
    void Process() override;
    void RenderProperties() override;

private:
    bool m_Invert = false;
    float m_Feather = 0.0f;
    
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

// ============== Transform Nodes ==============

class TransformNode : public Node {
public:
    TransformNode();
    void Process() override;
    void RenderProperties() override;

private:
    glm::vec2 m_Position = glm::vec2(0.0f);
    glm::vec2 m_Scale = glm::vec2(1.0f);
    float m_Rotation = 0.0f;
    glm::vec2 m_Pivot = glm::vec2(0.5f);
    int m_FilterMode = 1; // 0: Nearest, 1: Bilinear, 2: Bicubic
    
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

class CropNode : public Node {
public:
    CropNode();
    void Process() override;
    void RenderProperties() override;

private:
    glm::ivec4 m_CropRect = glm::ivec4(0, 0, 100, 100);
    
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

// ============== Utility Nodes ==============

class SplitChannelsNode : public Node {
public:
    SplitChannelsNode();
    void Process() override;

private:
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_RedBuffer;
    std::shared_ptr<Framebuffer> m_GreenBuffer;
    std::shared_ptr<Framebuffer> m_BlueBuffer;
    std::shared_ptr<Framebuffer> m_AlphaBuffer;
};

class CombineChannelsNode : public Node {
public:
    CombineChannelsNode();
    void Process() override;

private:
    std::shared_ptr<Shader> m_Shader;
    std::shared_ptr<Framebuffer> m_OutputBuffer;
};

class HistogramNode : public Node {
public:
    HistogramNode();
    void Process() override;
    void RenderContent() override;

private:
    std::vector<int> m_RedHistogram;
    std::vector<int> m_GreenHistogram;
    std::vector<int> m_BlueHistogram;
    std::vector<int> m_LuminanceHistogram;
};

} // namespace ProImageEditor