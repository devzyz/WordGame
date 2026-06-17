#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 effectColor;
};

layout(binding = 1) uniform sampler2D source;

void main() {
    vec4 texel = texture(source, qt_TexCoord0);
    if (texel.a > 0.8) {
        fragColor = vec4(effectColor.rgb, texel.a); // 保持原始透明度
    } else {
        fragColor = texel; // 透明部分保持不变
    }
    // fragColor = vec4(effectColor.rgb, texel.a) * qt_Opacity;
}

