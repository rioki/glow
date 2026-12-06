// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#include <glow/Context.h>

#include <stdexcept>
#include <gtest/gtest.h>

#include "Window.h"

TEST(shader, load_glsl_includes)
{
    const auto root = std::filesystem::path(TEST_ROOT) / "input/shaders/load_glsl";
    auto source_files = std::map<unsigned int, std::filesystem::path>();

    const auto source = glow::load_glsl(root / "main.frag", source_files);

    EXPECT_EQ(source,
        "#version 460 core\n"
        "#line 1 1\n"
        "#line 1 2\n"
        "const float VALUE = 0.5;\n"
        "#line 2 1\n"
        "vec4 color() { return vec4(VALUE); }\n"
        "#line 3 0\n"
        "layout(location = 0) out vec4 out_Color;\n"
        "void main() { out_Color = color(); }\n");
    EXPECT_EQ(source_files, (std::map<unsigned int, std::filesystem::path>{
        {0, root / "main.frag"},
        {1, root / "parts/color.glsl"},
        {2, root / "parts/constants.glsl"}
    }));
}

TEST(shader, missing_sources)
{
    const auto root = std::filesystem::path(TEST_ROOT) / "input/shaders/load_glsl";

    EXPECT_THROW(glow::load_glsl(root / "missing.glsl"), std::runtime_error);
    EXPECT_THROW(glow::load_glsl(root / "missing_include.frag"), std::runtime_error);
}

TEST(shader, set_uniform_without_binding)
{
    auto window = glow::test::Window();
    glow::init(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress));
    using enum glow::Shader::Type;
    auto shader = glow::Shader({{VERTEX, R"(
        #version 460 core
        uniform float offset;
        void main() { gl_Position = vec4(offset, 0, 0, 1); }
    )"}});

    shader.set_uniform("offset", 0.5f);

    auto program = GLint{};
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    EXPECT_EQ(program, 0);

    shader.bind();
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    auto offset = GLfloat{};
    glGetUniformfv(program, shader.get_uniform_location("offset"), &offset);
    EXPECT_EQ(offset, 0.5f);
}
