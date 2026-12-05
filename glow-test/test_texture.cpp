// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#include <glow/Context.h>

#include <array>
#include <gtest/gtest.h>

#include "Window.h"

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
