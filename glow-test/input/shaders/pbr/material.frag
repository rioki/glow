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

in vec3 var_Position;
in vec3 var_Normal;
in vec4 var_Tangent;
in vec2 var_UV;

uniform sampler2D uni_Albedo;
uniform sampler2D uni_Normal;
uniform sampler2D uni_Surface;
uniform samplerCube uni_Irradiance;
uniform samplerCube uni_Reflection;
uniform sampler2D uni_BRDF;
uniform vec3 uni_Camera;
uniform vec3 uni_SphereCenter;
uniform bool uni_UseARM;
uniform bool uni_Ground;
uniform float uni_Clearcoat;

layout(location = 0) out vec4 out_Color;

vec3 sampleReflection(vec3 d, float r)
{
    float maxLod = float(textureQueryLevels(uni_Reflection) - 1);
    float lod = r * maxLod;
    float low = floor(lod);
    // Glow's combined filter selects nearest mip levels; blend roughness levels explicitly.
    return mix(textureLod(uni_Reflection, d, low).rgb, textureLod(uni_Reflection, d, min(low + 1.0, maxLod)).rgb, fract(lod));
}

void main()
{
    vec3 ng = normalize(var_Normal);
    vec3 t = normalize(var_Tangent.xyz - ng * dot(ng, var_Tangent.xyz));
    vec3 b = normalize(cross(ng, t)) * var_Tangent.w;
    vec3 nt = texture(uni_Normal, var_UV).xyz * 2.0 - 1.0;
    vec3 n = normalize(mat3(t, b, ng) * nt);
    vec3 v = normalize(uni_Camera - var_Position);
    float nv = max(dot(n, v), 0.001);

    // Albedo is sampled from an sRGB texture; all other maps and lighting are linear.
    vec3 c = texture(uni_Albedo, var_UV).rgb;
    vec3 s = texture(uni_Surface, var_UV).rgb;
    float ao = uni_UseARM ? s.r : 1.0;
    float r = clamp(uni_UseARM ? s.g : s.r, 0.035, 1.0);
    float m = uni_UseARM ? s.b : 0.0;

    if (uni_Ground)
    {
        // Approximate cosine-weighted visibility of the sphere's solid angle.
        // This is contact occlusion, not a directional shadow or another light.
        vec3 d = uni_SphereCenter - var_Position;
        float d2 = max(dot(d, d), 1.0);
        float occ = max(dot(ng, normalize(d)), 0.0) / d2;
        ao *= max(1.0 - occ, 0.03);
    }

    vec3 f0 = mix(vec3(0.04), c, m);
    vec3 f = f0 + (max(vec3(1.0 - r), f0) - f0) * pow(1.0 - nv, 5.0);
    vec3 kd = texture(uni_Irradiance, n).rgb * c * (1.0 - f) * (1.0 - m);
    vec2 brdf = texture(uni_BRDF, vec2(nv, r)).rg;
    vec3 ks = sampleReflection(reflect(-v, n), r) * (f0 * brdf.x + brdf.y);
    vec3 lo = (kd + ks) * ao;

    if (uni_Clearcoat > 0.0)
    {
        // A smooth dielectric varnish over the textured wood substrate.
        const float rc = 0.07;
        vec3 nc = normalize(mix(n, ng, 0.85));
        float nvc = max(dot(nc, v), 0.001);
        float fc = 0.04 + 0.96 * pow(1.0 - nvc, 5.0);
        vec2 bc = texture(uni_BRDF, vec2(nvc, rc)).rg;
        vec3 coat = sampleReflection(reflect(-v, nc), rc) * (0.04 * bc.x + bc.y);
        lo = lo * (1.0 - uni_Clearcoat * fc) + uni_Clearcoat * coat * ao;
    }

    out_Color = vec4(max(lo, vec3(0.0)), 1.0);
}
