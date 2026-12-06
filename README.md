# OpenGL Object Wrapper

The OpenGL Object Wrapper implements RAII style resource management for OpenGL
resources.

## Implemented Wrappers

Glow provides wrappers for the following OpenGL objects:

* [Texture](glow/Texture.h)
* [Shader](glow/Shader.h)
* [Vertex Buffer](glow/VertexBuffer.h)
* [Frame Buffer](glow/FrameBuffer.h)

## Rendering

The [Context](glow/Context.h) class groups rendering into passes with a common
target, shader, and default render state. Use `start_pass()`, `draw()`, and
`end_pass()` to render a pass, and `clear()` for explicit buffer clears.

Create and make a native OpenGL 4.6 context current before constructing a Glow
`Context`, and provide its function resolver in `Context::Specs::resolver`.
Glow does not create windows or native contexts. Keep the native context current
while creating, using, or releasing Glow resources, including during destruction.
See [the common OpenGL requirements](glow/opengl.h) for direct wrapper usage.

Resources created through `Context` are released when it is destroyed, even if
shared pointers to their wrappers remain.

See [the rendering tests](glow-test/test_context.cpp) for small API examples.
The original [AngryCat](glow-test/input/AngryCat.png) is Glow's primary texture
test image and an intentional part of the project's identity. Small scene
references are maintained with [generate_references.py](glow-test/generate_references.py).

## Dependencies

Glow requires C++23 and [OpenGL Mathematics][glm], and includes a GLAD loader.
The tests also use SDL3, GoogleTest, and FreeImage.

## Building

The primary development of glow is done with [Visual Studio 2022][vs]. 
Dependencies are pulled with [vcpkg], folow the [Get started with vcpkg] guide
to setup your build environment.

CMake is available, but mostly serves are vcpkg integration.

## Using wrappers without Context

Create and make a native OpenGL context current, then load entry points once
before using the wrappers directly:

```cpp
glow::init(resolver);
auto texture = glow::Texture({.size = {256, 256, 1}});
```

`glow::init()` is declared in `glow/Context.h`, but does not construct a Context
or change OpenGL state. `Context` calls it automatically and then configures
its own managed state. Native context creation and lifetime remain the caller's
responsibility; wrappers must be destroyed while a compatible context is current.

## Diagnostics

Register one library-wide callback through `glow/trace.h`:

```cpp
glow::set_trace_func([](GLenum source, GLenum type, GLuint id, GLenum severity, std::string_view message) {
    std::cerr << message << '\n';
});
```

Shader compile/link logs use this sink even without Context. Context installs
an OpenGL debug callback forwarding driver messages to the same sink; there is
no per-context trace callback. Registration can change at runtime and returns
the previous callback. An empty callback discards diagnostics. Callbacks run
outside the registration lock, may run on driver threads, and must synchronize
their own mutable state. Callback exceptions are suppressed. `glow::init()`
still only loads entry points and does not enable debug output.

## Render state

`Context::Pass::state` supplies draw defaults, grouped into `depth`, `blend`,
`raster`, and `stencil` settings, plus an RGBA `color_write` mask. A draw can
supply a complete `state` override; the next draw without an override returns
to the pass defaults. Use Context rather than raw OpenGL calls to change managed
state and bindings.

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

[glm]: https://glm.g-truc.net
[vcpkg]: https://github.com/microsoft/vcpkg
[vs]: https://visualstudio.microsoft.com/vs/
[Get started with vcpkg]: https://vcpkg.io/en/getting-started.html
