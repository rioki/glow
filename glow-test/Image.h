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

#pragma once

#include <filesystem>

#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

namespace glow::test
{
    class Image
    {
    public:
        enum class Format
        {
            RGB24         = SDL_PIXELFORMAT_RGB24        ,
            RGB48         = SDL_PIXELFORMAT_RGB48        ,
            RGB48_FLOAT   = SDL_PIXELFORMAT_RGB48_FLOAT  ,
            RGB96_FLOAT   = SDL_PIXELFORMAT_RGB96_FLOAT  ,
            BGR24         = SDL_PIXELFORMAT_BGR24        ,
            BGR48         = SDL_PIXELFORMAT_BGR48        ,
            BGR48_FLOAT   = SDL_PIXELFORMAT_BGR48_FLOAT  ,
            BGR96_FLOAT   = SDL_PIXELFORMAT_BGR96_FLOAT  ,
            RGBA32        = SDL_PIXELFORMAT_RGBA32       ,
            RGBA64        = SDL_PIXELFORMAT_RGBA64       ,
            RGBA64_FLOAT  = SDL_PIXELFORMAT_RGBA64_FLOAT ,
            RGBA128_FLOAT = SDL_PIXELFORMAT_RGBA128_FLOAT,
            ABGR32        = SDL_PIXELFORMAT_ABGR32       ,
            ABGR64        = SDL_PIXELFORMAT_ABGR64       ,
            ABGR64_FLOAT  = SDL_PIXELFORMAT_ABGR64_FLOAT ,
            ABGR128_FLOAT = SDL_PIXELFORMAT_ABGR128_FLOAT,
            BGRA32        = SDL_PIXELFORMAT_BGRA32       ,
            BGRA64        = SDL_PIXELFORMAT_BGRA64       ,
            BGRA64_FLOAT  = SDL_PIXELFORMAT_BGRA64_FLOAT ,
            BGRA128_FLOAT = SDL_PIXELFORMAT_BGRA128_FLOAT,
            ARGB32        = SDL_PIXELFORMAT_ARGB32       ,
            ARGB64        = SDL_PIXELFORMAT_ARGB64       ,
            ARGB64_FLOAT  = SDL_PIXELFORMAT_ARGB64_FLOAT ,
            ARGB128_FLOAT = SDL_PIXELFORMAT_ARGB128_FLOAT
        };

        Image(const std::filesystem::path& path);
        Image(SDL_Surface* surface);
        Image(glm::uvec2 size, Format format);
        ~Image();

        Image(Image&& other) noexcept;
        Image& operator = (Image&& other) noexcept;

        glm::uvec2 get_size() const;
        Format get_format() const;
        void* get_data() const;

        void set_pixel(glm::uvec2 i, const glm::vec4& value);
        glm::vec4 get_pixel(glm::uvec2 i) const;

        void save(const std::filesystem::path& path) const;

    private:
        SDL_Surface* surface = nullptr;

        Image(const Image&) = delete;
        Image& operator = (const Image&) = delete;
    };

    float compare(const Image& a, const Image& b);
    Image diff(const Image& a, const Image& b);
}