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
#include <iostream>

#include <gtest/gtest.h>
#include <glm/gtc/matrix_transform.hpp>

#include "glow_gtest.h"
#include "Window.h"

const auto RESOLVER = reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress);
const auto TRACE    = [] (GLenum source, GLenum type, GLuint id, GLenum severity, const std::string_view message) {
    if (severity != GL_DEBUG_SEVERITY_NOTIFICATION)
    {
        std::cerr << message << std::endl;
    }
};


TEST(context, clear_screen)
{
    auto window = glow::test::Window();
    auto context = glow::Context({
        .resolver = RESOLVER,
        .trace    = TRACE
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
        .resolver = RESOLVER,
        .trace    = TRACE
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
        .resolver = RESOLVER,
        .trace    = TRACE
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

TEST(context, render_frame_buffer)
{
    auto window = glow::test::Window();
    auto target = std::shared_ptr<glow::FrameBuffer>();
    auto frame_buffer_handle = GLuint{0};
    auto color_handle        = GLuint{0};
    auto depth_handle        = GLuint{0};

    {
        auto context = glow::Context({
            .resolver = RESOLVER,
            .trace    = TRACE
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
        const auto window_viewport = std::array<GLint, 4>{
            0, 0, static_cast<GLint>(resolution.x), static_cast<GLint>(resolution.y)
        };
        EXPECT_EQ(viewport, window_viewport);
        EXPECT_EQ(context.get_viewport().size, resolution);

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
            }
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

TEST(context, render_cube_map_and_swap_attachments)
{
    auto window = glow::test::Window();
    auto cube = std::shared_ptr<glow::Texture>();
    auto cube_handle = GLuint{0};

    {
        auto context = glow::Context({.resolver = RESOLVER, .trace = TRACE});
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
