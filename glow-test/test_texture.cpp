// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#include <glow/Context.h>

#include <array>
#include <utility>
#include <gtest/gtest.h>

#include "Window.h"

TEST(texture, explicit_mipmaps)
{
    auto window = glow::test::Window();
    glow::init(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress));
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
    glow::init(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress));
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
    glow::init(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress));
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
