#version 450 core

layout(location = 0) in vec2 v_TexCoord;
layout(location = 0) out vec4 fragColor;

uniform sampler2D u_Texture;
uniform vec4 u_Tint = vec4(1.0);
uniform float u_Opacity = 1.0;

void main() {
    vec4 color = texture(u_Texture, v_TexCoord) * u_Tint;
    color.a *= u_Opacity;
    fragColor = color;
}