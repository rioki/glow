// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#include <glow/Context.h>

#include <array>
#include <cstdint>
#include <gtest/gtest.h>

#include "Window.h"

TEST(vertex_buffer, draw_selected_index_sets_with_typed_attributes)
{
    auto window = glow::test::Window();
    glow::init(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress));
    using enum glow::Shader::Type;
    auto shader = glow::Shader({{VERTEX, R"(
        #version 460 core
        layout(location = 3) in uint vertex_id;
        layout(location = 0) in vec4 color;
        layout(location = 4) in mat2 transform;
        layout(std430, binding = 0) buffer Results { vec4 results[]; };
        void main()
        {
            results[vertex_id] = vec4(transform * color.rg, color.ba);
            gl_Position = vec4(0, 0, 0, 1);
        }
    )"}});
    auto mesh = glow::VertexBuffer({
        .attributes = {
            {"vertex_id", {std::vector<std::uint32_t>{0, 1}}},
            {"color", {
                .values = std::vector<glm::u8vec4>{{255, 0, 0, 255}, {0, 255, 0, 255}},
                .conversion = glow::VertexBuffer::Conversion::NORMALIZED
            }},
            {"transform", {std::vector<glm::mat2>{glm::mat2(2), glm::mat2(3)}}}
        },
        .indexes = {
            glow::VertexBuffer::ExplicitIndexData{
                .type = glow::VertexBuffer::FaceType::POINTS,
                .values = std::vector<std::uint8_t>{1}
            },
            glow::VertexBuffer::ExplicitIndexData{
                .type = glow::VertexBuffer::FaceType::POINTS,
                .values = std::vector<std::uint16_t>{0}
            }
        }
    });
    auto results = std::array{glm::vec4(-1), glm::vec4(-1)};
    auto output = GLuint{};
    glCreateBuffers(1, &output);
    glNamedBufferData(output, sizeof(results), results.data(), GL_DYNAMIC_READ);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, output);

    // Capture vertex processing results without rasterizing an image.
    glEnable(GL_RASTERIZER_DISCARD);
    shader.bind();
    mesh.bind(shader);
    mesh.draw();
    glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT);
    glGetNamedBufferSubData(output, 0, sizeof(results), results.data());

    EXPECT_EQ(results, (std::array{glm::vec4(-1), glm::vec4(0, 3, 0, 1)}));

    mesh.draw(1);
    glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT);
    glGetNamedBufferSubData(output, 0, sizeof(results), results.data());

    EXPECT_EQ(results, (std::array{glm::vec4(2, 0, 0, 1), glm::vec4(0, 3, 0, 1)}));
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
    glDisable(GL_RASTERIZER_DISCARD);
    glDeleteBuffers(1, &output);
}
