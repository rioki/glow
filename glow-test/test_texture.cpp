// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#include <glow/Context.h>

#include <array>
#include <utility>
#include <gtest/gtest.h>

#include "Window.h"

TEST(texture, initial_pixels_generate_mipmaps_unless_explicit_levels_are_supplied)
{
    auto window = glow::test::Window();
    glow::init(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress));
    const auto base = std::array{glm::u8vec4(255, 0, 0, 255), glm::u8vec4(255, 0, 0, 255)};
    const auto detail = glm::u8vec4(0, 0, 255, 255);
    auto generated = glow::Texture({
        .size = {2, 1, 1},
        .filter = glow::Texture::Filter::LINEAR_MIPMAP,
        .pixels = base.data()
    });
    auto supplied = glow::Texture({
        .size = {2, 1, 1},
        .filter = glow::Texture::Filter::LINEAR_MIPMAP,
        .pixels = base.data(),
        .uploads = {{.level = 1, .pixels = &detail}}
    });

    auto generated_pixel = glm::u8vec4();
    auto supplied_pixel = glm::u8vec4();
    glGetTextureImage(generated.get_handle(), 1, GL_RGBA, GL_UNSIGNED_BYTE, sizeof(generated_pixel), &generated_pixel);
    glGetTextureImage(supplied.get_handle(), 1, GL_RGBA, GL_UNSIGNED_BYTE, sizeof(supplied_pixel), &supplied_pixel);

    EXPECT_EQ(generated_pixel, base[0]);
    EXPECT_EQ(supplied_pixel, detail);
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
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
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
}

TEST(texture, moving_transfers_ownership_and_releases_the_previous_resource)
{
    auto window = glow::test::Window();
    glow::init(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress));
    auto original_handle = GLuint{};
    auto replaced_handle = GLuint{};
    {
        auto source = glow::Texture(glow::Texture::Specs{.size = {2, 2, 1}});
        original_handle = source.get_handle();
        auto owner = glow::Texture(std::move(source));
        auto destination = glow::Texture(glow::Texture::Specs{});
        replaced_handle = destination.get_handle();

        destination = std::move(owner);

        EXPECT_EQ(destination.get_handle(), original_handle);
        EXPECT_EQ(destination.get_size(), glm::uvec3(2, 2, 1));
        EXPECT_EQ(glIsTexture(original_handle), GL_TRUE);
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
