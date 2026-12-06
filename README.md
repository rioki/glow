# OpenGL Object Wrapper

The OpenGL Object Wrapper implements RAII style resource management for OpenGL
resources.

## Implemented Wrappers

Glow provides wrappers for the following OpenGL objects:

* [Texture](glow/Texture.h)
* [Shader](glow/Shader.h)
* [Vertex Buffer](glow/VertexBuffer.h)
* [Frame Buffer](glow/FrameBuffer.h)

## Rendering Infrastucture

Glow provides the [Pipeline](glow/Pipeline.h) class that implements
a multi stage rendering algorithm. Specify the render passes with add_pass,
add geometry, lights and set the camera matrices and execute.

To facilitate state the [Parameters](glow/Parameters.h) provide the means
to associate uniform variables to values without a specific shader.

## Dependencies

The glow library is built on top of C++17 and builds on top of 
[The OpenGL Extention Wrangler Library][glew] and [OpenGL Mathematics][glm].

## Building

The primary development of glow is done with [Visual Studio 2022][vs]. 
Dependencies are pulled with [vcpkg], folow the [Get started with vcpkg] guide
to setup your build environment.

CMake is available, but mostly serves are vcpkg integration.

## Render state

`Context::Pass::state` supplies draw defaults, grouped into `depth`, `blend`,
`raster`, and `stencil` settings, plus an RGBA `color_write` mask. A draw can
supply a complete `state` override; the next draw without an override returns
to the pass defaults. Context caches the applied state, so callers should not
modify managed state through raw OpenGL calls.

```cpp
context.start_pass({
    .target = target,
    .shader = shader,
    .state = {
        .depth = {.test = true, .compare = Context::CompareFunc::GREATER, .write = true},
        .blend = {.enabled = false},
        .raster = {.cull = Context::CullMode::BACK}
    }
});
context.clear({.depth = 0.0f});
```

Passes also control optional viewport/scissor rectangles, depth range and
framebuffer sRGB conversion. Explicit clears respect scissor,
but temporarily bypass color, depth and stencil write masks. Blend settings
and color-write masks currently apply to all color attachments. Seamless
cubemap filtering is always enabled by Context.

An omitted pass viewport covers the entire offscreen target at pass start.
For the window framebuffer, omitting it retains the active viewport; supply
the drawable size explicitly when presenting. `set_viewport()` changes the
active viewport, and `get_viewport()` reports it. There is no viewport restore
at pass end. Within a pass, attachments can change and `set_target()` can bind
another destination. Changing attachments leaves the viewport alone;
`set_target()` uses the new target's full size unless given an explicit viewport.
This allows one pass to draw all cubemap faces and mip levels with an explicit
viewport change per mip level.

## PBR rendering test

Tests use FreeImage for image loading and saving (including linear floating-point
EXR); SDL is used for windows and surfaces only. The vcpkg manifest pins FreeImage
to its last available port version.

Run the garden material test with an OpenGL 4.6 display/context available:

```sh
cmake --build build/debug -j 4
build/debug/glow-test --gtest_filter=pbr.garden_materials
```

It converts `glow-test/input/chinese_garden_1k.exr` into a cubemap, precomputes
diffuse irradiance, GGX reflection mips and a split-sum BRDF LUT, then renders a
10×10 leaf-covered plane and a lacquered cherry-wood sphere. Albedo maps are sRGB;
normal and surface maps are linear. Lighting stays 32-bit float until tone mapping.
The ground uses approximate sphere contact occlusion, not a directional shadow.
An EXR loading failure stops the test without fallback lighting.

Output images are `glow-test/output/pbr-garden_materials.png` and
`glow-test/output/pbr-garden-cubemap.png`. The scene is compared against
`glow-test/input/pbr-garden_materials-ref.png`.

The test, geometry helpers, lighting precomputation and scene rendering all live
in `glow-test/test_pbr.cpp`. Shader inputs (including local GLSL includes) live
in `glow-test/input/shaders/pbr/`.

## License

The glow libary is provided under the MIT license, see [LICENSE.txt](LICENSE.txt)
for details.

[glew]: http://glew.sourceforge.net/
[glm]: https://glm.g-truc.net
[vcpkg]: https://github.com/microsoft/vcpkg
[vs]: https://visualstudio.microsoft.com/vs/
[Get started with vcpkg]: https://vcpkg.io/en/getting-started.html
