// OpenGL Object Wrapper
// Copyright 2026 Sean Farrell <sean.farrell@rioki.org>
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

// Use native OpenGL declarations rather than Glow's implementation loader.
#include <SDL3/SDL_opengl.h>
#include <glow/Context.h>
#include <gtest/gtest.h>

#include "Window.h"

namespace
{
    using IsTexture = GLboolean (APIENTRY *)(GLuint);

    void check_independent_loader(bool load_application_first)
    {
        auto window = glow::test::Window();
        IsTexture is_texture = nullptr;
        if (load_application_first)
        {
            is_texture = reinterpret_cast<IsTexture>(SDL_GL_GetProcAddress("glIsTexture"));
        }

        auto context = glow::Context({
            .resolver = reinterpret_cast<glow::FunctionResolver>(SDL_GL_GetProcAddress)
        });

        if (!load_application_first)
        {
            is_texture = reinterpret_cast<IsTexture>(SDL_GL_GetProcAddress("glIsTexture"));
        }
        ASSERT_NE(is_texture, nullptr);

        auto texture = context.upload_texture({});
        const auto handle = texture->get_handle();
        EXPECT_EQ(is_texture(handle), GL_TRUE);
        texture->release();
        EXPECT_EQ(is_texture(handle), GL_FALSE);
    }
}

TEST(loader, application_before_glow)
{
    check_independent_loader(true);
}

TEST(loader, application_after_glow)
{
    check_independent_loader(false);
}
