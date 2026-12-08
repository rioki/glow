# Glow - OpenGL Object Wrapper

Glow is a lightweight C++ library that simplifies working with modern OpenGL.

It provides RAII resource management, type-safe interfaces and a simple
rendering API without imposing a particular application architecture.
Glow takes care of the OpenGL plumbing while leaving you in control of
the rendering process.

Glow is not a rendering engine. It does not manage windows, scenes,
materials or assets, and does not impose a shader architecture.

![PBR rendering example](glow-test/input/pbr-garden_materials-ref.png)

## Features

- RAII management of OpenGL resources
- GLSL shader compilation with support for file includes
- Named, strongly typed shader uniforms and vertex attributes
- Indexed geometry with flexible vertex formats
- Textures, texture arrays, cubemaps and mipmaps
- Framebuffers and render-to-texture
- Render passes with configurable render state
- Automatic texture unit assignment
- Centralized OpenGL and shader diagnostics
- Direct access to OpenGL when needed

Glow targets OpenGL 4.6 and C++23.

## Getting Started

## Getting Started

Glow operates on an existing OpenGL context. It is independent of the
windowing library and platform used to create that context.

Once the native context is current, create a Glow context with the
appropriate OpenGL function resolver.

```cpp
#include <glow/Context.h>

auto context = glow::Context({
    .resolver = reinterpret_cast<glow::FunctionResolver>(SDL_GL_GetProcAddress)
});
```

Glow initializes its own OpenGL function loader. This does not guarantee
initialization of the application's loader. Applications may mix Glow with
direct OpenGL calls on the same native context, but must initialize their
own loader for those calls. That loader may be independent of Glow's;
initializing it alone does not initialize Glow's loader.

Common OpenGL function resolvers include:

| Windowing Library | Function Resolver |
| --- | --- |
| SDL2 / SDL3 | `SDL_GL_GetProcAddress` |
| GLFW | `glfwGetProcAddress` |
| EGL | `eglGetProcAddress` |
| GLX (Linux/X11) | `glXGetProcAddressARB` |
| WGL (Windows) | Custom resolver using `wglGetProcAddress` and `GetProcAddress` |

Applications using native platform APIs or custom OpenGL loaders can
supply their own resolver compatible with `glow::FunctionResolver`
(`void* (*)(const char*)`).

On Windows, a native WGL resolver must also resolve core OpenGL functions
exported by `opengl32.dll`, as `wglGetProcAddress` alone is insufficient.

The native OpenGL context must outlive the Glow context.

### Compiling a Shader

Shaders are written in standard GLSL. Each shader stage is supplied
independently.

```cpp
using enum glow::Shader::Type;

auto shader = context.compile({
    {VERTEX, R"(
        #version 460 core

        in vec2 position;

        void main()
        {
            gl_Position = vec4(position, 0, 1);
        }
    )"},
    {FRAGMENT, R"(
        #version 460 core

        uniform vec4 color;
        out vec4 output_color;

        void main()
        {
            output_color = color;
        }
    )"}
});
```

Shader source can also be loaded from files using `glow::load_glsl()`,
which supports GLSL file includes.

### Uploading Geometry

Vertex attributes are identified by their GLSL names. Glow supports
scalar, vector and matrix attributes with floating-point and integer
storage formats.

```cpp
auto triangle = context.upload_vertex_buffer({
    .attributes = {
        {"position", {std::vector<glm::vec2>{
            {-0.5f, -0.5f},
            { 0.5f, -0.5f},
            { 0.0f,  0.5f}
        }}}
    },
    .indexes = {
        std::vector<glm::uvec3>{{0, 1, 2}}
    }
});
```

There are no predefined vertex attributes. Geometry can contain any
combination of attributes required by the vertex shader.

Primitive topology can be inferred from the index type or specified
explicitly.

### Rendering

Rendering is organized into passes. A pass defines the rendering
destination, shader and default render state. Individual draw calls
provide geometry, uniforms and textures.

```cpp
context.start_pass({
    .shader = shader,
    .viewport = glow::Context::Viewport{
        .size = {800, 600}
    }
});

context.clear({
    .color = glm::vec4(0.1f, 0.1f, 0.1f, 1),
    .depth = 1.0f
});

context.draw({
    .mesh = triangle,
    .uniforms = {
        {"color", glm::vec4(1, 0.5f, 0, 1)}
    }
});

context.end_pass();
```

Uniforms and textures are identified by their shader names. Glow handles
uniform locations, texture units and vertex attribute bindings.

### Textures

Textures are created by specifying their dimensions, format, sampling
parameters and optional initial pixel data.

```cpp
auto texture = context.upload_texture({
    .size = {width, height, 1},
    .filter = glow::Texture::Filter::LINEAR_MIPMAP,
    .pixels = pixels
});
```

Textures can be supplied directly to a draw call using the corresponding
sampler uniform name.

```cpp
context.draw({
    .mesh = mesh,
    .textures = {
        {"albedo", texture}
    }
});
```

Glow does not impose an image loading library. Pixel data can come from
an image loader, procedural generation or any other source.

### Render to Texture

Framebuffers can be constructed from existing textures or texture
specifications.

```cpp
auto target = context.create_frame_buffer({
    .colors = {
        {0, {glow::Texture::Specs{
            .size = {1024, 1024, 1}
        }}}
    },
    .depth = {glow::Texture::Specs{
        .format = glow::Texture::Format::DEPTH_COMPONENT32F,
        .size = {1024, 1024, 1}
    }}
});

context.start_pass({
    .target = target,
    .shader = shader
});

context.clear({
    .color = glm::vec4(0, 0, 0, 1),
    .depth = 1.0f
});

context.draw({.mesh = mesh});

context.end_pass();
```

The resulting color texture can be used in subsequent rendering passes.

```cpp
auto color = target->get_color_texture();
```

### Render State

Depth testing, blending, rasterization, stencil testing and color write
masks can be configured declaratively.

```cpp
context.start_pass({
    .shader = shader,
    .depth = {
        .test = true,
        .write = true
    },
    .blend = {
        .enabled = false
    },
    .raster = {
        .cull = glow::Context::CullMode::BACK
    }
});
```

Individual draw calls can override any state group independently. Each supplied
group replaces that pass default for one draw; omitted groups inherit from the
pass, not the preceding draw. Fields omitted within a supplied group use that
group's normal defaults.

```cpp
context.draw({
    .mesh = mesh,
    .depth = glow::Context::DepthState{.write = false}
});
```

## OpenGL Object Wrappers

Glow's resource wrappers can also be used independently of the rendering
API.

| Class | Purpose |
| --- | --- |
| [Shader](glow/Shader.h) | GLSL shader programs and uniforms |
| [VertexBuffer](glow/VertexBuffer.h) | Vertex attributes and indexed geometry |
| [Texture](glow/Texture.h) | Texture storage, sampling and image binding |
| [FrameBuffer](glow/FrameBuffer.h) | Rendering to textures |
| [Context](glow/Context.h) | Resource management and pass-based rendering |

When using the wrappers independently, initialize Glow with the OpenGL
function resolver.

```cpp
glow::init(resolver);

auto texture = glow::Texture({
    .size = {256, 256, 1}
});
```

Resources created through a `Context` are released when the context is
destroyed. Standalone wrappers manage their own resource lifetime.

The native OpenGL context must remain valid and current while Glow
resources are being used or destroyed.

## Diagnostics

Glow provides a common callback for OpenGL diagnostics and shader
compiler messages.

```cpp
glow::set_trace_func([](unsigned int source,
                        unsigned int type,
                        unsigned int id,
                        unsigned int severity,
                        std::string_view message) {
    std::cerr << message << '\n';
});
```

This allows Glow's diagnostics to be integrated into an application's
existing logging infrastructure.

## Examples

The rendering tests double as working examples of the library.

- [Rendering and render state](glow-test/test_context.cpp)
- [Textures](glow-test/test_texture.cpp)
- [Shader loading](glow-test/test_shader.cpp)
- [Physically based rendering](glow-test/test_pbr.cpp)

The PBR example demonstrates environment mapping, image-based lighting,
irradiance maps, prefiltered environment maps, BRDF integration and
material rendering using Glow's general-purpose API.

Glow does not provide a built-in PBR renderer. The example demonstrates
how more advanced rendering techniques can be implemented with the
library.

## Building

Glow uses CMake and [vcpkg][vcpkg] for dependency management.

### Requirements

- A C++23 compiler
- CMake 4.2 or newer
- OpenGL 4.6
- [GLM][glm]

The test suite additionally uses SDL3, GoogleTest and FreeImage.
The OpenGL function loader is provided by vcpkg's `glad[gl-api-46]` package.

### Build from Source

```sh
git clone https://github.com/rioki/glow.git
cd glow

cmake -S . -B build \
    -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"

cmake --build build
```

Tests are built by default. To build only the library, configure with
`-DBUILD_TESTING=OFF`.

Glow builds as a shared library by default. To build a static library,
configure with `-DBUILD_SHARED_LIBS=OFF`. The `glow::glow` target automatically
propagates the required `GLOW_STATIC` definition to consumers of a static build.
When linking a static build without CMake, define `GLOW_STATIC` yourself.

Run the tests with:

```sh
ctest --test-dir build --output-on-failure
```

The rendering tests require a working OpenGL 4.6 environment.

### CMake Integration

Glow provides the CMake target `glow::glow`.

```cmake
find_package(glow CONFIG REQUIRED)
target_link_libraries(my_application PRIVATE glow::glow)
```

Glow can also be incorporated directly into a CMake project using
`add_subdirectory()`.

## License

Glow is distributed under the MIT license.
See [LICENSE.txt](LICENSE.txt) for details.

[glm]: https://glm.g-truc.net
[vcpkg]: https://github.com/microsoft/vcpkg
