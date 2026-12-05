// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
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
