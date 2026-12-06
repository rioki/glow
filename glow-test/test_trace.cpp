// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#include <glow/Context.h>
#include <glow/trace.h>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <gtest/gtest.h>

#include "Window.h"

class TraceTest : public testing::Test
{
protected:
    struct Message
    {
        GLenum      source;
        GLenum      type;
        GLuint      id;
        GLenum      severity;
        std::string text;
    };

    void SetUp() override
    {
        previous = glow::set_trace_func([this](GLenum source, GLenum type, GLuint id, GLenum severity, std::string_view text) {
            messages.push_back({source, type, id, severity, std::string(text)});
        });
    }

    void TearDown() override
    {
        glow::set_trace_func(std::move(previous));
    }

    glow::TraceFunc       previous;
    std::vector<Message> messages;
};

TEST_F(TraceTest, forwards_metadata_without_opengl)
{
    glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 17, GL_DEBUG_SEVERITY_LOW, "hello");

    ASSERT_EQ(messages.size(), 1u);
    EXPECT_EQ(messages[0].source, GL_DEBUG_SOURCE_APPLICATION);
    EXPECT_EQ(messages[0].type, GL_DEBUG_TYPE_OTHER);
    EXPECT_EQ(messages[0].id, 17u);
    EXPECT_EQ(messages[0].severity, GL_DEBUG_SEVERITY_LOW);
    EXPECT_EQ(messages[0].text, "hello");
}

TEST_F(TraceTest, replaces_clears_and_restores_callback)
{
    auto calls = 0;
    auto saved = glow::set_trace_func([&](GLenum, GLenum, GLuint, GLenum, std::string_view) { ++calls; });
    glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 0, GL_DEBUG_SEVERITY_LOW, "replacement");
    EXPECT_EQ(calls, 1);
    EXPECT_TRUE(messages.empty());

    glow::set_trace_func({});
    glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 0, GL_DEBUG_SEVERITY_LOW, "discarded");
    EXPECT_EQ(calls, 1);
    EXPECT_TRUE(messages.empty());

    glow::set_trace_func(std::move(saved));
    glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 0, GL_DEBUG_SEVERITY_LOW, "restored");
    ASSERT_EQ(messages.size(), 1u);
    EXPECT_EQ(messages[0].text, "restored");
}

TEST_F(TraceTest, callback_can_unregister_itself)
{
    auto calls = 0;
    glow::set_trace_func([&](GLenum, GLenum, GLuint, GLenum, std::string_view) {
        ++calls;
        glow::set_trace_func({});
    });

    glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 0, GL_DEBUG_SEVERITY_LOW, "first");
    glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 0, GL_DEBUG_SEVERITY_LOW, "second");
    EXPECT_EQ(calls, 1);
}

TEST_F(TraceTest, callback_exceptions_are_suppressed)
{
    glow::set_trace_func([](GLenum, GLenum, GLuint, GLenum, std::string_view) { throw std::runtime_error("logger failed"); });
    EXPECT_NO_THROW(glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_ERROR, 0, GL_DEBUG_SEVERITY_HIGH, "error"));
}

TEST_F(TraceTest, standalone_shader_compile_and_link_logs)
{
    auto window = glow::test::Window();
    glow::init(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress));
    using enum glow::Shader::Type;

    const auto invalid = glow::Shader::Code{{VERTEX, "#version 460 core\nvoid main() { invalid_glsl; }\n"}};
    EXPECT_THROW(glow::Shader{invalid}, std::runtime_error);
    ASSERT_FALSE(messages.empty());
    EXPECT_EQ(messages.back().source, GL_DEBUG_SOURCE_SHADER_COMPILER);
    EXPECT_EQ(messages.back().type, GL_DEBUG_TYPE_ERROR);
    EXPECT_EQ(messages.back().severity, GL_DEBUG_SEVERITY_HIGH);
    EXPECT_FALSE(messages.back().text.empty());
    EXPECT_EQ(messages.back().text.find('\0'), std::string::npos);

    messages.clear();
    const auto mismatched = glow::Shader::Code{
        {VERTEX, "#version 460 core\nout vec3 var_Color;\nvoid main() { var_Color = vec3(1); gl_Position = vec4(0, 0, 0, 1); }\n"},
        {FRAGMENT, "#version 460 core\nin vec4 var_Color;\nout vec4 out_Color;\nvoid main() { out_Color = var_Color; }\n"}
    };
    EXPECT_THROW(glow::Shader{mismatched}, std::runtime_error);
    ASSERT_FALSE(messages.empty());
    EXPECT_EQ(messages.back().source, GL_DEBUG_SOURCE_SHADER_COMPILER);
    EXPECT_EQ(messages.back().type, GL_DEBUG_TYPE_ERROR);
    EXPECT_EQ(messages.back().severity, GL_DEBUG_SEVERITY_HIGH);
    EXPECT_FALSE(messages.back().text.empty());
    EXPECT_EQ(glIsEnabled(GL_DEBUG_OUTPUT), GL_FALSE);
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
}

TEST_F(TraceTest, context_debug_callback_uses_central_sink)
{
    auto window = glow::test::Window();
    {
        auto context = glow::Context({.resolver = reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress)});
        auto address = static_cast<void*>(nullptr);
        glGetPointerv(GL_DEBUG_CALLBACK_FUNCTION, &address);
        ASSERT_NE(address, nullptr);
        const auto callback = reinterpret_cast<GLDEBUGPROC>(address);
        // Invoke the registered trampoline directly, independent of driver message filtering/timing.
        callback(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 23, GL_DEBUG_SEVERITY_MEDIUM, 4, "test", nullptr);
    }
    ASSERT_EQ(messages.size(), 1u);
    EXPECT_EQ(messages[0].text, "test");
    EXPECT_EQ(messages[0].id, 23u);

    // Destroying Context must not unregister the library-wide trace sink.
    glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 0, GL_DEBUG_SEVERITY_LOW, "after context");
    ASSERT_EQ(messages.size(), 2u);
    EXPECT_EQ(messages[1].text, "after context");
    EXPECT_EQ(glGetError(), GL_NO_ERROR);
}
