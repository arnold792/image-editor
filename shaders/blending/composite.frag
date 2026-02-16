#version 450 core

in vec2 v_TexCoord;
out vec4 fragColor;

uniform sampler2D u_BaseLayer;
uniform sampler2D u_BlendLayer;
uniform sampler2D u_Mask;
uniform int u_BlendMode = 0;
uniform float u_Opacity = 1.0;
uniform bool u_UseMask = false;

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

vec3 blendMode(vec3 base, vec3 blend, int mode) {
    switch (mode) {
        case 0: return blend;
        case 1: return base * blend;
        case 2: return 1.0 - (1.0 - base) * (1.0 - blend);
        case 3: return mix(2.0 * base * blend, 1.0 - 2.0 * (1.0 - base) * (1.0 - blend), step(0.5, base));
        case 4: return mix(base - (1.0 - 2.0 * blend) * base * (1.0 - base), base + (2.0 * blend - 1.0) * (sqrt(base) - base), step(0.5, blend));
        case 5: return mix(2.0 * blend * base, 1.0 - 2.0 * (1.0 - blend) * (1.0 - base), step(0.5, blend));
        case 6: return min(vec3(1.0), base / max(1.0 - blend, 0.0001));
        case 7: return 1.0 - min(vec3(1.0), (1.0 - base) / max(blend, 0.0001));
        case 8: return min(base, blend);
        case 9: return max(base, blend);
        case 10: return abs(base - blend);
        case 11: return base + blend - 2.0 * base * blend;
        case 12: return setLum(setSat(blend, sat(base)), lum(base));
        case 13: return setLum(setSat(base, sat(blend)), lum(base));
        case 14: return setLum(blend, lum(base));
        case 15: return setLum(base, lum(blend));
        case 16: return min(vec3(1.0), base + blend);
        case 17: return max(vec3(0.0), base + blend - 1.0);
        case 18: return max(vec3(0.0), base - blend);
        case 19: return base / max(blend, 0.0001);
        default: return blend;
    }
}

void main() {
    vec4 base = texture(u_BaseLayer, v_TexCoord);
    vec4 blend = texture(u_BlendLayer, v_TexCoord);
    
    float blendOpacity = blend.a * u_Opacity;
    
    if (u_UseMask) {
        float maskValue = texture(u_Mask, v_TexCoord).r;
        blendOpacity *= maskValue;
    }
    
    if (blendOpacity < 0.0001) {
        fragColor = base;
        return;
    }
    
    vec3 blended = blendMode(base.rgb, blend.rgb, u_BlendMode);
    
    float outAlpha = blendOpacity + base.a * (1.0 - blendOpacity);
    vec3 outColor = (blended * blendOpacity + base.rgb * base.a * (1.0 - blendOpacity)) / max(outAlpha, 0.0001);
    
    fragColor = vec4(outColor, outAlpha);
}
