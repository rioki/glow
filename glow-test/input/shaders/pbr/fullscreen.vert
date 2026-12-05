// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#version 460 core

in vec2 atr_Position;
out vec2 var_UV;

void main()
{
    var_UV = atr_Position * 0.5 + 0.5;
    gl_Position = vec4(atr_Position, 0.0, 1.0);
}
