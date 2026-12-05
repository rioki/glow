// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#version 460 core

in vec2 var_UV;
uniform samplerCube uni_Environment;
uniform mat4 uni_InverseViewProjection;
uniform vec3 uni_Camera;
layout(location = 0) out vec4 out_Color;

void main()
{
    vec4 p = uni_InverseViewProjection * vec4(var_UV * 2.0 - 1.0, 1.0, 1.0);
    vec3 d = normalize(p.xyz / p.w - uni_Camera);
    out_Color = vec4(textureLod(uni_Environment, d, 0.0).rgb, 1.0);
}
