#version 450 core

in vec2 v_TexCoord;
out vec4 fragColor;

uniform sampler2D u_Texture;
uniform float u_Radius;
uniform vec2 u_TexelSize;

const int MAX_SAMPLES = 64;
uniform float u_Weights[MAX_SAMPLES];
uniform int u_KernelSize;

void main() {
    vec4 result = texture(u_Texture, v_TexCoord) * u_Weights[0];
    
    for (int i = 1; i < u_KernelSize; i++) {
        vec2 offset = vec2(float(i) * u_TexelSize.x, 0.0);
        result += texture(u_Texture, v_TexCoord + offset) * u_Weights[i];
        result += texture(u_Texture, v_TexCoord - offset) * u_Weights[i];
    }
    
    fragColor = result;
}
