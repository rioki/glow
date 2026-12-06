// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#include <glow/Context.h>

#include <array>
#include <stdexcept>
#include <gtest/gtest.h>

#include "Window.h"

TEST(shader, load_glsl)
{
    const auto file = std::filesystem::path(TEST_ROOT) / "input/shaders/load_glsl/parts/constants.glsl";

    EXPECT_EQ(glow::load_glsl(file), "const float VALUE = 0.5;\n");
}

TEST(shader, load_glsl_nested_includes_and_source_locations)
{
    const auto root = std::filesystem::path(TEST_ROOT) / "input/shaders/load_glsl";
    auto source_files = std::map<unsigned int, std::filesystem::path>{{99, "previous.glsl"}};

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

TEST(shader, load_glsl_reports_missing_sources)
{
    const auto root = std::filesystem::path(TEST_ROOT) / "input/shaders/load_glsl";

    EXPECT_THROW(glow::load_glsl(root / "missing.glsl"), std::runtime_error);
    EXPECT_THROW(glow::load_glsl(root / "missing_include.frag"), std::runtime_error);
}

TEST(shader, uniforms_can_be_updated_without_binding_the_program)
{
    auto window = glow::test::Window();
    glow::init(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress));
    using enum glow::Shader::Type;
    const auto code = glow::Shader::Code{
        {VERTEX, R"(
            #version 460 core
            layout(location = 0) in vec2 position;
            uniform mat2x3 transform;
            void main() { gl_Position = vec4(transform * position, 1); }
        )"},
        {FRAGMENT, R"(
            #version 460 core
            uniform vec4 color;
            uniform float opacity;
            uniform sampler2D albedo;
            out vec4 output_color;
            void main() { output_color = texture(albedo, vec2(0)) * color * opacity; }
        )"}
    };
    auto current = glow::Shader(code);
    auto shader = glow::Shader(code);
    current.bind();
    auto current_program = GLint{};
    glGetIntegerv(GL_CURRENT_PROGRAM, &current_program);
    const auto transform = glm::mat2x3(1, 2, 3, 4, 5, 6);
    const auto color = glm::vec4(1, 0.5f, 0, 1);

    shader.set_uniform("transform", transform);
    shader.set_uniform("color", glow::Shader::Value{color});
    shader.set_uniform("opacity", 0.75f);
    shader.set_sampler("albedo", 3);
    shader.set_uniform("optional_uniform", 1.0f);
    shader.set_sampler("optional_sampler", 0);

    auto still_current = GLint{};
    glGetIntegerv(GL_CURRENT_PROGRAM, &still_current);
    EXPECT_EQ(still_current, current_program);
    EXPECT_EQ(shader.get_attribute_location("position"), 0);
    EXPECT_EQ(shader.get_attribute_location("missing_attribute"), -1);
    EXPECT_EQ(shader.get_uniform_location("optional_uniform"), -1);

    shader.bind();
    auto program = GLint{};
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    auto uploaded_transform = std::array<float, 6>();
    auto uploaded_color = glm::vec4();
    auto opacity = GLfloat{};
    auto sampler = GLint{};
    glGetUniformfv(program, shader.get_uniform_location("transform"), uploaded_transform.data());
    glGetUniformfv(program, shader.get_uniform_location("color"), &uploaded_color[0]);
    glGetUniformfv(program, shader.get_uniform_location("opacity"), &opacity);
    glGetUniformiv(program, shader.get_uniform_location("albedo"), &sampler);
    EXPECT_EQ(uploaded_transform, (std::array<float, 6>{1, 2, 3, 4, 5, 6}));
    EXPECT_EQ(uploaded_color, color);
    EXPECT_EQ(opacity, 0.75f);
    EXPECT_EQ(sampler, 3);
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
}
