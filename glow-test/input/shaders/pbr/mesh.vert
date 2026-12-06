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
