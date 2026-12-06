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

#include <glow/Shader.h>

#include <stdexcept>
#include <gtest/gtest.h>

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
