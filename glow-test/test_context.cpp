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

#include <glow/Context.h>
#include <glow/Texture.h>

#include <array>

#include <gtest/gtest.h>
#include <glm/gtc/matrix_transform.hpp>

#include "glow_gtest.h"
#include "Window.h"

const auto RESOLVER = reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress);


TEST(context, init_without_context)
{
    auto window = glow::test::Window();
    glow::init(RESOLVER);

    // Bootstrap must leave the native context's default state alone.
    for (const auto capability : {GL_BLEND, GL_DEPTH_TEST, GL_STENCIL_TEST, GL_CULL_FACE, GL_SCISSOR_TEST, GL_FRAMEBUFFER_SRGB, GL_TEXTURE_CUBE_MAP_SEAMLESS, GL_DEBUG_OUTPUT})
    {
        EXPECT_EQ(glIsEnabled(capability), GL_FALSE);
    }
    auto depth_write = GLboolean{};
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depth_write);
    EXPECT_EQ(depth_write, GL_TRUE);

    const auto pixels = std::array<glm::u8vec4, 4>{
        glm::u8vec4(255, 0, 0, 255),
        glm::u8vec4(0, 255, 0, 255),
        glm::u8vec4(0, 0, 255, 255),
        glm::u8vec4(255)
    };
    auto texture = glow::Texture({.size = {2, 2, 1}, .pixels = pixels.data()});
    EXPECT_EQ(glIsTexture(texture.get_handle()), GL_TRUE);
    auto uploaded = std::array<glm::u8vec4, 4>();
    glGetTextureImage(texture.get_handle(), 0, GL_RGBA, GL_UNSIGNED_BYTE, sizeof(uploaded), uploaded.data());
    EXPECT_EQ(uploaded, pixels);
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
}

TEST(context, destruction_releases_resources_even_when_wrappers_are_retained)
{
    auto window = glow::test::Window();
    auto shader = std::shared_ptr<glow::Shader>();
    auto mesh = std::shared_ptr<glow::VertexBuffer>();
    auto texture = std::shared_ptr<glow::Texture>();
    auto program_handle = GLint{};
    auto mesh_handle = GLint{};
    auto texture_handle = GLuint{};
    {
        auto context = glow::Context({.resolver = RESOLVER});
        using enum glow::Shader::Type;
        shader = context.compile({
            {VERTEX, "#version 460 core\nin vec3 position;\nvoid main() { gl_Position = vec4(position, 1); }\n"},
            {FRAGMENT, "#version 460 core\nout vec4 color;\nvoid main() { color = vec4(1); }\n"}
        });
        mesh = context.upload_vertex_buffer({
            .attributes = {{"position", {std::vector<glm::vec3>{{0, 0, 0}}}}},
            .indexes = {std::vector<std::uint32_t>{0}}
        });
        texture = context.upload_texture(glow::Texture::Specs{});
        shader->bind();
        mesh->bind(*shader);
        glGetIntegerv(GL_CURRENT_PROGRAM, &program_handle);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &mesh_handle);
        texture_handle = texture->get_handle();
        ASSERT_NE(program_handle, 0);
        ASSERT_NE(mesh_handle, 0);
        ASSERT_NE(texture_handle, 0u);

        // Unbind so OpenGL can delete the resources immediately.
        glUseProgram(0);
        glBindVertexArray(0);
    }

    EXPECT_EQ(glIsProgram(program_handle), GL_FALSE);
    EXPECT_EQ(glIsVertexArray(mesh_handle), GL_FALSE);
    EXPECT_EQ(glIsTexture(texture_handle), GL_FALSE);
    EXPECT_EQ(texture->get_handle(), 0u);
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
}

TEST(context, clear_screen)
{
    auto window = glow::test::Window();
    auto context = glow::Context({
        .resolver = RESOLVER
    });

    context.set_viewport({
        .size = window.get_resolution()
    });

    context.clear({
        .color = glm::vec4(1.0f, 0.0f, 1.0f, 1.0f)
    });

    window.swap();

    EXPECT_IMAGE_REF_EQ(window.screenshot());
}

const auto SIMPLE_VERTEX = R"(
    #version 430 core

    in vec3 atr_Vertex;

    uniform mat4 uni_ProjectionMatrix;
    uniform mat4 uni_ViewMatrix;
    uniform mat4 uni_ModelMatrix;

    void main()
    {
        gl_Position = uni_ProjectionMatrix * uni_ViewMatrix * uni_ModelMatrix * vec4(atr_Vertex, 1.0);
    }
)";

const auto SIMPLE_FRAGMENT = R"(
    #version 430 core

    uniform vec4 uni_Color;

    out vec4 out_FragColor;

    void main()
    {
        out_FragColor = uni_Color;
    }
)";

TEST(context, render_rectangle)
{
    auto window = glow::test::Window();
    auto context = glow::Context({
        .resolver = RESOLVER
    });

    using enum glow::Shader::Type;
    auto shader = context.compile({
        {VERTEX, SIMPLE_VERTEX},
        {FRAGMENT, SIMPLE_FRAGMENT}
    });

    auto rect = context.upload_vertex_buffer({
        .attributes = {
            {"atr_Vertex", {.values = std::vector<glm::vec3>{
                {  0.0f,   0.0f, 0.0f},
                {150.0f,   0.0f, 0.0f},
                {150.0f, 150.0f, 0.0f},
                {  0.0f, 150.0f, 0.0f}
            }}}
        },
        .indexes = {
            std::vector<glm::uvec3>{
                {0, 1, 2},
                {2, 3, 0}
            }
        }
    });

    context.set_viewport({
        .size = window.get_resolution()
    });

    context.clear({
        .color = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f),
        .depth = 1.0f
    });

    auto resolution = window.get_resolution();

    context.start_pass({
        .id       = "Test",
        .shader   = shader,
        .uniforms = {
            {"uni_ViewMatrix",       glm::translate(glm::mat4(1.0f), glm::vec3(100.0f, 100.0f, 0.0f))},
            {"uni_ProjectionMatrix", glm::ortho(0.0f, static_cast<float>(resolution.x), 0.0f, static_cast<float>(resolution.y))}
        }
    });

    context.draw({
        .mesh     = rect,
        .uniforms = {
            {"uni_ModelMatrix", glm::mat4(1.0f)},
            {"uni_Color",       glm::vec4(1.0f, 0.0f, 1.0f, 1.0f)}
        }
    });

    context.end_pass();

    window.swap();

    EXPECT_IMAGE_REF_EQ(window.screenshot());
}



const auto TEXTURE_VERTEX = R"(
    #version 430 core

    in vec3 atr_Vertex;
    in vec2 atr_TexCoord;

    uniform mat4 uni_ProjectionMatrix;
    uniform mat4 uni_ViewMatrix;
    uniform mat4 uni_ModelMatrix;

    out vec2 var_TexCoord;

    void main()
    {
        var_TexCoord = atr_TexCoord;
        gl_Position = uni_ProjectionMatrix * uni_ViewMatrix * uni_ModelMatrix * vec4(atr_Vertex, 1.0);
    }
)";

const auto TEXTURE_FRAGMENT = R"(
    #version 430 core

    in vec2 var_TexCoord;

    uniform vec4      uni_Color;
    uniform sampler2D uni_Texture;

    out vec4 out_FragColor;

    void main()
    {
        out_FragColor = texture(uni_Texture, var_TexCoord) * uni_Color;
    }
)";

TEST(context, render_texture)
{
    auto image = glow::test::Image(glow::test::get_test_input() / "AngryCat.png");

    auto window = glow::test::Window();
    auto context = glow::Context({
        .resolver = RESOLVER
    });

    using enum glow::Shader::Type;
    auto shader = context.compile({
        {VERTEX,   TEXTURE_VERTEX},
        {FRAGMENT, TEXTURE_FRAGMENT}
    });
    shader->set_sampler("uni_Texture", 3u);

    auto rect = context.upload_vertex_buffer({
        .attributes = {
            {"atr_Vertex", {.values = std::vector<glm::vec3>{
                {  0.0f,   0.0f, 0.0f},
                {250.0f,   0.0f, 0.0f},
                {250.0f, 250.0f, 0.0f},
                {  0.0f, 250.0f, 0.0f}
            }}},
            {"atr_TexCoord", {.values = std::vector<glm::vec2>{
                {0.0f, 1.0f},
                {1.0f, 1.0f},
                {1.0f, 0.0f},
                {0.0f, 0.0f}
            }}}
        },
        .indexes = {
            std::vector<glm::uvec3>{
                {0, 1, 2},
                {2, 3, 0}
            }
        }
    });

    auto texture = context.upload_texture({
        .label    = "AngryCat",
        .size     = glm::uvec3(image.get_size(), 1),
        .filter   = glow::Texture::Filter::NEAREST,
        .pixels   = image.get_data()
    });

    context.set_viewport({
        .size = window.get_resolution()
    });

    context.clear({
        .color = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f),
        .depth = 1.0f
    });

    auto resolution = window.get_resolution();

    context.start_pass({
        .id       = "Test",
        .shader   = shader,
        .uniforms = {
            {"uni_ViewMatrix",       glm::translate(glm::mat4(1.0f), glm::vec3(100.0f, 100.0f, 0.0f))},
            {"uni_ProjectionMatrix", glm::ortho(0.0f, static_cast<float>(resolution.x), 0.0f, static_cast<float>(resolution.y))}
        }
    });

    context.draw({
        .mesh     = rect,
        .uniforms = {
            {"uni_ModelMatrix", glm::mat4(1.0f)},
            {"uni_Color",       glm::vec4(1.0f, 0.0f, 1.0f, 1.0f)}
        },
        .textures = {
            {"uni_Texture", texture}
        }
    });

    context.end_pass();

    window.swap();

    EXPECT_IMAGE_REF_EQ(window.screenshot());
}

TEST(context, pass_and_draw_state)
{
    auto window  = glow::test::Window();
    auto context = glow::Context({.resolver = RESOLVER});
    auto target = context.create_frame_buffer({
        .colors = {{0, {glow::Texture::Specs{.size = {4, 4, 1}}}}},
        .depth = {glow::Texture::Specs{
            .format = glow::Texture::Format::DEPTH_COMPONENT32F,
            .size   = {4, 4, 1}
        }}
    });
    using enum glow::Shader::Type;
    auto shader = context.compile({{VERTEX, SIMPLE_VERTEX}, {FRAGMENT, SIMPLE_FRAGMENT}});
    auto triangle = context.upload_vertex_buffer({
        .attributes = {
            {"atr_Vertex", {std::vector<glm::vec3>{
                {0, 0, 0},
                {1, 0, 0},
                {0, 1, 0}
            }}}
        },
        .indexes = {std::vector<glm::uvec3>{
            {0, 1, 2}
        }}
    });

    const auto expect_state = [](const glow::Context::RenderState& state) {
        EXPECT_EQ(glIsEnabled(GL_BLEND), state.blend.enabled);
        EXPECT_EQ(glIsEnabled(GL_DEPTH_TEST), state.depth.test);
        EXPECT_EQ(glIsEnabled(GL_CULL_FACE), state.raster.cull != glow::Context::CullMode::NONE);
        EXPECT_EQ(glIsEnabled(GL_DEPTH_CLAMP), state.raster.depth_clamp);
        EXPECT_EQ(glIsEnabled(GL_POLYGON_OFFSET_FILL), state.raster.depth_bias);
        EXPECT_EQ(glIsEnabled(GL_STENCIL_TEST), state.stencil.test);
        auto depth_mask = GLboolean{};
        glGetBooleanv(GL_DEPTH_WRITEMASK, &depth_mask);
        EXPECT_EQ(depth_mask, state.depth.write);
        auto mask = std::array<GLboolean, 4>();
        glGetBooleanv(GL_COLOR_WRITEMASK, mask.data());
        for (auto channel = 0u; channel < mask.size(); ++channel)
        {
            EXPECT_EQ(mask[channel], state.color_write[channel]);
        }
        const auto expect_integer = [](GLenum name, auto expected) {
            auto value = GLint{};
            glGetIntegerv(name, &value);
            EXPECT_EQ(value, static_cast<GLint>(expected));
        };
        expect_integer(GL_DEPTH_FUNC, state.depth.compare);
        expect_integer(GL_BLEND_SRC_RGB, state.blend.src_rgb);
        expect_integer(GL_BLEND_DST_RGB, state.blend.dst_rgb);
        expect_integer(GL_BLEND_SRC_ALPHA, state.blend.src_alpha);
        expect_integer(GL_BLEND_DST_ALPHA, state.blend.dst_alpha);
        expect_integer(GL_BLEND_EQUATION_RGB, state.blend.equation_rgb);
        expect_integer(GL_BLEND_EQUATION_ALPHA, state.blend.equation_alpha);
        auto constant = glm::vec4();
        glGetFloatv(GL_BLEND_COLOR, &constant[0]);
        EXPECT_EQ(constant, state.blend.constant);
        expect_integer(GL_FRONT_FACE, state.raster.front_face);
        auto modes = std::array<GLint, 2>();
        glGetIntegerv(GL_POLYGON_MODE, modes.data());
        EXPECT_EQ(modes[0], static_cast<GLint>(state.raster.polygon_mode));
        expect_integer(GL_STENCIL_FUNC, state.stencil.front.compare);
        expect_integer(GL_STENCIL_REF, state.stencil.front.reference);
        expect_integer(GL_STENCIL_FAIL, state.stencil.front.fail);
        expect_integer(GL_STENCIL_PASS_DEPTH_FAIL, state.stencil.front.depth_fail);
        expect_integer(GL_STENCIL_PASS_DEPTH_PASS, state.stencil.front.pass);
        expect_integer(GL_STENCIL_BACK_FUNC, state.stencil.back.compare);
        expect_integer(GL_STENCIL_BACK_REF, state.stencil.back.reference);
        expect_integer(GL_STENCIL_BACK_FAIL, state.stencil.back.fail);
        expect_integer(GL_STENCIL_BACK_PASS_DEPTH_FAIL, state.stencil.back.depth_fail);
        expect_integer(GL_STENCIL_BACK_PASS_DEPTH_PASS, state.stencil.back.pass);
    };

    EXPECT_EQ(glIsEnabled(GL_TEXTURE_CUBE_MAP_SEAMLESS), GL_TRUE);

    // Clears work independently of depth testing and restore the draw-state write mask.
    for (const auto depth : {glow::Context::DepthState{.write = false}, glow::Context::DepthState{.test = false, .write = false}, glow::Context::DepthState{}})
    {
        const auto state = glow::Context::RenderState{.depth = depth};
        context.start_pass({.target = target, .shader = shader, .state = state});
        for (const auto value : {0.25f, 0.75f})
        {
            context.clear({.depth = value});
            expect_state(state);
            auto depths = std::array<float, 16>();
            glGetTextureImage(target->get_depth_texture()->get_handle(), 0, GL_DEPTH_COMPONENT, GL_FLOAT, sizeof(depths), depths.data());
            for (const auto depth : depths)
            {
                EXPECT_EQ(depth, value);
            }
        }
        context.end_pass();
    }

    const auto pass_state = glow::Context::RenderState{
        .depth = {.write = false},
        .raster = {.cull = glow::Context::CullMode::BACK}
    };
    const auto draw_state = glow::Context::RenderState{
        .depth = {.compare = glow::Context::CompareFunc::GREATER},
        .blend = {
            .enabled = false,
            .src_rgb = glow::Context::BlendFactor::CONSTANT_COLOR,
            .dst_rgb = glow::Context::BlendFactor::ONE,
            .src_alpha = glow::Context::BlendFactor::ONE,
            .dst_alpha = glow::Context::BlendFactor::ZERO,
            .equation_rgb = glow::Context::BlendEquation::REVERSE_SUBTRACT,
            .equation_alpha = glow::Context::BlendEquation::MAX,
            .constant = {0.25f, 0.5f, 0.75f, 1}
        },
        .raster = {
            .cull = glow::Context::CullMode::FRONT,
            .front_face = glow::Context::FrontFace::CLOCKWISE,
            .polygon_mode = glow::Context::PolygonMode::LINE,
            .depth_clamp = true,
            .depth_bias = true,
            .depth_bias_factor = 1,
            .depth_bias_units = 2
        },
        .stencil = {
            .test = true,
            .front = {.compare = glow::Context::CompareFunc::EQUAL, .reference = 1, .read_mask = 0x7f, .write_mask = 0x0f, .fail = glow::Context::StencilOp::ZERO, .depth_fail = glow::Context::StencilOp::INCREMENT, .pass = glow::Context::StencilOp::REPLACE},
            .back = {.compare = glow::Context::CompareFunc::NOT_EQUAL, .reference = 2, .read_mask = 0x3f, .write_mask = 0xf0, .fail = glow::Context::StencilOp::INVERT, .depth_fail = glow::Context::StencilOp::DECREMENT, .pass = glow::Context::StencilOp::KEEP}
        },
        .color_write = {true, false, true, false}
    };
    context.start_pass({
        .target = target,
        .shader = shader,
        .uniforms = {
            {"uni_ProjectionMatrix", glm::ortho(0.0f, 1.0f, 0.0f, 1.0f)},
            {"uni_ViewMatrix", glm::mat4(1)},
            {"uni_ModelMatrix", glm::mat4(1)},
            {"uni_Color", glm::vec4(1)}
        },
        .state = pass_state
    });
    expect_state(pass_state);
    context.draw({.mesh = triangle, .state = draw_state});
    expect_state(draw_state);
    context.draw({.mesh = triangle});
    expect_state(pass_state);
    context.end_pass();

    context.start_pass({.target = target, .shader = shader});
    expect_state(glow::Context::RenderState{});
    context.end_pass();
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
}

TEST(context, pass_output_state_and_clear)
{
    auto window  = glow::test::Window();
    auto context = glow::Context({.resolver = RESOLVER});
    EXPECT_EQ(glIsEnabled(GL_TEXTURE_CUBE_MAP_SEAMLESS), GL_TRUE);
    auto depth_stencil = context.upload_texture({
        .format = glow::Texture::Format::DEPTH32F_STENCIL8,
        .size   = {4, 4, 1}
    });
    auto target = context.create_frame_buffer({
        .colors = {{0, {glow::Texture::Specs{.size = {4, 4, 1}}}}},
        .depth_stencil = {depth_stencil}
    });
    using enum glow::Shader::Type;
    auto shader = context.compile({{VERTEX, SIMPLE_VERTEX}, {FRAGMENT, SIMPLE_FRAGMENT}});
    context.set_viewport({.size = window.get_resolution()});

    context.start_pass({
        .target = target,
        .shader = shader
    });
    context.clear({.color = glm::vec4(0), .depth = 0, .stencil = 0});
    context.end_pass();

    // An explicit clear ignores color/depth/stencil write masks, but obeys scissor.
    context.start_pass({
        .target = target,
        .shader = shader,
        .state = {
            .depth = {.test = false, .write = false},
            .stencil = {.front = {.write_mask = 0x0f}, .back = {.write_mask = 0xf0}},
            .color_write = {false, false, false, false}
        },
        .viewport = glow::Context::Viewport{.position = {1, 0}, .size = {2, 3}},
        .scissor = glow::Context::Viewport{.position = {1, 1}, .size = {2, 2}},
        .depth_range = {0.25, 0.75},
        .framebuffer_srgb = true
    });
    context.clear({.color = glm::vec4(1, 0, 0, 1), .depth = 0.75f, .stencil = 7});
    auto viewport = std::array<GLint, 4>();
    auto scissor  = std::array<GLint, 4>();
    auto range    = std::array<GLdouble, 2>();
    auto mask     = std::array<GLboolean, 4>();
    auto depth_mask = GLboolean{};
    auto front_mask = GLint{};
    auto back_mask  = GLint{};
    glGetIntegerv(GL_VIEWPORT, viewport.data());
    glGetIntegerv(GL_SCISSOR_BOX, scissor.data());
    glGetDoublev(GL_DEPTH_RANGE, range.data());
    glGetBooleanv(GL_COLOR_WRITEMASK, mask.data());
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depth_mask);
    glGetIntegerv(GL_STENCIL_WRITEMASK, &front_mask);
    glGetIntegerv(GL_STENCIL_BACK_WRITEMASK, &back_mask);
    EXPECT_EQ(viewport, (std::array<GLint, 4>{1, 0, 2, 3}));
    EXPECT_EQ(scissor, (std::array<GLint, 4>{1, 1, 2, 2}));
    EXPECT_EQ(range, (std::array<GLdouble, 2>{0.25, 0.75}));
    EXPECT_EQ(mask, (std::array<GLboolean, 4>{GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE}));
    EXPECT_EQ(depth_mask, GL_FALSE);
    EXPECT_EQ(front_mask, 0x0f);
    EXPECT_EQ(back_mask, 0xf0);
    EXPECT_EQ(glIsEnabled(GL_SCISSOR_TEST), GL_TRUE);
    EXPECT_EQ(glIsEnabled(GL_FRAMEBUFFER_SRGB), GL_TRUE);

    auto colors   = std::array<glm::u8vec4, 16>();
    auto depths   = std::array<float, 16>();
    auto stencils = std::array<GLubyte, 16>();
    glGetTextureImage(target->get_color_texture()->get_handle(), 0, GL_RGBA, GL_UNSIGNED_BYTE, sizeof(colors), colors.data());
    glGetTextureImage(depth_stencil->get_handle(), 0, GL_DEPTH_COMPONENT, GL_FLOAT, sizeof(depths), depths.data());
    glGetTextureImage(depth_stencil->get_handle(), 0, GL_STENCIL_INDEX, GL_UNSIGNED_BYTE, sizeof(stencils), stencils.data());
    for (auto y = 0; y < 4; ++y)
    {
        for (auto x = 0; x < 4; ++x)
        {
            const auto inside = x >= 1 && x < 3 && y >= 1 && y < 3;
            EXPECT_EQ(colors[y * 4 + x], inside ? glm::u8vec4(255, 0, 0, 255) : glm::u8vec4(0));
            EXPECT_EQ(depths[y * 4 + x], inside ? 0.75f : 0.0f);
            EXPECT_EQ(stencils[y * 4 + x], inside ? 7 : 0);
        }
    }
    context.end_pass();
    EXPECT_EQ(glIsEnabled(GL_SCISSOR_TEST), GL_FALSE);
    glGetIntegerv(GL_VIEWPORT, viewport.data());
    EXPECT_EQ(viewport, (std::array<GLint, 4>{1, 0, 2, 3}));
    EXPECT_EQ(context.get_viewport(), (glow::Context::Viewport{.position = {1, 0}, .size = {2, 3}}));

    context.start_pass({.target = target, .shader = shader});
    glGetIntegerv(GL_VIEWPORT, viewport.data());
    glGetDoublev(GL_DEPTH_RANGE, range.data());
    EXPECT_EQ(viewport, (std::array<GLint, 4>{0, 0, 4, 4}));
    EXPECT_EQ(range, (std::array<GLdouble, 2>{0, 1}));
    EXPECT_EQ(glIsEnabled(GL_FRAMEBUFFER_SRGB), GL_FALSE);
    context.end_pass();
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
}

TEST(context, render_frame_buffer)
{
    auto window = glow::test::Window();
    auto target = std::shared_ptr<glow::FrameBuffer>();
    auto frame_buffer_handle = GLuint{0};
    auto color_handle        = GLuint{0};
    auto depth_handle        = GLuint{0};

    {
        auto context = glow::Context({
            .resolver = RESOLVER
        });
        const auto resolution  = window.get_resolution();
        const auto target_size = glm::uvec2(96, 64);
        context.set_viewport({.size = resolution});

        target = context.create_frame_buffer({
            .label  = "Offscreen",
            .colors = {{0, {glow::Texture::Specs{
                .label  = "Offscreen Color",
                .format = glow::Texture::Format::RGB16F,
                .size   = glm::uvec3(target_size, 1),
                .filter = glow::Texture::Filter::NEAREST
            }}}},
            .depth = {glow::Texture::Specs{
                .label  = "Offscreen Depth",
                .format = glow::Texture::Format::DEPTH_COMPONENT24,
                .size   = glm::uvec3(target_size, 1)
            }}
        });
        auto color = target->get_color_texture();
        auto depth = target->get_depth_texture();
        frame_buffer_handle = target->get_handle();
        color_handle        = color->get_handle();
        depth_handle        = depth->get_handle();

        EXPECT_EQ(target->get_size(), target_size);
        EXPECT_EQ(glCheckNamedFramebufferStatus(frame_buffer_handle, GL_FRAMEBUFFER), GL_FRAMEBUFFER_COMPLETE);
        auto binding = GLint{0};
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &binding);
        EXPECT_EQ(binding, 0);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &binding);
        EXPECT_EQ(binding, 0);

        using enum glow::Shader::Type;
        auto offscreen_shader = context.compile({
            {VERTEX, SIMPLE_VERTEX},
            {FRAGMENT, SIMPLE_FRAGMENT}
        });
        auto screen_shader = context.compile({
            {VERTEX, TEXTURE_VERTEX},
            {FRAGMENT, TEXTURE_FRAGMENT}
        });
        auto rect = context.upload_vertex_buffer({
            .attributes = {
                {"atr_Vertex", {std::vector<glm::vec3>{
                    {0.0f, 0.0f, 0.0f},
                    {1.0f, 0.0f, 0.0f},
                    {1.0f, 1.0f, 0.0f},
                    {0.0f, 1.0f, 0.0f}
                }}},
                {"atr_TexCoord", {std::vector<glm::vec2>{
                    {0.0f, 0.0f},
                    {1.0f, 0.0f},
                    {1.0f, 1.0f},
                    {0.0f, 1.0f}
                }}}
            },
            .indexes = {std::vector<glm::uvec3>{
                {0, 1, 2},
                {2, 3, 0}
            }}
        });

        context.start_pass({
            .id       = "Offscreen",
            .target   = target,
            .shader   = offscreen_shader,
            .uniforms = {
                {"uni_ProjectionMatrix", glm::ortho(0.0f, 1.0f, 0.0f, 1.0f)},
                {"uni_ViewMatrix",       glm::mat4(1.0f)}
            }
        });
        auto viewport = std::array<GLint, 4>();
        glGetIntegerv(GL_VIEWPORT, viewport.data());
        EXPECT_EQ(viewport, (std::array<GLint, 4>{0, 0, 96, 64}));

        context.clear({
            .color = glm::vec4(0.0f, 0.0f, 1.0f, 1.0f),
            .depth = 1.0f
        });
        context.draw({
            .mesh = rect,
            .uniforms = {
                {"uni_ModelMatrix", glm::mat4(1.0f)},
                {"uni_Color",       glm::vec4(1.0f, 0.0f, 1.0f, 1.0f)}
            }
        });
        context.end_pass();

        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &binding);
        EXPECT_EQ(binding, 0);
        glGetIntegerv(GL_VIEWPORT, viewport.data());
        EXPECT_EQ(viewport, (std::array<GLint, 4>{0, 0, 96, 64}));
        EXPECT_EQ(context.get_viewport().size, target_size);

        context.clear({
            .color = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f),
            .depth = 1.0f
        });
        context.start_pass({
            .id       = "Present",
            .shader   = screen_shader,
            .uniforms = {
                {"uni_ProjectionMatrix", glm::ortho(0.0f, static_cast<float>(resolution.x),
                                                   0.0f, static_cast<float>(resolution.y))},
                {"uni_ViewMatrix",       glm::translate(glm::mat4(1.0f), glm::vec3(100.0f, 100.0f, 0.0f))}
            },
            .viewport = glow::Context::Viewport{.size = resolution}
        });
        context.draw({
            .mesh = rect,
            .uniforms = {
                {"uni_ModelMatrix", glm::scale(glm::mat4(1.0f), glm::vec3(150.0f, 150.0f, 1.0f))},
                {"uni_Color",       glm::vec4(1.0f)}
            },
            .textures = {{"uni_Texture", color}}
        });
        context.end_pass();
        window.swap();

        auto reference = glow::test::Image(glow::test::get_test_input() / "context-render_rectangle-ref.png");
        auto rendered  = window.screenshot();
        EXPECT_PRED_FORMAT3(glow::test::compare_images, reference, rendered, 0.0f);
        EXPECT_EQ(glGetError(), GL_NO_ERROR);
    }

    EXPECT_EQ(target->get_handle(), 0u);
    EXPECT_EQ(target->get_size(), glm::uvec2(0));
    EXPECT_EQ(glIsFramebuffer(frame_buffer_handle), GL_FALSE);
    EXPECT_EQ(glIsTexture(color_handle), GL_FALSE);
    EXPECT_EQ(glIsTexture(depth_handle), GL_FALSE);
    target->release();
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
}

TEST(context, mutable_pass_target_and_viewport)
{
    auto window  = glow::test::Window();
    auto context = glow::Context({.resolver = RESOLVER});
    auto target = context.create_frame_buffer({
        .colors = {{0, {
            .texture = glow::Texture::Specs{
                .type   = glow::Texture::Type::CUBE_MAP,
                .size   = {8, 8, 1},
                .filter = glow::Texture::Filter::LINEAR_MIPMAP
            },
            .layer = glow::Texture::CubeFace::XPOS
        }}}
    });
    const auto cube = target->get_color_texture();
    using enum glow::Shader::Type;
    auto shader = context.compile({{VERTEX, SIMPLE_VERTEX}, {FRAGMENT, SIMPLE_FRAGMENT}});
    auto triangle = context.upload_vertex_buffer({
        .attributes = {
            {"atr_Vertex", {std::vector<glm::vec3>{
                {-1, -1, 0},
                { 3, -1, 0},
                {-1,  3, 0}
            }}}
        },
        .indexes = {std::vector<glm::uvec3>{
            {0, 1, 2}
        }}
    });
    context.set_viewport({.position = {2, 3}, .size = {1, 1}});
    context.start_pass({
        .target = target,
        .shader = shader,
        .uniforms = {
            {"uni_ProjectionMatrix", glm::mat4(1)},
            {"uni_ViewMatrix", glm::mat4(1)},
            {"uni_ModelMatrix", glm::mat4(1)}
        },
        .state = {.depth = {.test = false, .write = false}, .blend = {.enabled = false}}
    });
    EXPECT_EQ(context.get_viewport(), (glow::Context::Viewport{.size = {8, 8}}));

    // One pass spans all mip levels and faces. Attachments do not silently resize the viewport.
    for (auto level = 0; level < cube->get_mipmap_levels(); ++level)
    {
        const auto previous = context.get_viewport();
        target->attach(0, cube, level, glow::Texture::CubeFace::XPOS);
        EXPECT_EQ(context.get_viewport(), previous);
        const auto size = 8u >> level;
        context.set_viewport({.size = {size, size}});
        for (auto face = 0; face < 6; ++face)
        {
            target->attach(0, cube, level, static_cast<glow::Texture::CubeFace>(face));
            const auto color = glm::u8vec4(32 * (face + 1), 64 * level, 255, 255);
            context.draw({.mesh = triangle, .uniforms = {{"uni_Color", glm::vec4(color) / 255.0f}}});
        }
    }
    context.end_pass();
    EXPECT_EQ(context.get_viewport(), (glow::Context::Viewport{.size = {1, 1}}));

    for (auto level = 0; level < cube->get_mipmap_levels(); ++level)
    {
        const auto count = (8 >> level) * (8 >> level);
        auto pixels = std::vector<glm::u8vec4>(6 * count);
        glGetTextureImage(cube->get_handle(), level, GL_RGBA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(pixels.size() * sizeof(glm::u8vec4)), pixels.data());
        for (auto face = 0; face < 6; ++face)
        {
            for (auto pixel = 0; pixel < count; ++pixel)
            {
                EXPECT_EQ(pixels[face * count + pixel], glm::u8vec4(32 * (face + 1), 64 * level, 255, 255));
            }
        }
    }

    // Window passes retain the active viewport unless explicitly supplied.
    context.start_pass({.shader = shader});
    EXPECT_EQ(context.get_viewport(), (glow::Context::Viewport{.size = {1, 1}}));
    auto replacement = context.create_frame_buffer({
        .colors = {{0, {glow::Texture::Specs{.size = {4, 2, 1}}}}}
    });
    context.set_target(replacement);
    EXPECT_EQ(context.get_viewport(), (glow::Context::Viewport{.size = {4, 2}}));
    auto binding = GLint{};
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &binding);
    EXPECT_EQ(static_cast<GLuint>(binding), replacement->get_handle());
    const auto region = glow::Context::Viewport{.position = {1, 0}, .size = {2, 1}};
    context.set_target(target, region);
    EXPECT_EQ(context.get_viewport(), region);
    context.set_target(nullptr);
    EXPECT_EQ(context.get_viewport(), region);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &binding);
    EXPECT_EQ(binding, 0);
    context.end_pass();

    const auto window_viewport = glow::Context::Viewport{.size = window.get_resolution()};
    context.start_pass({.shader = shader, .viewport = window_viewport});
    EXPECT_EQ(context.get_viewport(), window_viewport);
    auto viewport = std::array<GLint, 4>();
    glGetIntegerv(GL_VIEWPORT, viewport.data());
    EXPECT_EQ(viewport, (std::array<GLint, 4>{0, 0, static_cast<GLint>(window_viewport.size.x), static_cast<GLint>(window_viewport.size.y)}));
    context.end_pass();
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
}

TEST(context, render_cube_map_and_swap_attachments)
{
    auto window = glow::test::Window();
    auto cube = std::shared_ptr<glow::Texture>();
    auto cube_handle = GLuint{0};

    {
        auto context = glow::Context({.resolver = RESOLVER});
        context.set_viewport({.size = window.get_resolution()});
        auto target = context.create_frame_buffer({
            .colors = {{0, {
                .texture = glow::Texture::Specs{
                    .type   = glow::Texture::Type::CUBE_MAP,
                    .size   = {4, 4, 1},
                    .filter = glow::Texture::Filter::NEAREST
                },
                .layer = glow::Texture::CubeFace::XPOS
            }}},
            .depth = {glow::Texture::Specs{
                .format = glow::Texture::Format::DEPTH_COMPONENT24,
                .size   = {4, 4, 1}
            }}
        });
        cube = target->get_color_texture();
        cube_handle = cube->get_handle();

        using enum glow::Shader::Type;
        auto shader = context.compile({{VERTEX, SIMPLE_VERTEX}, {FRAGMENT, SIMPLE_FRAGMENT}});
        auto rect = context.upload_vertex_buffer({
            .attributes = {
                {"atr_Vertex", {std::vector<glm::vec3>{
                    {0.0f, 0.0f, 0.0f},
                    {1.0f, 0.0f, 0.0f},
                    {1.0f, 1.0f, 0.0f},
                    {0.0f, 1.0f, 0.0f}
                }}}
            },
            .indexes = {std::vector<glm::uvec3>{
                {0, 1, 2},
                {2, 3, 0}
            }}
        });
        const auto colors = std::array<glm::u8vec4, 6>{
            glm::u8vec4(255, 0, 0, 255), glm::u8vec4(0, 255, 0, 255),
            glm::u8vec4(0, 0, 255, 255), glm::u8vec4(255, 255, 0, 255),
            glm::u8vec4(0, 255, 255, 255), glm::u8vec4(255, 0, 255, 255)
        };

        for (int face = 0; face < 6; ++face)
        {
            target->attach(0, cube, 0, static_cast<glow::Texture::CubeFace>(face));
            EXPECT_EQ(glCheckNamedFramebufferStatus(target->get_handle(), GL_FRAMEBUFFER), GL_FRAMEBUFFER_COMPLETE);
            auto binding = GLint{0};
            glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &binding);
            EXPECT_EQ(binding, 0);

            context.start_pass({
                .target = target,
                .shader = shader,
                .uniforms = {
                    {"uni_ProjectionMatrix", glm::ortho(0.0f, 1.0f, 0.0f, 1.0f)},
                    {"uni_ViewMatrix",       glm::mat4(1.0f)},
                    {"uni_ModelMatrix",      glm::mat4(1.0f)}
                }
            });
            context.clear({.color = glm::vec4(0.0f), .depth = 1.0f});
            context.draw({
                .mesh = rect,
                .uniforms = {{"uni_Color", glm::vec4(colors[face]) / 255.0f}}
            });
            context.end_pass();
        }

        auto pixels = std::array<glm::u8vec4, 6 * 4 * 4>();
        glGetTextureImage(cube_handle, 0, GL_RGBA, GL_UNSIGNED_BYTE, sizeof(pixels), pixels.data());
        for (std::size_t face = 0; face < colors.size(); ++face)
        {
            for (std::size_t pixel = 0; pixel < 16; ++pixel)
            {
                EXPECT_EQ(pixels[face * 16 + pixel], colors[face]);
            }
        }

        auto replacement = context.upload_texture({
            .size = {8, 8, 1}, .filter = glow::Texture::Filter::LINEAR_MIPMAP
        });
        target->attach(0, replacement, 1);
        EXPECT_EQ(target->get_color_texture(), replacement);
        EXPECT_EQ(target->get_size(), glm::uvec2(4, 4));
        EXPECT_EQ(glIsTexture(cube_handle), GL_TRUE);

        auto depth = context.upload_texture({
            .format = glow::Texture::Format::DEPTH_COMPONENT24, .size = {8, 8, 1}
        });
        target->attach_depth(depth);
        target->attach(0, replacement);
        EXPECT_EQ(target->get_size(), glm::uvec2(8, 8));
        context.start_pass({.target = target, .shader = shader});
        auto viewport = std::array<GLint, 4>();
        glGetIntegerv(GL_VIEWPORT, viewport.data());
        EXPECT_EQ(viewport, (std::array<GLint, 4>{0, 0, 8, 8}));
        context.end_pass();

        target->attach(2, replacement);
        target->attach(0, nullptr);
        EXPECT_EQ(target->get_color_texture(), nullptr);
        EXPECT_EQ(target->get_color_texture(2), replacement);
        target->bind();
        auto buffer = GLint{0};
        glGetIntegerv(GL_DRAW_BUFFER0, &buffer);
        EXPECT_EQ(buffer, GL_NONE);
        glGetIntegerv(GL_DRAW_BUFFER2, &buffer);
        EXPECT_EQ(buffer, GL_COLOR_ATTACHMENT2);
        glGetIntegerv(GL_READ_BUFFER, &buffer);
        EXPECT_EQ(buffer, GL_COLOR_ATTACHMENT2);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        target->attach(2, nullptr);
        EXPECT_EQ(glCheckNamedFramebufferStatus(target->get_handle(), GL_FRAMEBUFFER), GL_FRAMEBUFFER_COMPLETE);
        EXPECT_EQ(target->get_depth_texture(), depth);
        EXPECT_EQ(glGetError(), GL_NO_ERROR);
    }

    // The automatically created cube is still tracked after replacement and
    // after its framebuffer has been destroyed.
    EXPECT_EQ(cube->get_handle(), 0u);
    EXPECT_EQ(glIsTexture(cube_handle), GL_FALSE);
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
}
