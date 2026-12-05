// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#version 460 core
#include "cube.glsl"
#include "tonemap.glsl"

in vec2 var_UV;
uniform samplerCube uni_Environment;
uniform float uni_Exposure;
layout(location = 0) out vec4 out_Color;

void main()
{
    vec2 grid = var_UV * vec2(4.0, 3.0);
    ivec2 cell = ivec2(floor(grid));
    int face = -1;
    if (cell.y == 1)
    {
        const int row[4] = int[4](1, 4, 0, 5);
        face = row[cell.x];
    }
    else if (cell.x == 1)
    {
        face = cell.y == 2 ? 2 : 3;
    }
    if (face < 0)
    {
        out_Color = vec4(0.025, 0.025, 0.025, 1.0);
        return;
    }
    vec2 uv = fract(grid);
    vec3 d = cubeDirection(vec2(uv.x, 1.0 - uv.y), face);
    out_Color = vec4(displayColor(textureLod(uni_Environment, d, 0.0).rgb, uni_Exposure), 1.0);
}
