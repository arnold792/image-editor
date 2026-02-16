#version 450 core

// Include this in blend shaders

// Helper functions
float lum(vec3 c) {
    return dot(c, vec3(0.299, 0.587, 0.114));
}

vec3 setLum(vec3 c, float l) {
    float d = l - lum(c);
    c += d;
    float minC = min(min(c.r, c.g), c.b);
    float maxC = max(max(c.r, c.g), c.b);
    
    if (minC < 0.0) {
        c = l + ((c - l) * l) / (l - minC);
    }
    if (maxC > 1.0) {
        c = l + ((c - l) * (1.0 - l)) / (maxC - l);
    }
    return c;
}

float sat(vec3 c) {
    return max(max(c.r, c.g), c.b) - min(min(c.r, c.g), c.b);
}

vec3 setSat(vec3 c, float s) {
    float cmin = min(min(c.r, c.g), c.b);
    float cmax = max(max(c.r, c.g), c.b);
    
    if (cmax > cmin) {
        c = (c - cmin) * s / (cmax - cmin);
    } else {
        c = vec3(0.0);
    }
    return c;
}

// Blend mode functions
vec3 blendNormal(vec3 base, vec3 blend) {
    return blend;
}

vec3 blendMultiply(vec3 base, vec3 blend) {
    return base * blend;
}

vec3 blendScreen(vec3 base, vec3 blend) {
    return 1.0 - (1.0 - base) * (1.0 - blend);
}

vec3 blendOverlay(vec3 base, vec3 blend) {
    return mix(
        2.0 * base * blend,
        1.0 - 2.0 * (1.0 - base) * (1.0 - blend),
        step(0.5, base)
    );
}

vec3 blendSoftLight(vec3 base, vec3 blend) {
    vec3 result = (1.0 - 2.0 * blend) * base * base + 2.0 * blend * base;
    vec3 result2 = (2.0 * blend - 1.0) * (sqrt(base) - base) + base;
    return mix(result, result2, step(0.5, blend));
}

vec3 blendHardLight(vec3 base, vec3 blend) {
    return blendOverlay(blend, base);
}

vec3 blendColorDodge(vec3 base, vec3 blend) {
    return min(vec3(1.0), base / max(1.0 - blend, 0.0001));
}

vec3 blendColorBurn(vec3 base, vec3 blend) {
    return 1.0 - min(vec3(1.0), (1.0 - base) / max(blend, 0.0001));
}

vec3 blendLinearDodge(vec3 base, vec3 blend) {
    return min(vec3(1.0), base + blend);
}

vec3 blendLinearBurn(vec3 base, vec3 blend) {
    return max(vec3(0.0), base + blend - 1.0);
}

vec3 blendDarken(vec3 base, vec3 blend) {
    return min(base, blend);
}

vec3 blendLighten(vec3 base, vec3 blend) {
    return max(base, blend);
}

vec3 blendDifference(vec3 base, vec3 blend) {
    return abs(base - blend);
}

vec3 blendExclusion(vec3 base, vec3 blend) {
    return base + blend - 2.0 * base * blend;
}

vec3 blendSubtract(vec3 base, vec3 blend) {
    return max(vec3(0.0), base - blend);
}

vec3 blendDivide(vec3 base, vec3 blend) {
    return base / max(blend, 0.0001);
}

vec3 blendHue(vec3 base, vec3 blend) {
    return setLum(setSat(blend, sat(base)), lum(base));
}

vec3 blendSaturation(vec3 base, vec3 blend) {
    return setLum(setSat(base, sat(blend)), lum(base));
}

vec3 blendColor(vec3 base, vec3 blend) {
    return setLum(blend, lum(base));
}

vec3 blendLuminosity(vec3 base, vec3 blend) {
    return setLum(base, lum(blend));
}

vec3 blendVividLight(vec3 base, vec3 blend) {
    return mix(
        blendColorBurn(base, 2.0 * blend),
        blendColorDodge(base, 2.0 * (blend - 0.5)),
        step(0.5, blend)
    );
}

vec3 blendLinearLight(vec3 base, vec3 blend) {
    return mix(
        blendLinearBurn(base, 2.0 * blend),
        blendLinearDodge(base, 2.0 * (blend - 0.5)),
        step(0.5, blend)
    );
}

vec3 blendPinLight(vec3 base, vec3 blend) {
    return mix(
        blendDarken(base, 2.0 * blend),
        blendLighten(base, 2.0 * (blend - 0.5)),
        step(0.5, blend)
    );
}

vec3 blendHardMix(vec3 base, vec3 blend) {
    return step(1.0, base + blend);
}

// Main blend function with mode selection
vec3 blend(vec3 base, vec3 blend, int mode) {
    switch (mode) {
        case 0: return blendNormal(base, blend);
        case 1: return blendMultiply(base, blend);
        case 2: return blendScreen(base, blend);
        case 3: return blendOverlay(base, blend);
        case 4: return blendSoftLight(base, blend);
        case 5: return blendHardLight(base, blend);
        case 6: return blendColorDodge(base, blend);
        case 7: return blendColorBurn(base, blend);
        case 8: return blendDarken(base, blend);
        case 9: return blendLighten(base, blend);
        case 10: return blendDifference(base, blend);
        case 11: return blendExclusion(base, blend);
        case 12: return blendHue(base, blend);
        