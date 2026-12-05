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

#include "Texture.h"

#include <algorithm>
#include <bit>
#include <cassert>
#include <utility>

namespace glow
{
    std::pair<GLint, GLint> texture_filters(Texture::Filter filter)
    {
        using enum Texture::Filter;
        switch (filter)
        {
        case NEAREST:
            return {GL_NEAREST, GL_NEAREST};
        case LINEAR:
            return {GL_LINEAR, GL_LINEAR};
        case LINEAR_MIPMAP:
            return {GL_LINEAR, GL_LINEAR_MIPMAP_NEAREST};
        case NEAREST_MIPMAP:
            return {GL_NEAREST, GL_LINEAR_MIPMAP_NEAREST};
        default:
            std::unreachable();
        }
    }

    std::pair<GLenum, GLenum> texture_pixel_format(Texture::Format format)
    {
        using enum Texture::Format;
        switch (format)
        {
        case R8:
            return {GL_RED, GL_UNSIGNED_BYTE};
        case R8_SNORM:
            return {GL_RED, GL_BYTE};
        case R16:
            return {GL_RED, GL_UNSIGNED_SHORT};
        case R16_SNORM:
            return {GL_RED, GL_SHORT};
        case RG8:
            return {GL_RG, GL_UNSIGNED_BYTE};
        case RG8_SNORM:
            return {GL_RG, GL_BYTE};
        case RG16:
            return {GL_RG, GL_UNSIGNED_SHORT};
        case RG16_SNORM:
            return {GL_RG, GL_SHORT};
        case RGB8:
        case SRGB8:
            return {GL_RGB, GL_UNSIGNED_BYTE};
        case RGB8_SNORM:
            return {GL_RGB, GL_BYTE};
        case RGB16:
            return {GL_RGB, GL_UNSIGNED_SHORT};
        case RGB16_SNORM:
            return {GL_RGB, GL_SHORT};
        case RGBA8:
        case SRGB8_ALPHA8:
            return {GL_RGBA, GL_UNSIGNED_BYTE};
        case RGBA8_SNORM:
            return {GL_RGBA, GL_BYTE};
        case RGBA16:
            return {GL_RGBA, GL_UNSIGNED_SHORT};
        case RGBA16_SNORM:
            return {GL_RGBA, GL_SHORT};
        case RGB10_A2:
            return {GL_RGBA, GL_UNSIGNED_INT_2_10_10_10_REV};
        case RGB10_A2UI:
            return {GL_RGBA_INTEGER, GL_UNSIGNED_INT_2_10_10_10_REV};
        case R16F:
            return {GL_RED, GL_HALF_FLOAT};
        case RG16F:
            return {GL_RG, GL_HALF_FLOAT};
        case RGB16F:
            return {GL_RGB, GL_HALF_FLOAT};
        case RGBA16F:
            return {GL_RGBA, GL_HALF_FLOAT};
        case R32F:
            return {GL_RED, GL_FLOAT};
        case RG32F:
            return {GL_RG, GL_FLOAT};
        case RGB32F:
            return {GL_RGB, GL_FLOAT};
        case RGBA32F:
            return {GL_RGBA, GL_FLOAT};
        case R11F_G11F_B10F:
            return {GL_RGB, GL_UNSIGNED_INT_10F_11F_11F_REV};
        case RGB9_E5:
            return {GL_RGB, GL_UNSIGNED_INT_5_9_9_9_REV};
        case R8I:
            return {GL_RED_INTEGER, GL_BYTE};
        case R8UI:
            return {GL_RED_INTEGER, GL_UNSIGNED_BYTE};
        case R16I:
            return {GL_RED_INTEGER, GL_SHORT};
        case R16UI:
            return {GL_RED_INTEGER, GL_UNSIGNED_SHORT};
        case R32I:
            return {GL_RED_INTEGER, GL_INT};
        case R32UI:
            return {GL_RED_INTEGER, GL_UNSIGNED_INT};
        case RG8I:
            return {GL_RG_INTEGER, GL_BYTE};
        case RG8UI:
            return {GL_RG_INTEGER, GL_UNSIGNED_BYTE};
        case RG16I:
            return {GL_RG_INTEGER, GL_SHORT};
        case RG16UI:
            return {GL_RG_INTEGER, GL_UNSIGNED_SHORT};
        case RG32I:
            return {GL_RG_INTEGER, GL_INT};
        case RG32UI:
            return {GL_RG_INTEGER, GL_UNSIGNED_INT};
        case RGB8I:
            return {GL_RGB_INTEGER, GL_BYTE};
        case RGB8UI:
            return {GL_RGB_INTEGER, GL_UNSIGNED_BYTE};
        case RGB16I:
            return {GL_RGB_INTEGER, GL_SHORT};
        case RGB16UI:
            return {GL_RGB_INTEGER, GL_UNSIGNED_SHORT};
        case RGB32I:
            return {GL_RGB_INTEGER, GL_INT};
        case RGB32UI:
            return {GL_RGB_INTEGER, GL_UNSIGNED_INT};
        case RGBA8I:
            return {GL_RGBA_INTEGER, GL_BYTE};
        case RGBA8UI:
            return {GL_RGBA_INTEGER, GL_UNSIGNED_BYTE};
        case RGBA16I:
            return {GL_RGBA_INTEGER, GL_SHORT};
        case RGBA16UI:
            return {GL_RGBA_INTEGER, GL_UNSIGNED_SHORT};
        case RGBA32I:
            return {GL_RGBA_INTEGER, GL_INT};
        case RGBA32UI:
            return {GL_RGBA_INTEGER, GL_UNSIGNED_INT};
        case STENCIL_INDEX8:
            return {GL_STENCIL_INDEX, GL_UNSIGNED_BYTE};
        default:
            std::unreachable();
        }
    }

    glm::uvec3 texture_size(Texture::Type type, glm::uvec3 size)
    {
        using enum Texture::Type;
        switch (type)
        {
        case TEXTURE1D:
            return {size.x, 1, 1};
        case TEXTURE2D:
            return {size.x, size.y, 1};
        case CUBE_MAP:
            return {size.x, size.y, 6};
        case TEXTURE3D:
            return size;
        default:
            std::unreachable();
        }
    }

    GLsizei mipmap_levels(Texture::Type type, glm::uvec3 size)
    {
        using enum Texture::Type;
        switch (type)
        {
        case TEXTURE1D:
            return std::bit_width(size.x);
        case TEXTURE3D:
            return std::bit_width(std::max({size.x, size.y, size.z}));
        case TEXTURE2D:
        case CUBE_MAP:
            return std::bit_width(std::max(size.x, size.y));
        default:
            std::unreachable();
        }
    }

    Texture::Texture(const Specs& specs)
    : Texture()
    {
        type    = specs.type;
        format  = specs.format;
        size    = texture_size(type, specs.size);
        levels  = 1;

        const auto mipmapped = specs.filter == Filter::LINEAR_MIPMAP ||
                               specs.filter == Filter::NEAREST_MIPMAP;
        auto base_pixels      = specs.pixels != nullptr;
        auto explicit_mipmaps = false;

        if (mipmapped)
        {
            levels = mipmap_levels(type, size);
        }

        for (const auto& image : specs.uploads)
        {
            levels            = std::max(levels, image.level + 1);
            base_pixels      |= image.level == 0;
            explicit_mipmaps |= image.level > 0;
        }

        glCreateTextures(std::to_underlying(type), 1, &glid);

        switch (type)
        {
        case Type::TEXTURE1D:
            glTextureStorage1D(glid, levels, std::to_underlying(format), size.x);
            break;
        case Type::TEXTURE2D:
        case Type::CUBE_MAP:
            glTextureStorage2D(glid, levels, std::to_underlying(format), size.x, size.y);
            break;
        case Type::TEXTURE3D:
            glTextureStorage3D(glid, levels, std::to_underlying(format),
                               size.x, size.y, size.z);
            break;
        default:
            std::unreachable();
        }

        if (!specs.label.empty())
        {
            glObjectLabel(GL_TEXTURE, glid,
                          static_cast<GLsizei>(specs.label.size()), specs.label.data());
        }

        glTextureParameteri(glid, GL_TEXTURE_BASE_LEVEL, 0);
        glTextureParameteri(glid, GL_TEXTURE_MAX_LEVEL, levels - 1);

        const auto [mag_filter, min_filter] = texture_filters(specs.filter);
        glTextureParameteri(glid, GL_TEXTURE_MIN_FILTER, min_filter);
        glTextureParameteri(glid, GL_TEXTURE_MAG_FILTER, mag_filter);

        glTextureParameteri(glid, GL_TEXTURE_WRAP_S, std::to_underlying(specs.wrap));
        glTextureParameteri(glid, GL_TEXTURE_WRAP_T, std::to_underlying(specs.wrap));
        glTextureParameteri(glid, GL_TEXTURE_WRAP_R, std::to_underlying(specs.wrap));
        glTextureParameterf(glid, GL_TEXTURE_MAX_ANISOTROPY, specs.anisotropy);

        if (specs.pixels != nullptr)
        {
            upload({.pixels = specs.pixels});
        }

        for (const auto& image : specs.uploads)
        {
            upload(image);
        }

        if (mipmapped && base_pixels && !explicit_mipmaps)
        {
            generate_mipmaps();
        }
    }

    Texture::~Texture()
    {
        release();
    }

    Texture::Texture(Texture&& other) noexcept
    : glid(std::exchange(other.glid, 0)),
      type(std::exchange(other.type, Type::TEXTURE2D)),
      format(std::exchange(other.format, Format::RGBA8)),
      size(std::exchange(other.size, glm::uvec3(0))),
      levels(std::exchange(other.levels, 0))
    {}

    Texture& Texture::operator = (Texture&& other) noexcept
    {
        if (this != &other)
        {
            release();
            glid    = std::exchange(other.glid, 0);
            type    = std::exchange(other.type, Type::TEXTURE2D);
            format  = std::exchange(other.format, Format::RGBA8);
            size    = std::exchange(other.size, glm::uvec3(0));
            levels  = std::exchange(other.levels, 0);
        }
        return *this;
    }

    GLuint Texture::get_handle() const noexcept
    {
        return glid;
    }

    glm::uvec3 Texture::get_size() const noexcept
    {
        return size;
    }

    GLsizei Texture::get_mipmap_levels() const noexcept
    {
        return levels;
    }

    void Texture::generate_mipmaps() const noexcept
    {
        assert(glid != 0);
        glGenerateTextureMipmap(glid);
    }

    void Texture::bind(GLuint unit) const noexcept
    {
        assert(glid != 0);
        glBindTextureUnit(unit, glid);
    }

    void Texture::upload(const Upload& upload) const
    {
        assert(glid != 0);
        const auto extent = texture_size(type, glm::max(size >> static_cast<GLuint>(upload.level), glm::uvec3(1)));
        const auto [pixel_format, pixel_type] = texture_pixel_format(format);
        switch (type)
        {
        case Type::TEXTURE1D:
            glTextureSubImage1D(glid, upload.level, 0, extent.x, pixel_format, pixel_type, upload.pixels);
            break;
        case Type::TEXTURE2D:
            glTextureSubImage2D(glid, upload.level, 0, 0, extent.x, extent.y, pixel_format, pixel_type, upload.pixels);
            break;
        case Type::TEXTURE3D:
            glTextureSubImage3D(glid, upload.level, 0, 0, 0, extent.x, extent.y, extent.z, pixel_format, pixel_type, upload.pixels);
            break;
        case Type::CUBE_MAP:
        {
            const auto first_face = upload.face ? std::to_underlying(*upload.face) : 0;
            const auto face_count = upload.face ? 1 : 6;
            glTextureSubImage3D(glid, upload.level, 0, 0, first_face, extent.x, extent.y, face_count, pixel_format, pixel_type, upload.pixels);
            break;
        }
        default:
            std::unreachable();
        }
    }

    void Texture::release() noexcept
    {
        if (glid != 0)
        {
            glDeleteTextures(1, &glid);
            glid    = 0;
            type    = Type::TEXTURE2D;
            format  = Format::RGBA8;
            size    = glm::uvec3(0);
            levels  = 0;
        }
    }
}
