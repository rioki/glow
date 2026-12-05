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

#include "Image.h"

#include <cassert>
#include <utility>

namespace glow::test
{
    Image::Image(const std::filesystem::path& path)
    {
        surface = IMG_Load(reinterpret_cast<const char*>(path.u8string().c_str()));
        if (surface == nullptr)
        {
            throw std::runtime_error(SDL_GetError());
        }
    }

    Image::Image(SDL_Surface* surface)
    : surface(surface) {}

    Image::Image(glm::uvec2 size, Format format)
    {
        surface = SDL_CreateSurface(size.x, size.y, static_cast<SDL_PixelFormat>(format));
        if (surface == nullptr)
        {
            throw std::runtime_error(SDL_GetError());
        }
    }

    Image::~Image()
    {
        if (surface != nullptr)
        {
            SDL_DestroySurface(surface);
        }
    }

    Image::Image(Image&& other) noexcept
    : surface(std::exchange(other.surface, nullptr)) {}

    Image& Image::operator = (Image&& other) noexcept
    {
        if (this != &other)
        {
            if (surface != nullptr)
            {
                SDL_DestroySurface(surface);
            }
            surface = std::exchange(other.surface, nullptr);
        }
        return *this;
    }


    glm::uvec2 Image::get_size() const
    {
        return glm::uvec2(surface->w, surface->h);
    }

    Image::Format Image::get_format() const
    {
        return static_cast<Format>(surface->format);
    }

    void* Image::get_data() const
    {
        return surface->pixels;
    }

    void Image::set_pixel(glm::uvec2 i, const glm::vec4& value)
    {
        assert(surface != nullptr);
        auto r = SDL_WriteSurfacePixelFloat(surface, i.x, i.y, value.r, value.g, value.b, value.a);
        if (r == false)
        {
            throw std::runtime_error(SDL_GetError());
        }
    }
    glm::vec4 Image::get_pixel(glm::uvec2 i) const
    {
        assert(surface != nullptr);
        auto value = glm::vec4(0.0f);
        auto r = SDL_ReadSurfacePixelFloat(surface, i.x, i.y, &value.r, &value.g, &value.b, &value.a);
        if (r == false)
        {
            throw std::runtime_error(SDL_GetError());
        }
        return value;
    }


    void Image::save(const std::filesystem::path& path) const
    {
        auto success = IMG_SavePNG(surface, reinterpret_cast<const char*>(path.u8string().c_str()));
        if (success == false)
        {
            throw std::runtime_error(SDL_GetError());
        }
    }

    float compare(const Image& a, const Image& b)
    {
        if (a.get_size() != b.get_size())
        {
            throw std::runtime_error("compare: textures are not the same size");
        }

        float error = 0.0f;

        auto s = a.get_size();
        for (auto u = 0u; u < s.x; u++)
        {
            for (auto v = 0u; v < s.y; v++)
            {
                auto ac = a.get_pixel({u, v});
                auto bc = b.get_pixel({u, v});
                error += glm::length(glm::abs(ac - bc));
            }
        }

        return error;
    }

    Image diff(const Image& a, const Image& b)
    {
        if (a.get_size() != b.get_size())
        {
            throw std::runtime_error("diff: textures are not the same size");
        }

        auto size = a.get_size();
        auto result = Image(size, Image::Format::RGBA32);
        for (auto u = 0u; u < size.x; u++)
        {
            for (auto v = 0u; v < size.y; v++)
            {
                auto ac = a.get_pixel({u, v});
                auto bc = b.get_pixel({u, v});
                auto diff = glm::abs(ac - bc);
                diff.a = 1.0f - diff.a;
                result.set_pixel({u, v}, diff);
            }
        }

        return result;
    }
}