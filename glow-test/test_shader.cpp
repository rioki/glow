// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#include <glow/Shader.h>

#include <stdexcept>
#include <gtest/gtest.h>

TEST(shader, load_glsl)
{
    const auto file = std::filesystem::path(TEST_ROOT) / "input/shaders/load_glsl/parts/constants.glsl";

    EXPECT_EQ(glow::load_glsl(file), "const float VALUE = 0.5;\n");
}

TEST(shader, load_glsl_relative_includes)
{
    const auto file = std::filesystem::path(TEST_ROOT) / "input/shaders/load_glsl/main.frag";

    EXPECT_EQ(glow::load_glsl(file),
        "#version 460 core\n"
        "#line 1 1\n"
        "#line 1 2\n"
        "const float VALUE = 0.5;\n"
        "#line 2 1\n"
        "vec4 color() { return vec4(VALUE); }\n"
        "#line 3 0\n"
        "layout(location = 0) out vec4 out_Color;\n"
        "void main() { out_Color = color(); }\n");
}

TEST(shader, load_glsl_source_files)
{
    const auto root = std::filesystem::path(TEST_ROOT) / "input/shaders/load_glsl";
    auto source_files = std::map<unsigned int, std::filesystem::path>{{99, "previous.glsl"}};

    const auto source = glow::load_glsl(root / "main.frag", source_files);

    EXPECT_EQ(source, glow::load_glsl(root / "main.frag"));
    EXPECT_EQ(source_files, (std::map<unsigned int, std::filesystem::path>{
        {0, root / "main.frag"},
        {1, root / "parts/color.glsl"},
        {2, root / "parts/constants.glsl"}
    }));
}

TEST(shader, load_glsl_missing_file)
{
    const auto file = std::filesystem::path(TEST_ROOT) / "input/shaders/load_glsl/missing.glsl";

    EXPECT_THROW(glow::load_glsl(file), std::runtime_error);
}

TEST(shader, load_glsl_missing_include)
{
    const auto file = std::filesystem::path(TEST_ROOT) / "input/shaders/load_glsl/missing_include.frag";

    EXPECT_THROW(glow::load_glsl(file), std::runtime_error);
}
