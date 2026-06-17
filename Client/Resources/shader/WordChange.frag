#version 440

layout(location = 0) in vec4 aVertex;
layout(location = 1) in vec2 aTexCoord;

layout(location = 0) out vec2 qt_TexCoord0;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 effectColor;
};

void main() {
    qt_TexCoord0 = aTexCoord;
    gl_Position = qt_Matrix * aVertex;
}
