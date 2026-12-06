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
layout(location = 0) out vec4 out_Color;

void main()
{
    const uint count = 512u;
    vec3 n = cubeDirection(var_UV, uni_Face);
    mat3 tbn = tangentFrame(n);
    vec3 sum = vec3(0.0);
    for (uint i = 0u; i < count; ++i)
    {
        vec2 xi = hammersley(i, count);
        float phi = 2.0 * PI * xi.x;
        float r = sqrt(xi.y);
        vec3 l = vec3(cos(phi) * r, sin(phi) * r, sqrt(1.0 - xi.y));
        // A finite source footprint keeps the small, very bright sun stable.
        sum += textureLod(uni_Environment, tbn * l, 4.0).rgb;
    }
    // Cosine-weighted expectation is irradiance / PI, ready to multiply by albedo.
    out_Color = vec4(sum / float(count), 1.0);
}
