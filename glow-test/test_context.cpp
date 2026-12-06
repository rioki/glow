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

#include <glm/gtc/matrix_transform.hpp>

#include "glow_gtest.h"
#include "Window.h"

namespace
{
    const auto RESOLVER = reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress);

    const auto QUAD_VERTEX = R"(
        #version 460 core
        in vec2 position;
        uniform mat4 projection;
        uniform vec4 rect = vec4(0, 0, 1, 1);
        uniform float depth = 0;
        out vec2 uv;
        void main()
        {
            uv = position;
            gl_Position = projection * vec4(rect.xy + position * rect.zw, depth, 1);
        }
    )";

    const auto SOLID_FRAGMENT = R"(
        #version 460 core
        uniform vec4 color;
        out vec4 output_color;
        void main() { output_color = color; }
    )";

    const auto TEXTURE_FRAGMENT = R"(
        #version 460 core
        in vec2 uv;
        uniform sampler2D source;
        uniform bool flip_y = false;
        out vec4 output_color;
        void main()
        {
            vec2 sample_uv = vec2(uv.x, flip_y ? 1 - uv.y : uv.y);
            output_color = texture(source, sample_uv);
        }
    )";

    // A unit square; each draw supplies its rectangle in framebuffer pixels.
    std::shared_ptr<glow::VertexBuffer> upload_quad(glow::Context& context)
    {
        return context.upload_vertex_buffer({
            .attributes = {{"position", {std::vector<glm::vec2>{
                {0, 0}, {1, 0}, {1, 1}, {0, 1}
            }}}},
            .indexes = {std::vector<glm::uvec3>{{0, 1, 2}, {2, 3, 0}}}
        });
    }
}

TEST(context, vertex_colors)
{
    auto window = glow::test::Window({128, 96});
    auto context = glow::Context({.resolver = RESOLVER});
    using enum glow::Shader::Type;
    auto shader = context.compile({
        {VERTEX, R"(
            #version 460 core
            in vec2 position;
            in vec4 color;
            uniform mat4 projection;
            out vec4 vertex_color;
            void main()
            {
                vertex_color = color;
                gl_Position = projection * vec4(position, 0, 1);
            }
        )"},
        {FRAGMENT, R"(
            #version 460 core
            in vec4 vertex_color;
            out vec4 output_color;
            void main() { output_color = vertex_color; }
        )"}
    });
    auto panels = context.upload_vertex_buffer({
        .attributes = {
            {"position", {std::vector<glm::vec2>{
                {16, 16}, {56, 16}, {56, 80}, {16, 80},
                {72, 16}, {112, 16}, {112, 80}, {72, 80}
            }}},
            {"color", {
                .values = std::vector<glm::u8vec4>{
                    {255, 64, 0, 255}, {255, 64, 0, 255}, {255, 64, 0, 255}, {255, 64, 0, 255},
                    {0, 128, 255, 255}, {0, 128, 255, 255}, {0, 128, 255, 255}, {0, 128, 255, 255}
                },
                .conversion = glow::VertexBuffer::Conversion::NORMALIZED
            }}
        },
        .indexes = {glow::VertexBuffer::ExplicitIndexData{
            .type = glow::VertexBuffer::FaceType::TRIANGLES,
            .values = std::vector<std::uint16_t>{0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4}
        }}
    });
    shader->set_uniform("projection", glm::ortho(0.0f, 128.0f, 0.0f, 96.0f));

    context.start_pass({
        .shader = shader,
        .viewport = glow::Context::Viewport{.size = window.get_resolution()}
    });
    context.clear({.color = glm::vec4(0, 0, 0, 1), .depth = 1});
    context.draw({.mesh = panels});
    context.end_pass();
    window.swap();

    EXPECT_IMAGE_REF_EQ(window.screenshot());
}

TEST(context, draw_state_override)
{
    auto window = glow::test::Window({128, 96});
    auto context = glow::Context({.resolver = RESOLVER});
    using enum glow::Shader::Type;
    auto shader = context.compile({{VERTEX, QUAD_VERTEX}, {FRAGMENT, SOLID_FRAGMENT}});
    auto quad = upload_quad(context);

    context.start_pass({
        .shader = shader,
        .uniforms = {
            {"projection", glm::ortho(0.0f, 128.0f, 0.0f, 96.0f)},
            {"color", glm::vec4(1, 0, 0, 1)}
        },
        .state = {
            .depth = {.test = false, .write = false},
            .blend = {
                .src_rgb = glow::Context::BlendFactor::ONE,
                .dst_rgb = glow::Context::BlendFactor::ONE,
                .src_alpha = glow::Context::BlendFactor::ONE,
                .dst_alpha = glow::Context::BlendFactor::ZERO
            }
        },
        .viewport = glow::Context::Viewport{.size = window.get_resolution()}
    });
    context.clear({.color = glm::vec4(0, 0, 1, 1)});
    context.draw({.mesh = quad, .uniforms = {{"rect", glm::vec4(8, 16, 32, 64)}}});
    // Only the middle panel is opaque; the next draw returns to pass blending.
    context.draw({
        .mesh = quad,
        .uniforms = {{"rect", glm::vec4(48, 16, 32, 64)}},
        .state = glow::Context::RenderState{
            .depth = {.test = false, .write = false},
            .blend = {.enabled = false}
        }
    });
    context.draw({.mesh = quad, .uniforms = {{"rect", glm::vec4(88, 16, 32, 64)}}});
    context.end_pass();
    window.swap();

    EXPECT_IMAGE_REF_EQ(window.screenshot());
}

TEST(context, render_to_texture)
{
    auto image = glow::test::Image(glow::test::get_test_input() / "AngryCat.png");
    auto window = glow::test::Window({256, 192});
    auto context = glow::Context({.resolver = RESOLVER});
    using enum glow::Shader::Type;
    auto textured = context.compile({{VERTEX, QUAD_VERTEX}, {FRAGMENT, TEXTURE_FRAGMENT}});
    auto quad = upload_quad(context);
    auto angry_cat = context.upload_texture({
        .label = "AngryCat",
        .size = {image.get_size(), 1},
        .filter = glow::Texture::Filter::NEAREST,
        .pixels = image.get_data()
    });
    const auto red = glm::u8vec4(255, 0, 0, 255);
    auto backdrop = context.upload_texture({.pixels = &red});
    auto target = context.create_frame_buffer({
        .colors = {{0, {glow::Texture::Specs{.size = {128, 96, 1}, .filter = glow::Texture::Filter::NEAREST}}}},
        .depth = {glow::Texture::Specs{.format = glow::Texture::Format::DEPTH_COMPONENT32F, .size = {128, 96, 1}}}
    });

    context.start_pass({
        .target = target,
        .shader = textured,
        .uniforms = {
            {"projection", glm::ortho(0.0f, 128.0f, 0.0f, 96.0f)},
            // Image rows run top-down; framebuffer texture coordinates do not.
            {"flip_y", true}
        }
    });
    context.clear({.color = glm::vec4(0, 0, 0, 1), .depth = 1});
    // Draw AngryCat first. Depth testing keeps the red backdrop behind it.
    context.draw({
        .mesh = quad,
        .uniforms = {{"rect", glm::vec4(16, 16, 64, 64)}, {"depth", 0.5f}},
        .textures = {{"source", angry_cat}}
    });
    context.draw({
        .mesh = quad,
        .uniforms = {{"rect", glm::vec4(48, 32, 64, 48)}, {"depth", -0.5f}},
        .textures = {{"source", backdrop}}
    });
    context.end_pass();

    context.start_pass({
        .shader = textured,
        .uniforms = {
            {"projection", glm::ortho(0.0f, 256.0f, 0.0f, 192.0f)},
            {"rect", glm::vec4(0, 0, 256, 192)}, {"flip_y", false}
        },
        .state = {.depth = {.test = false, .write = false}},
        .viewport = glow::Context::Viewport{.size = window.get_resolution()}
    });
    context.draw({.mesh = quad, .textures = {{"source", target->get_color_texture()}}});
    context.end_pass();
    window.swap();

    EXPECT_IMAGE_REF_EQ(window.screenshot());
}

TEST(context, masked_clear)
{
    auto window = glow::test::Window({128, 96});
    auto context = glow::Context({.resolver = RESOLVER});
    using enum glow::Shader::Type;
    auto solid = context.compile({{VERTEX, QUAD_VERTEX}, {FRAGMENT, SOLID_FRAGMENT}});
    auto textured = context.compile({{VERTEX, QUAD_VERTEX}, {FRAGMENT, TEXTURE_FRAGMENT}});
    auto quad = upload_quad(context);
    auto target = context.create_frame_buffer({
        .colors = {{0, {glow::Texture::Specs{.size = {128, 96, 1}, .filter = glow::Texture::Filter::NEAREST}}}},
        .depth_stencil = {glow::Texture::Specs{
            .format = glow::Texture::Format::DEPTH32F_STENCIL8, .size = {128, 96, 1}
        }}
    });
    context.start_pass({.target = target, .shader = solid});
    context.clear({.color = glm::vec4(0, 0, 1, 1), .depth = 0, .stencil = 0});
    context.end_pass();

    context.start_pass({
        .target = target,
        .shader = solid,
        .uniforms = {
            {"projection", glm::ortho(0.0f, 128.0f, 0.0f, 96.0f)},
            {"rect", glm::vec4(0, 0, 128, 96)}, {"color", glm::vec4(1)}
        },
        .state = {
            .depth = {.test = false, .write = false},
            .stencil = {.front = {.write_mask = 0}, .back = {.write_mask = 0}},
            .color_write = {false, false, false, false}
        },
        .scissor = glow::Context::Viewport{.position = {32, 16}, .size = {64, 64}}
    });
    // Clear bypasses write masks, but not scissor. Drawing still obeys the masks.
    context.clear({.color = glm::vec4(1, 0, 0, 1), .depth = 1, .stencil = 7});
    context.draw({.mesh = quad});
    context.end_pass();

    context.start_pass({
        .target = target,
        .shader = solid,
        .uniforms = {
            {"projection", glm::ortho(0.0f, 128.0f, 0.0f, 96.0f)},
            {"rect", glm::vec4(0, 48, 128, 48)}, {"color", glm::vec4(0, 1, 0, 1)}
        },
        .state = {.stencil = {
            .test = true,
            .front = {.compare = glow::Context::CompareFunc::EQUAL, .reference = 7},
            .back = {.compare = glow::Context::CompareFunc::EQUAL, .reference = 7}
        }}
    });
    // Only the cleared region accepts this draw through both depth and stencil.
    context.draw({.mesh = quad});
    context.end_pass();

    context.start_pass({
        .shader = textured,
        .uniforms = {
            {"projection", glm::ortho(0.0f, 128.0f, 0.0f, 96.0f)},
            {"rect", glm::vec4(0, 0, 128, 96)}
        },
        .state = {.depth = {.test = false, .write = false}},
        .viewport = glow::Context::Viewport{.size = window.get_resolution()}
    });
    context.draw({.mesh = quad, .textures = {{"source", target->get_color_texture()}}});
    context.end_pass();
    window.swap();

    EXPECT_IMAGE_REF_EQ(window.screenshot());
}

TEST(context, attachment_ownership)
{
    auto window = glow::test::Window();
    auto supplied = std::shared_ptr<glow::Texture>();
    auto created = std::shared_ptr<glow::Texture>();
    auto created_handle = GLuint{};
    {
        auto context = glow::Context({.resolver = RESOLVER});
        supplied = std::make_shared<glow::Texture>(glow::Texture::Specs{});
        auto target = context.create_frame_buffer({
            .colors = {{0, {glow::Texture::Specs{}}}, {1, {supplied}}}
        });
        created = target->get_color_texture();
        created_handle = created->get_handle();
        ASSERT_NE(created_handle, 0u);
    }

    // Retaining a wrapper does not retain Context-owned storage. Supplying an
    // existing texture does not transfer its lifetime policy to Context.
    EXPECT_EQ(glIsTexture(created_handle), GL_FALSE);
    EXPECT_EQ(glIsTexture(supplied->get_handle()), GL_TRUE);
}
