// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#version 460 core
#include "tonemap.glsl"

in vec2 var_UV;
uniform sampler2D uni_HDR;
uniform float uni_Exposure;
layout(location = 0) out vec4 out_Color;

void main()
{
    out_Color = vec4(displayColor(texture(uni_HDR, var_UV).rgb, uni_Exposure), 1.0);
}
