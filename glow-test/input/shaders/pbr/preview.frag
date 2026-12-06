// OpenGL Object Wrapper
// Copyright 2016-2026 Sean Farrell <sean.farrell@rioki.org>
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.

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
