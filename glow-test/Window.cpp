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

#include "Window.h"

#include <stdexcept>

#include <glad/glad.h>

namespace glow::test
{
    Window::Window(const glm::uvec2& size)
    {
        auto r = SDL_Init(SDL_INIT_VIDEO);
        if (r == false)
        {
            throw std::runtime_error(SDL_GetError());
        }

        window = SDL_CreateWindow("Glow Test", size.x, size.y, SDL_WINDOW_OPENGL);
        if (window == nullptr)
        {
            throw std::runtime_error(SDL_GetError());
        }

        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

        context = SDL_GL_CreateContext(window);
        if (context == nullptr)
        {
            SDL_DestroyWindow(window);
            throw std::runtime_error(SDL_GetError());
        }

        // With static GLAD on Windows, the executable and glow.dll have
        // separate function tables. Load ours for direct OpenGL calls.
        if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress)))
        {
            SDL_GL_DestroyContext(context);
            SDL_DestroyWindow(window);
            SDL_Quit();
            throw std::runtime_error("Window: failed to load OpenGL functions");
        }
    }

    Window::~Window()
    {
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
    }

    glm::uvec2 Window::get_size() const
    {
        auto w = 0;
        auto h = 0;
        auto queried = SDL_GetWindowSize(window, &w, &h);
        if (!queried)
        {
            throw std::runtime_error(SDL_GetError());
        }
        return {static_cast<unsigned int>(w), static_cast<unsigned int>(h)};
    }

    glm::uvec2 Window::get_resolution() const
    {
        auto w = 0;
        auto h = 0;
        auto queried = SDL_GetWindowSizeInPixels(window, &w, &h);
        if (!queried)
        {
            throw std::runtime_error(SDL_GetError());
        }
        return {static_cast<unsigned int>(w), static_cast<unsigned int>(h)};
    }

    void Window::swap()
    {
        SDL_GL_SwapWindow(window);
    }

    Image Window::screenshot() const
    {
        auto size = get_resolution();
        auto surface = SDL_CreateSurface(size.x, size.y, SDL_PIXELFORMAT_RGBA32);
        if (surface == nullptr)
        {
            throw std::runtime_error(SDL_GetError());
        }

        glReadBuffer(GL_FRONT);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glPixelStorei(GL_PACK_ROW_LENGTH, surface->pitch / 4);
        glReadPixels(0, 0, static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y), GL_RGBA, GL_UNSIGNED_BYTE, surface->pixels);
        if (!SDL_FlipSurface(surface, SDL_FLIP_VERTICAL))
        {
            SDL_DestroySurface(surface);
            throw std::runtime_error(SDL_GetError());
        }

        return Image(surface);
    }
}
