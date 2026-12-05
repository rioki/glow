#version 460 core
#include "parts/color.glsl"
layout(location = 0) out vec4 out_Color;
void main() { out_Color = color(); }
