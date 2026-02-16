#include "image/ColorSpace.hpp"
#include <cmath>
#include <algorithm>

namespace ProImageEditor {

// sRGB primaries to XYZ matrix
static const glm::mat3 sRGBToXYZ = glm::mat3(
    0.4124564f, 0.2126729f, 0.0193339f,
    0.3575761f, 0.7151522f, 0.1191920f,
    0.1804375f, 0.0721750f, 0.9503041f
);

static const glm::mat3 XYZTosRGB = glm::mat3(
     3.2404542f, -0.9692660f,  0.0556434f,
    -1.5371385f,  1.8760108f, -0.2040259f,
    -0.4985314f,  0.0415560f,  1.0572252f
);

// Adobe RGB primaries
static const glm::mat3 AdobeRGBToXYZ = glm::mat3(
    0.5767309f, 0.2973769f, 0.0270343f,
    0.1855540f, 0.6273491f, 0.0706872f,
    0.1881852f, 0.0752741f, 0.9911085f
);

static const glm::mat3 XYZToAdobeRGB = glm::mat3(
     2.0413690f, -0.9692660f,  0.0134474f,
    -0.5649464f,  1.8760108f, -0.1183897f,
    -0.3446944f,  0.0415560f,  1.0154096f
);

// ProPhoto RGB primaries
static const glm::mat3 ProPhotoRGBToXYZ = glm::mat3(
    0.7976749f, 0.2880402f, 0.0000000f,
    0.1351917f, 0.7118741f, 0.0000000f,
    0.0313534f, 0.0000857f, 0.8252100f
);

static const glm::mat3 XYZToProPhotoRGB = glm::mat3(
     1.3459433f, -0.5445989f,  0.0000000f,
    -0.2556075f,  1.5081673f,  0.0000000f,
    -0.0511118f,  0.0205351f,  1.2118128f
);

float ColorSpace::SRGBToLinear(float value) {
    if (value <= 0.04045f) {
        return value / 12.92f;
    }
    return std::pow((value + 0.055f) / 1.055f, 2.4f);
}

float ColorSpace::LinearToSRGB(float value) {
    if (value <= 0.0031308f) {
        return value * 12.92f;
    }
    return 1.055f * std::pow(value, 1.0f / 2.4f) - 0.055f;
}

glm::vec3 ColorSpace::SRGBToLinear(const glm::vec3& color) {
    return glm::vec3(
        SRGBToLinear(color.r),
        SRGBToLinear(color.g),
        SRGBToLinear(color.b)
    );
}

glm::vec3 ColorSpace::LinearToSRGB(const glm::vec3& color) {
    return glm::vec3(
        LinearToSRGB(color.r),
        LinearToSRGB(color.g),
        LinearToSRGB(color.b)
    );
}

float ColorSpace::GammaToLinear(float value, float gamma) {
    return std::pow(value, gamma);
}

float ColorSpace::LinearToGamma(float value, float gamma) {
    return std::pow(value, 1.0f / gamma);
}

glm::vec3 ColorSpace::ToXYZ(const glm::vec3& color, ColorSpaceType space) {
    glm::vec3 linear;
    
    switch (space) {
        case ColorSpaceType::sRGB:
            linear = SRGBToLinear(color);
            return sRGBToXYZ * linear;
        
        case ColorSpaceType::LinearSRGB:
        case ColorSpaceType::Linear:
            return sRGBToXYZ * color;
        
        case ColorSpaceType::AdobeRGB:
            linear = glm::vec3(
                std::pow(color.r, 2.2f),
                std::pow(color.g, 2.2f),
                std::pow(color.b, 2.2f)
            );
            return AdobeRGBToXYZ * linear;
        
        case ColorSpaceType::ProPhotoRGB:
            linear = glm::vec3(
                std::pow(color.r, 1.8f),
                std::pow(color.g, 1.8f),
                std::pow(color.b, 1.8f)
            );
            return ProPhotoRGBToXYZ * linear;
        
        default:
            return sRGBToXYZ * SRGBToLinear(color);
    }
}

glm::vec3 ColorSpace::FromXYZ(const glm::vec3& xyz, ColorSpaceType space) {
    glm::vec3 linear;
    
    switch (space) {
        case ColorSpaceType::sRGB:
            linear = XYZTosRGB * xyz;
            return LinearToSRGB(linear);
        
        case ColorSpaceType::LinearSRGB:
        case ColorSpaceType::Linear:
            return XYZTosRGB * xyz;
        
        case ColorSpaceType::AdobeRGB:
            linear = XYZToAdobeRGB * xyz;
            return glm::vec3(
                std::pow(std::max(0.0f, linear.r), 1.0f / 2.2f),
                std::pow(std::max(0.0f, linear.g), 1.0f / 2.2f),
                std::pow(std::max(0.0f, linear.b), 1.0f / 2.2f)
            );
        
        case ColorSpaceType::ProPhotoRGB:
            linear = XYZToProPhotoRGB * xyz;
            return glm::vec3(
                std::pow(std::max(0.0f, linear.r), 1.0f / 1.8f),
                std::pow(std::max(0.0f, linear.g), 1.0f / 1.8f),
                std::pow(std::max(0.0f, linear.b), 1.0f / 1.8f)
            );
        
        default:
            linear = XYZTosRGB * xyz;
            return LinearToSRGB(linear);
    }
}

glm::vec3 ColorSpace::Convert(const glm::vec3& color, ColorSpaceType from, ColorSpaceType to) {
    if (from == to) return color;
    
    glm::vec3 xyz = ToXYZ(color, from);
    return FromXYZ(xyz, to);
}

// D50 white point for Lab
static const glm::vec3 D50 = glm::vec3(0.96422f, 1.0f, 0.82521f);

static float LabF(float t) {
    const float delta = 6.0f / 29.0f;
    if (t > delta * delta * delta) {
        return std::cbrt(t);
    }
    return t / (3.0f * delta * delta) + 4.0f / 29.0f;
}

static float LabFInverse(float t) {
    const float delta = 6.0f / 29.0f;
    if (t > delta) {
        return t * t * t;
    }
    return 3.0f * delta * delta * (t - 4.0f / 29.0f);
}

glm::vec3 ColorSpace::XYZToLab(const glm::vec3& xyz) {
    float fx = LabF(xyz.x / D50.x);
    float fy = LabF(xyz.y / D50.y);
    float fz = LabF(xyz.z / D50.z);
    
    float L = 116.0f * fy - 16.0f;
    float a = 500.0f * (fx - fy);
    float b = 200.0f * (fy - fz);
    
    return glm::vec3(L, a, b);
}

glm::vec3 ColorSpace::LabToXYZ(const glm::vec3& lab) {
    float fy = (lab.x + 16.0f) / 116.0f;
    float fx = lab.y / 500.0f + fy;
    float fz = fy - lab.z / 200.0f;
    
    float x = D50.x * LabFInverse(fx);
    float y = D50.y * LabFInverse(fy);
    float z = D50.z * LabFInverse(fz);
    
    return glm::vec3(x, y, z);
}

glm::vec3 ColorSpace::RGBToLab(const glm::vec3& rgb, ColorSpaceType space) {
    glm::vec3 xyz = ToXYZ(rgb, space);
    return XYZToLab(xyz);
}

glm::vec3 ColorSpace::LabToRGB(const glm::vec3& lab, ColorSpaceType space) {
    glm::vec3 xyz = LabToXYZ(lab);
    return FromXYZ(xyz, space);
}

glm::vec3 ColorSpace::RGBToHSL(const glm::vec3& rgb) {
    float maxC = std::max({rgb.r, rgb.g, rgb.b});
    float minC = std::min({rgb.r, rgb.g, rgb.b});
    float delta = maxC - minC;
    
    float h = 0.0f, s = 0.0f, l = (maxC + minC) / 2.0f;
    
    if (delta > 0.0001f) {
        s = l > 0.5f ? delta / (2.0f - maxC - minC) : delta / (maxC + minC);
        
        if (maxC == rgb.r) {
            h = (rgb.g - rgb.b) / delta + (rgb.g < rgb.b ? 6.0f : 0.0f);
        } else if (maxC == rgb.g) {
            h = (rgb.b - rgb.r) / delta + 2.0f;
        } else {
            h = (rgb.r - rgb.g) / delta + 4.0f;
        }
        h /= 6.0f;
    }
    
    return glm::vec3(h, s, l);
}

static float HueToRGB(float p, float q, float t) {
    if (t < 0.0f) t += 1.0f;
    if (t > 1.0f) t -= 1.0f;
    if (t < 1.0f / 6.0f) return p + (q - p) * 6.0f * t;
    if (t < 1.0f / 2.0f) return q;
    if (t < 2.0f / 3.0f) return p + (q - p) * (2.0f / 3.0f - t) * 6.0f;
    return p;
}

glm::vec3 ColorSpace::HSLToRGB(const glm::vec3& hsl) {
    float h = hsl.x, s = hsl.y, l = hsl.z;
    
    if (s < 0.0001f) {
        return glm::vec3(l);
    }
    
    float q = l < 0.5f ? l * (1.0f + s) : l + s - l * s;
    float p = 2.0f * l - q;
    
    return glm::vec3(
        HueToRGB(p, q, h + 1.0f / 3.0f),
        HueToRGB(p, q, h),
        HueToRGB(p, q, h - 1.0f / 3.0f)
    );
}

glm::vec3 ColorSpace::RGBToHSV(const glm::vec3& rgb) {
    float maxC = std::max({rgb.r, rgb.g, rgb.b});
    float minC = std::min({rgb.r, rgb.g, rgb.b});
    float delta = maxC - minC;
    
    float h = 0.0f, s = 0.0f, v = maxC;
    
    if (maxC > 0.0001f) {
        s = delta / maxC;
    }
    
    if (delta > 0.0001f) {
        if (maxC == rgb.r) {
            h = (rgb.g - rgb.b) / delta + (rgb.g < rgb.b ? 6.0f : 0.0f);
        } else if (maxC == rgb.g) {
            h = (rgb.b - rgb.r) / delta + 2.0f;
        } else {
            h = (rgb.r - rgb.g) / delta + 4.0f;
        }
        h /= 6.0f;
    }
    
    return glm::vec3(h, s, v);
}

glm::vec3 ColorSpace::HSVToRGB(const glm::vec3& hsv) {
    float h = hsv.x * 6.0f;
    float s = hsv.y;
    float v = hsv.z;
    
    int i = static_cast<int>(std::floor(h)) % 6;
    float f = h - std::floor(h);
    float p = v * (1.0f - s);
    float q = v * (1.0f - s * f);
    float t = v * (1.0f - s * (1.0f - f));
    
    switch (i) {
        case 0: return glm::vec3(v, t, p);
        case 1: return glm::vec3(q, v, p);
        case 2: return glm::vec3(p, v, t);
        case 3: return glm::vec3(p, q, v);
        case 4: return glm::vec3(t, p, v);
        default: return glm::vec3(v, p, q);
    }
}

glm::vec3 ColorSpace::LabToLCH(const glm::vec3& lab) {
    float L = lab.x;
    float C = std::sqrt(lab.y * lab.y + lab.z * lab.z);
    float H = std::atan2(lab.z, lab.y);
    if (H < 0.0f) H += 2.0f * 3.14159265f;
    H = H / (2.0f * 3.14159265f) * 360.0f;
    
    return glm::vec3(L, C, H);
}

glm::vec3 ColorSpace::LCHToLab(const glm::vec3& lch) {
    float L = lch.x;
    float a = lch.y * std::cos(lch.z / 360.0f * 2.0f * 3.14159265f);
    float b = lch.y * std::sin(lch.z / 360.0f * 2.0f * 3.14159265f);
    
    return glm::vec3(L, a, b);
}

// ColorUtils
float ColorUtils::Luminance(const glm::vec3& rgb) {
    return 0.2126f * rgb.r + 0.7152f * rgb.g + 0.0722f * rgb.b;
}

float ColorUtils::PerceivedBrightness(const glm::vec3& rgb) {
    return std::sqrt(0.299f * rgb.r * rgb.r + 0.587f * rgb.g * rgb.g + 0.114f * rgb.b * rgb.b);
}

glm::vec3 ColorUtils::Desaturate(const glm::vec3& rgb, float amount) {
    float lum = Luminance(rgb);
    return glm::mix(rgb, glm::vec3(lum), amount);
}

glm::vec3 ColorUtils::AdjustSaturation(const glm::vec3& rgb, float amount) {
    glm::vec3 hsl = ColorSpace::RGBToHSL(rgb);
    hsl.y = std::clamp(hsl.y + amount, 0.0f, 1.0f);
    return ColorSpace::HSLToRGB(hsl);
}

glm::vec3 ColorUtils::AdjustBrightness(const glm::vec3& rgb, float amount) {
    return glm::clamp(rgb + glm::vec3(amount), 0.0f, 1.0f);
}

glm::vec3 ColorUtils::AdjustContrast(const glm::vec3& rgb, float amount) {
    return glm::clamp((rgb - 0.5f) * (1.0f + amount) + 0.5f, 0.0f, 1.0f);
}

glm::vec3 ColorUtils::AdjustGamma(const glm::vec3& rgb, float gamma) {
    return glm::vec3(
        std::pow(rgb.r, gamma),
        std::pow(rgb.g, gamma),
        std::pow(rgb.b, gamma)
    );
}

glm::vec3 ColorUtils::AdjustHue(const glm::vec3& rgb, float degrees) {
    glm::vec3 hsl = ColorSpace::RGBToHSL(rgb);
    hsl.x = std::fmod(hsl.x + degrees / 360.0f + 1.0f, 1.0f);
    return ColorSpace::HSLToRGB(hsl);
}

glm::vec4 ColorUtils::BlendPremultiplied(const glm::vec4& bottom, const glm::vec4& top) {
    glm::vec3 color = glm::vec3(top) + glm::vec3(bottom) * (1.0f - top.a);
    float alpha = top.a + bottom.a * (1.0f - top.a);
    return glm::vec4(color, alpha);
}

glm::vec4 ColorUtils::BlendStraight(const glm::vec4& bottom, const glm::vec4& top) {
    float alpha = top.a + bottom.a * (1.0f - top.a);
    if (alpha < 0.0001f) return glm::vec4(0.0f);
    
    glm::vec3 color = (glm::vec3(top) * top.a + glm::vec3(bottom) * bottom.a * (1.0f - top.a)) / alpha;
    return glm::vec4(color, alpha);
}

} // namespace ProImageEditor
