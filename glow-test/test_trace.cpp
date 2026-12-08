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
#include <glow/trace.h>

#include <glad/glad.h>
#include <latch>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include <gtest/gtest.h>

#include "Window.h"

class TraceCapture
{
public:
    struct Message
    {
        GLenum      source;
        GLenum      type;
        GLuint      id;
        GLenum      severity;
        std::string text;
    };

    TraceCapture()
    {
        previous = glow::set_trace_func([this](GLenum source, GLenum type, GLuint id, GLenum severity, std::string_view text) {
            messages.push_back({source, type, id, severity, std::string(text)});
        });
    }

    ~TraceCapture()
    {
        glow::set_trace_func(std::move(previous));
    }

    std::vector<Message> messages;

private:
    glow::TraceFunc previous;
};

TEST(trace, forwards_diagnostics)
{
    auto capture = TraceCapture();
    glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 17, GL_DEBUG_SEVERITY_LOW, "hello");

    ASSERT_EQ(capture.messages.size(), 1u);
    EXPECT_EQ(capture.messages[0].source, GL_DEBUG_SOURCE_APPLICATION);
    EXPECT_EQ(capture.messages[0].type, GL_DEBUG_TYPE_OTHER);
    EXPECT_EQ(capture.messages[0].id, 17u);
    EXPECT_EQ(capture.messages[0].severity, GL_DEBUG_SEVERITY_LOW);
    EXPECT_EQ(capture.messages[0].text, "hello");
}

TEST(trace, replace_and_restore_callback)
{
    auto capture = TraceCapture();
    auto replacements = std::vector<std::string>();
    auto saved = glow::set_trace_func([&](GLenum, GLenum, GLuint, GLenum, std::string_view text) {
        replacements.emplace_back(text);
    });
    glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 0, GL_DEBUG_SEVERITY_LOW, "replacement");

    glow::set_trace_func({});
    glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 0, GL_DEBUG_SEVERITY_LOW, "discarded");

    glow::set_trace_func(std::move(saved));
    glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 0, GL_DEBUG_SEVERITY_LOW, "restored");

    EXPECT_EQ(replacements, (std::vector<std::string>{"replacement"}));
    ASSERT_EQ(capture.messages.size(), 1u);
    EXPECT_EQ(capture.messages[0].text, "restored");
}

TEST(trace, unregister_from_callback)
{
    auto capture = TraceCapture();
    auto calls = 0;
    glow::set_trace_func([&](GLenum, GLenum, GLuint, GLenum, std::string_view) {
        ++calls;
        glow::set_trace_func({});
    });

    glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 0, GL_DEBUG_SEVERITY_LOW, "first");
    glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 0, GL_DEBUG_SEVERITY_LOW, "second");
    EXPECT_EQ(calls, 1);
}

TEST(trace, suppress_callback_exceptions)
{
    auto capture = TraceCapture();
    glow::set_trace_func([](GLenum, GLenum, GLuint, GLenum, std::string_view) { throw std::runtime_error("logger failed"); });
    EXPECT_NO_THROW(glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_ERROR, 0, GL_DEBUG_SEVERITY_HIGH, "error"));
}

TEST(trace, unregister_in_flight_callback)
{
    auto capture = TraceCapture();
    auto entered = std::latch(1);
    auto resume = std::latch(1);
    auto completed = false;
    glow::set_trace_func([&](GLenum, GLenum, GLuint, GLenum, std::string_view) {
        entered.count_down();
        resume.wait();
        completed = true;
    });
    auto worker = std::jthread([] {
        glow::trace(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 0, GL_DEBUG_SEVERITY_LOW, "in flight");
    });
    entered.wait();

    glow::set_trace_func({});
    resume.count_down();
    worker.join();

    EXPECT_TRUE(completed);
}

TEST(trace, shader_compile_failure)
{
    auto capture = TraceCapture();
    auto window = glow::test::Window();
    glow::init(reinterpret_cast<glow::FunctionResolver>(SDL_GL_GetProcAddress));
    using enum glow::Shader::Type;

    const auto invalid = glow::Shader::Code{{VERTEX, "#version 460 core\nvoid main() { invalid_glsl; }\n"}};
    EXPECT_THROW(glow::Shader{invalid}, std::runtime_error);
    ASSERT_FALSE(capture.messages.empty());
    EXPECT_FALSE(capture.messages.back().text.empty());
}

TEST(trace, shader_link_failure)
{
    auto capture = TraceCapture();
    auto window = glow::test::Window();
    glow::init(reinterpret_cast<glow::FunctionResolver>(SDL_GL_GetProcAddress));
    using enum glow::Shader::Type;

    const auto mismatched = glow::Shader::Code{
        {VERTEX, "#version 460 core\nout vec3 var_Color;\nvoid main() { var_Color = vec3(1); gl_Position = vec4(0, 0, 0, 1); }\n"},
        {FRAGMENT, "#version 460 core\nin vec4 var_Color;\nout vec4 out_Color;\nvoid main() { out_Color = var_Color; }\n"}
    };
    EXPECT_THROW(glow::Shader{mismatched}, std::runtime_error);
    ASSERT_FALSE(capture.messages.empty());
    EXPECT_FALSE(capture.messages.back().text.empty());
}

TEST(trace, opengl_diagnostics)
{
    auto capture = TraceCapture();
    auto window = glow::test::Window();
    auto context = glow::Context({.resolver = reinterpret_cast<glow::FunctionResolver>(SDL_GL_GetProcAddress)});
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageControl(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, GL_DONT_CARE, 0, nullptr, GL_TRUE);

    glDebugMessageInsert(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_OTHER, 23, GL_DEBUG_SEVERITY_MEDIUM, -1, "test");

    ASSERT_EQ(capture.messages.size(), 1u);
    EXPECT_EQ(capture.messages[0].text, "test");
}
