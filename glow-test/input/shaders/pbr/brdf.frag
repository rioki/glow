// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#version 460 core
#include "sampling.glsl"

in vec2 var_UV;
layout(location = 0) out vec2 out_BRDF;

void main()
{
    const uint count = 512u;
    float nv = max(var_UV.x, 0.0001);
    float r = max(var_UV.y, 0.001);
    vec3 v = vec3(sqrt(max(1.0 - nv * nv, 0.0)), 0.0, nv);
    vec3 n = vec3(0.0, 0.0, 1.0);
    vec2 sum = vec2(0.0);
    for (uint i = 0u; i < count; ++i)
    {
        vec3 h = importanceGGX(hammersley(i, count), r, n);
        vec3 l = normalize(2.0 * dot(v, h) * h - v);
        float nl = max(l.z, 0.0);
        float nh = max(h.z, 0.0);
        float vh = max(dot(v, h), 0.0);
        if (nl > 0.0)
        {
            float g = geometryIBL(nv, nl, r) * vh / max(nh * nv, 0.00001);
            float f = pow(1.0 - vh, 5.0);
            sum += vec2(1.0 - f, f) * g;
        }
    }
    out_BRDF = sum / float(count);
}
