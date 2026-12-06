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
#include "sampling.glsl"

in vec2 var_UV;
uniform samplerCube uni_Environment;
uniform int uni_Face;
uniform float uni_Roughness;
layout(location = 0) out vec4 out_Color;

void main()
{
    vec3 n = cubeDirection(var_UV, uni_Face);
    if (uni_Roughness < 0.001)
    {
        out_Color = vec4(textureLod(uni_Environment, n, 0.0).rgb, 1.0);
        return;
    }

    const uint count = 512u;
    float res = float(textureSize(uni_Environment, 0).x);
    float wt = 4.0 * PI / (6.0 * res * res);
    float maxLod = float(textureQueryLevels(uni_Environment) - 1);
    vec3 sum = vec3(0.0);
    float w = 0.0;
    for (uint i = 0u; i < count; ++i)
    {
        vec3 h = importanceGGX(hammersley(i, count), uni_Roughness, n);
        vec3 l = normalize(2.0 * dot(n, h) * h - n);
        float nl = max(dot(n, l), 0.0);
        if (nl > 0.0)
        {
            float nh = max(dot(n, h), 0.0);
            float pdf = distributionGGX(nh, uni_Roughness) * nh / max(4.0 * dot(n, h), 0.00001);
            float ws = 1.0 / (float(count) * max(pdf, 0.00001));
            float lod = clamp(0.5 * log2(ws / wt), 0.0, maxLod);
            sum += textureLod(uni_Environment, l, lod).rgb * nl;
            w += nl;
        }
    }
    out_Color = vec4(sum / max(w, 0.00001), 1.0);
}
