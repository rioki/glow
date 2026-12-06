// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#include <glow/Context.h>

#include <array>
#include <utility>
#include <gtest/gtest.h>

#include "Window.h"

TEST(texture, explicit_mipmap_upload)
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
    auto original_handle = GLuint{};
    {
        auto destination = glow::Texture(glow::Texture::Specs{});
        const auto replaced_handle = destination.get_handle();
        {
            auto source = glow::Texture(glow::Texture::Specs{});
            original_handle = source.get_handle();
            destination = std::move(source);
        }

        EXPECT_EQ(glIsTexture(destination.get_handle()), GL_TRUE);
        EXPECT_EQ(glIsTexture(replaced_handle), GL_FALSE);
    }
    EXPECT_EQ(glIsTexture(original_handle), GL_FALSE);
}

TEST(texture, generate_mipmaps)
{
    auto window  = glow::test::Window();
    auto context = glow::Context({.resolver = reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress)});
    auto target = context.create_frame_buffer({
        .colors = {{0, {glow::Texture::Specs{
            .size   = {4, 4, 1},
            .filter = glow::Texture::Filter::LINEAR_MIPMAP
        }}}}
    });
    const auto texture = target->get_color_texture();
    EXPECT_EQ(texture->get_mipmap_levels(), 3);
    const auto colors = std::array{
        glm::u8vec4(255, 0, 0, 255),
        glm::u8vec4(0, 255, 0, 255)
    };

    // Generate from rendered contents, then regenerate after changing the base.
    for (const auto& color : colors)
    {
        const auto value = glm::vec4(color) / 255.0f;
        glClearNamedFramebufferfv(target->get_handle(), GL_COLOR, 0, &value[0]);
        texture->generate_mipmaps();

        for (auto level = 1; level < texture->get_mipmap_levels(); ++level)
        {
            const auto size = 4 >> level;
            auto pixels = std::vector<glm::u8vec4>(size * size);
            glGetTextureImage(texture->get_handle(), level, GL_RGBA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(pixels.size() * sizeof(glm::u8vec4)), pixels.data());
            for (const auto& pixel : pixels)
            {
                EXPECT_EQ(pixel, color);
            }
        }
    }
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
}
