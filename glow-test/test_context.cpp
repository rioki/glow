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
            std::vector<glm::uvec3>{{0, 1, 2}, {2, 3, 0}}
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
    constexpr auto TEXTURE = 0u;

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
            std::vector<glm::uvec3>{{0, 1, 2}, {2, 3, 0}}
        }
    });

    auto texture = std::make_shared<glow::Texture>("AngryCat");
    texture->upload_2d(image.get_size(), glow::ColorMode::RGBA, glow::DataType::UINT8,
                       image.get_data(), glow::FilterMode::NEAREST, glow::WrapMode::CLAMP);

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
            {"uni_Color",       glm::vec4(1.0f, 0.0f, 1.0f, 1.0f)},
            {"uni_Texture",     static_cast<GLint>(TEXTURE)}
        },
        .textures = {
            {TEXTURE, texture}
        }
    });

    context.end_pass();

    window.swap();

    EXPECT_IMAGE_REF_EQ(window.screenshot());
}
