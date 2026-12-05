// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
vec3 displayColor(vec3 c, float e)
{
    vec3 x = max(c * e, vec3(0.0));
    vec3 y = (x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14);
    return pow(clamp(y, 0.0, 1.0), vec3(1.0 / 2.2));
}
