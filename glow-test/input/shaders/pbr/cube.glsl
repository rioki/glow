// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
// OpenGL face order and orientation: +X, -X, +Y, -Y, +Z, -Z.
vec3 cubeDirection(vec2 uv, int face)
{
    vec2 p = uv * 2.0 - 1.0;
    switch (face)
    {
    case 0:
        return normalize(vec3(1.0, -p.y, -p.x));
    case 1:
        return normalize(vec3(-1.0, -p.y, p.x));
    case 2:
        return normalize(vec3(p.x, 1.0, p.y));
    case 3:
        return normalize(vec3(p.x, -1.0, -p.y));
    case 4:
        return normalize(vec3(p.x, -p.y, 1.0));
    default:
        return normalize(vec3(-p.x, -p.y, -1.0));
    }
}
