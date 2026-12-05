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
#include <cmath>
#include <cstring>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <utility>

#include <FreeImage.h>

namespace glow::test
{
    // Adapted from pkzo's FreeImageTexture, Copyright 2010-2026 Sean Farrell.
    thread_local std::string free_image_error;

    void DLL_CALLCONV free_image_trace(FREE_IMAGE_FORMAT, const char* message)
    {
        free_image_error = message;
        std::cerr << "FreeImage: " << message << std::endl;
    }

    class FreeImageSentry
    {
    public:
        FreeImageSentry()
        {
            const auto lock = std::lock_guard(mutex);
            if (use_count++ == 0)
            {
                FreeImage_Initialise();
                FreeImage_SetOutputMessage(free_image_trace);
            }
        }

        ~FreeImageSentry()
        {
            const auto lock = std::lock_guard(mutex);
            if (--use_count == 0)
            {
                FreeImage_DeInitialise();
            }
        }

    private:
        static std::mutex   mutex;
        static unsigned int use_count;

        FreeImageSentry(const FreeImageSentry&) = delete;
        FreeImageSentry& operator = (const FreeImageSentry&) = delete;
    };

    std::mutex   FreeImageSentry::mutex;
    unsigned int FreeImageSentry::use_count = 0;

    Image::Image(const std::filesystem::path& path)
    {
        const auto sentry = FreeImageSentry();
        free_image_error.clear();

#ifdef _WIN32
        const auto format = FreeImage_GetFileTypeU(path.c_str(), 0);
        auto raw = FreeImage_LoadU(format, path.c_str(), format == FIF_JPEG ? JPEG_ACCURATE : 0);
#else
        const auto format = FreeImage_GetFileType(path.c_str(), 0);
        auto raw = FreeImage_Load(format, path.c_str(), format == FIF_JPEG ? JPEG_ACCURATE : 0);
#endif
        auto bitmap = std::unique_ptr<FIBITMAP, decltype(&FreeImage_Unload)>(raw, FreeImage_Unload);
        if (!bitmap)
        {
            throw std::runtime_error("Failed to load '" + path.string() + "': " + free_image_error);
        }

        auto type = FreeImage_GetImageType(bitmap.get());
        if (type == FIT_BITMAP && FreeImage_GetBPP(bitmap.get()) != 32)
        {
            bitmap.reset(FreeImage_ConvertTo32Bits(bitmap.get()));
        }
        else if (type != FIT_BITMAP && type != FIT_FLOAT && type != FIT_RGBF && type != FIT_RGBAF)
        {
            bitmap.reset(FreeImage_ConvertToRGBF(bitmap.get()));
        }
        if (!bitmap)
        {
            throw std::runtime_error("Failed to convert image '" + path.string() + "'");
        }

        type = FreeImage_GetImageType(bitmap.get());
        const auto width  = FreeImage_GetWidth(bitmap.get());
        const auto height = FreeImage_GetHeight(bitmap.get());
        const auto pixels = type == FIT_BITMAP ? SDL_PIXELFORMAT_RGBA32 :
                            type == FIT_RGBAF ? SDL_PIXELFORMAT_RGBA128_FLOAT : SDL_PIXELFORMAT_RGB96_FLOAT;
        surface = SDL_CreateSurface(width, height, pixels);
        if (surface == nullptr)
        {
            throw std::runtime_error(SDL_GetError());
        }

        // FreeImage stores rows bottom-up; Image/SDL coordinates remain top-down.
        // Floating-point rows are copied as floats, preserving linear HDR values.
        for (auto y = 0u; y < height; ++y)
        {
            const auto source = FreeImage_GetScanLine(bitmap.get(), height - 1 - y);
            auto destination = static_cast<BYTE*>(surface->pixels) + y * surface->pitch;
            if (type == FIT_BITMAP)
            {
                for (auto x = 0u; x < width; ++x)
                {
                    destination[4 * x + 0] = source[4 * x + FI_RGBA_RED];
                    destination[4 * x + 1] = source[4 * x + FI_RGBA_GREEN];
                    destination[4 * x + 2] = source[4 * x + FI_RGBA_BLUE];
                    destination[4 * x + 3] = source[4 * x + FI_RGBA_ALPHA];
                }
            }
            else if (type == FIT_FLOAT)
            {
                const auto input = reinterpret_cast<const float*>(source);
                auto output = reinterpret_cast<float*>(destination);
                for (auto x = 0u; x < width; ++x)
                {
                    output[3 * x + 0] = input[x];
                    output[3 * x + 1] = input[x];
                    output[3 * x + 2] = input[x];
                }
            }
            else
            {
                const auto components = type == FIT_RGBAF ? 4u : 3u;
                std::memcpy(destination, source, width * components * sizeof(float));
            }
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
        const auto sentry = FreeImageSentry();
        free_image_error.clear();
        const auto size = get_size();
        auto bitmap = std::unique_ptr<FIBITMAP, decltype(&FreeImage_Unload)>(
            FreeImage_AllocateT(FIT_BITMAP, size.x, size.y, 32), FreeImage_Unload);
        if (!bitmap)
        {
            throw std::runtime_error("Failed to allocate output image");
        }
        for (auto y = 0u; y < size.y; ++y)
        {
            auto row = FreeImage_GetScanLine(bitmap.get(), size.y - 1 - y);
            for (auto x = 0u; x < size.x; ++x)
            {
                const auto color = glm::clamp(get_pixel({x, y}), 0.0f, 1.0f) * 255.0f;
                row[4 * x + FI_RGBA_RED]   = static_cast<BYTE>(std::round(color.r));
                row[4 * x + FI_RGBA_GREEN] = static_cast<BYTE>(std::round(color.g));
                row[4 * x + FI_RGBA_BLUE]  = static_cast<BYTE>(std::round(color.b));
                row[4 * x + FI_RGBA_ALPHA] = static_cast<BYTE>(std::round(color.a));
            }
        }
#ifdef _WIN32
        const auto format = FreeImage_GetFIFFromFilenameU(path.c_str());
        const auto success = FreeImage_SaveU(format, bitmap.get(), path.c_str());
#else
        const auto format = FreeImage_GetFIFFromFilename(path.c_str());
        const auto success = FreeImage_Save(format, bitmap.get(), path.c_str());
#endif
        if (!success)
        {
            throw std::runtime_error("Failed to save '" + path.string() + "': " + free_image_error);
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
