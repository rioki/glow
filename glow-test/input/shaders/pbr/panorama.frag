// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#version 460 core
#include "cube.glsl"

in vec2 var_UV;
uniform sampler2D uni_Panorama;
uniform int uni_Face;
layout(location = 0) out vec4 out_Color;

void main()
{
    const float PI = 3.14159265358979323846;
    vec3 d = cubeDirection(var_UV, uni_Face);
    vec2 uv = vec2(atan(d.z, d.x) / (2.0 * PI) + 0.5, 0.5 - asin(clamp(d.y, -1.0, 1.0)) / PI);
    // Repeat across longitude, but do not wrap north/south into each other.
    float dt = 0.5 / float(textureSize(uni_Panorama, 0).y);
    uv.y = clamp(uv.y, dt, 1.0 - dt);
    out_Color = vec4(max(textureLod(uni_Panorama, uv, 0.0).rgb, vec3(0.0)), 1.0);
}
