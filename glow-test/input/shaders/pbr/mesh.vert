// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#version 460 core

in vec3 atr_Position;
in vec3 atr_Normal;
in vec4 atr_Tangent;
in vec2 atr_TexCoord;

uniform mat4 uni_Projection;
uniform mat4 uni_View;
uniform mat4 uni_Model;

out vec3 var_Position;
out vec3 var_Normal;
out vec4 var_Tangent;
out vec2 var_UV;

void main()
{
    vec4 p = uni_Model * vec4(atr_Position, 1.0);
    var_Position = p.xyz;
    var_Normal = transpose(inverse(mat3(uni_Model))) * atr_Normal;
    var_Tangent = vec4(mat3(uni_Model) * atr_Tangent.xyz, atr_Tangent.w);
    var_UV = atr_TexCoord;
    gl_Position = uni_Projection * uni_View * p;
}
