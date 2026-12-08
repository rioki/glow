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

#include <glad/glad.h>
#include <array>
#include <utility>
#include <gtest/gtest.h>

#include "Window.h"

TEST(texture, explicit_mipmaps)
{
    auto window = glow::test::Window();
    glow::init(reinterpret_cast<glow::FunctionResolver>(SDL_GL_GetProcAddress));
    const auto base = std::array{glm::u8vec4(255, 0, 0, 255), glm::u8vec4(255, 0, 0, 255)};
    const auto detail = glm::u8vec4(0, 0, 255, 255);
    auto texture = glow::Texture({
        .size = {2, 1, 1},
        .filter = glow::Texture::Filter::LINEAR_MIPMAP,
        .pixels = base.data(),
        .uploads = {{.level = 1, .pixels = &detail}}
    });

    auto uploaded = glm::u8vec4();
    glGetTextureImage(texture.get_handle(), 1, GL_RGBA, GL_UNSIGNED_BYTE, sizeof(uploaded), &uploaded);

    EXPECT_EQ(uploaded, detail);

    texture.generate_mipmaps();
    glGetTextureImage(texture.get_handle(), 1, GL_RGBA, GL_UNSIGNED_BYTE, sizeof(uploaded), &uploaded);
    EXPECT_EQ(uploaded, base[0]);
}

TEST(texture, integer_volume_upload_preserves_values)
{
    auto window = glow::test::Window();
    glow::init(reinterpret_cast<glow::FunctionResolver>(SDL_GL_GetProcAddress));
    const auto voxels = std::array<GLuint, 4>{0, 256, 65536, 1000000};

    auto texture = glow::Texture({
        .type = glow::Texture::Type::TEXTURE3D,
        .format = glow::Texture::Format::R32UI,
        .size = {2, 1, 2},
        .filter = glow::Texture::Filter::NEAREST,
        .pixels = voxels.data()
    });

    auto uploaded = std::array<GLuint, 4>();
    glGetTextureImage(texture.get_handle(), 0, GL_RED_INTEGER, GL_UNSIGNED_INT, sizeof(uploaded), uploaded.data());
    EXPECT_EQ(uploaded, voxels);
}

TEST(texture, move_ownership)
{
    auto window = glow::test::Window();
    glow::init(reinterpret_cast<glow::FunctionResolver>(SDL_GL_GetProcAddress));
    const auto pixel = glm::u8vec4(0, 128, 255, 255);
    auto original_handle = GLuint{};
    {
        auto destination = glow::Texture(glow::Texture::Specs{});
        const auto replaced_handle = destination.get_handle();
        {
            auto source = glow::Texture(glow::Texture::Specs{.pixels = &pixel});
            original_handle = source.get_handle();
            destination = std::move(source);
        }

        auto uploaded = glm::u8vec4();
        glGetTextureImage(destination.get_handle(), 0, GL_RGBA, GL_UNSIGNED_BYTE, sizeof(uploaded), &uploaded);
        EXPECT_EQ(uploaded, pixel);
        EXPECT_EQ(glIsTexture(replaced_handle), GL_FALSE);
    }
    EXPECT_EQ(glIsTexture(original_handle), GL_FALSE);
}
