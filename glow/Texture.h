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
#include <glow/config.h>

#include <optional>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "opengl.h"

namespace glow
{
    //! A 1D, 2D, 3D, or cube-map texture with fixed storage and sampling parameters.
    //!
    //! Initial pixels are optional; textures can also be rendered into through
    //! a FrameBuffer. Unsupplied texels are uninitialized.
    //!
    //! Mipmapped filters allocate a complete mip chain. When base pixels are
    //! supplied and no higher levels are supplied explicitly, that chain is
    //! generated automatically. Supplying any higher level disables automatic
    //! generation, so all levels needed for sampling must then be supplied.
    //! For automatic cube-map mip generation, supply all six base faces.
    //!
    //! Construction preserves texture bindings and the active texture unit.
    //! Uploads use the current OpenGL pixel-unpack state, including buffer
    //! bindings and row alignment. Tightly packed rows may require an unpack
    //! alignment of one rather than OpenGL's default of four.
    //!
    //! @code
    //! const auto pixel = glm::u8vec4(255, 128, 0, 255);
    //! auto texture = glow::Texture(glow::Texture::Specs{
    //!     .label = "Color",
    //!     .pixels = &pixel
    //! });
    //! texture.bind(0);
    //! @endcode
    //!
    //! @see Context::upload_texture()
    class GLOW_API Texture
    {
    public:
        //! Cube-map faces, in OpenGL layer order.
        enum class CubeFace
        {
            XPOS, //!< Positive X face, layer 0.
            XNEG, //!< Negative X face, layer 1.
            YPOS, //!< Positive Y face, layer 2.
            YNEG, //!< Negative Y face, layer 3.
            ZPOS, //!< Positive Z face, layer 4.
            ZNEG  //!< Negative Z face, layer 5.
        };

        //! Texture target. Unused size axes are ignored during construction.
        enum class Type : GLenum
        {
            TEXTURE1D = GL_TEXTURE_1D,       //!< One-dimensional image; uses size.x.
            TEXTURE2D = GL_TEXTURE_2D,       //!< Two-dimensional image; uses size.x/y.
            TEXTURE3D = GL_TEXTURE_3D,       //!< Volume image; uses all three size axes.
            CUBE_MAP  = GL_TEXTURE_CUBE_MAP  //!< Six square faces; size.x/y must match.
        };

        //! Sized GPU storage formats; also determine the source pixel representation.
        //!
        //! R/RG/RGB/RGBA determine source channel count and order. Unsuffixed
        //! 8-/16-bit formats use unsigned normalized components; SNORM uses
        //! signed components. I/UI formats preserve signed/unsigned integers
        //! and require matching integer samplers and Filter::NEAREST.
        //! 16F source components are half floats and 32F components are floats.
        //! sRGB formats take sRGB-encoded unsigned bytes.
        //!
        //! RGB10_A2 and RGB10_A2UI use a 32-bit 2/10/10/10 reversed word;
        //! R11F_G11F_B10F uses a 32-bit 10F/11F/11F reversed word, and RGB9_E5
        //! uses a 32-bit 5/9/9/9 reversed word, matching the corresponding
        //! OpenGL packed-pixel types. STENCIL_INDEX8 uses unsigned bytes.
        //! DEPTH_COMPONENT* and DEPTH*_STENCIL* formats are storage-only:
        //! construct them with Specs::pixels == nullptr and no uploads.
        enum class Format : GLenum
        {
            R8                                          = GL_R8,                //!< One unsigned normalized 8-bit channel.
            R8_SNORM                                    = GL_R8_SNORM,          //!< One signed normalized 8-bit channel.
            R16                                         = GL_R16,               //!< One unsigned normalized 16-bit channel.
            R16_SNORM                                   = GL_R16_SNORM,         //!< One signed normalized 16-bit channel.
            RG8                                         = GL_RG8,               //!< Two unsigned normalized 8-bit channels.
            RG8_SNORM                                   = GL_RG8_SNORM,         //!< Two signed normalized 8-bit channels.
            RG16                                        = GL_RG16,              //!< Two unsigned normalized 16-bit channels.
            RG16_SNORM                                  = GL_RG16_SNORM,        //!< Two signed normalized 16-bit channels.
            RGB8                                        = GL_RGB8,              //!< Three unsigned normalized 8-bit channels.
            RGB8_SNORM                                  = GL_RGB8_SNORM,        //!< Three signed normalized 8-bit channels.
            RGB16                                       = GL_RGB16,             //!< Three unsigned normalized 16-bit channels.
            RGB16_SNORM                                 = GL_RGB16_SNORM,       //!< Three signed normalized 16-bit channels.
            RGBA8                                       = GL_RGBA8,             //!< Four unsigned normalized 8-bit channels.
            RGBA8_SNORM                                 = GL_RGBA8_SNORM,       //!< Four signed normalized 8-bit channels.
            RGBA16                                      = GL_RGBA16,            //!< Four unsigned normalized 16-bit channels.
            RGBA16_SNORM                                = GL_RGBA16_SNORM,      //!< Four signed normalized 16-bit channels.
            RGB10_A2                                    = GL_RGB10_A2,          //!< Packed normalized 10-bit RGB and 2-bit alpha.
            RGB10_A2UI                                  = GL_RGB10_A2UI,        //!< Packed unsigned integer 10-bit RGB and 2-bit alpha.
            SRGB8                                       = GL_SRGB8,             //!< Three sRGB-encoded 8-bit channels; sampling decodes to linear.
            SRGB8_ALPHA8                                = GL_SRGB8_ALPHA8,      //!< sRGB-encoded 8-bit RGB with linear normalized 8-bit alpha.
            R16F                                        = GL_R16F,              //!< One 16-bit floating-point channel.
            RG16F                                       = GL_RG16F,             //!< Two 16-bit floating-point channels.
            RGB16F                                      = GL_RGB16F,            //!< Three 16-bit floating-point channels.
            RGBA16F                                     = GL_RGBA16F,           //!< Four 16-bit floating-point channels.
            R32F                                        = GL_R32F,              //!< One 32-bit floating-point channel.
            RG32F                                       = GL_RG32F,             //!< Two 32-bit floating-point channels.
            RGB32F                                      = GL_RGB32F,            //!< Three 32-bit floating-point channels.
            RGBA32F                                     = GL_RGBA32F,           //!< Four 32-bit floating-point channels.
            R11F_G11F_B10F                              = GL_R11F_G11F_B10F,    //!< Packed unsigned floating-point RGB with 11/11/10 bits.
            RGB9_E5                                     = GL_RGB9_E5,           //!< Packed RGB with 9-bit mantissas and a shared 5-bit exponent.
            R8I                                         = GL_R8I,               //!< One signed 8-bit integer channel.
            R8UI                                        = GL_R8UI,              //!< One unsigned 8-bit integer channel.
            R16I                                        = GL_R16I,              //!< One signed 16-bit integer channel.
            R16UI                                       = GL_R16UI,             //!< One unsigned 16-bit integer channel.
            R32I                                        = GL_R32I,              //!< One signed 32-bit integer channel.
            R32UI                                       = GL_R32UI,             //!< One unsigned 32-bit integer channel.
            RG8I                                        = GL_RG8I,              //!< Two signed 8-bit integer channels.
            RG8UI                                       = GL_RG8UI,             //!< Two unsigned 8-bit integer channels.
            RG16I                                       = GL_RG16I,             //!< Two signed 16-bit integer channels.
            RG16UI                                      = GL_RG16UI,            //!< Two unsigned 16-bit integer channels.
            RG32I                                       = GL_RG32I,             //!< Two signed 32-bit integer channels.
            RG32UI                                      = GL_RG32UI,            //!< Two unsigned 32-bit integer channels.
            RGB8I                                       = GL_RGB8I,             //!< Three signed 8-bit integer channels.
            RGB8UI                                      = GL_RGB8UI,            //!< Three unsigned 8-bit integer channels.
            RGB16I                                      = GL_RGB16I,            //!< Three signed 16-bit integer channels.
            RGB16UI                                     = GL_RGB16UI,           //!< Three unsigned 16-bit integer channels.
            RGB32I                                      = GL_RGB32I,            //!< Three signed 32-bit integer channels.
            RGB32UI                                     = GL_RGB32UI,           //!< Three unsigned 32-bit integer channels.
            RGBA8I                                      = GL_RGBA8I,            //!< Four signed 8-bit integer channels.
            RGBA8UI                                     = GL_RGBA8UI,           //!< Four unsigned 8-bit integer channels.
            RGBA16I                                     = GL_RGBA16I,           //!< Four signed 16-bit integer channels.
            RGBA16UI                                    = GL_RGBA16UI,          //!< Four unsigned 16-bit integer channels.
            RGBA32I                                     = GL_RGBA32I,           //!< Four signed 32-bit integer channels.
            RGBA32UI                                    = GL_RGBA32UI,          //!< Four unsigned 32-bit integer channels.
            DEPTH_COMPONENT16                           = GL_DEPTH_COMPONENT16, //!< Normalized 16-bit depth storage; no initial uploads.
            DEPTH_COMPONENT24                           = GL_DEPTH_COMPONENT24, //!< Normalized 24-bit depth storage; no initial uploads.
            DEPTH_COMPONENT32F                          = GL_DEPTH_COMPONENT32F, //!< Floating-point 32-bit depth storage; no initial uploads.
            DEPTH24_STENCIL8                            = GL_DEPTH24_STENCIL8,  //!< Packed normalized 24-bit depth and 8-bit stencil; no initial uploads.
            DEPTH32F_STENCIL8                           = GL_DEPTH32F_STENCIL8, //!< Floating-point 32-bit depth and 8-bit stencil; no initial uploads.
            STENCIL_INDEX8                              = GL_STENCIL_INDEX8     //!< Unsigned 8-bit stencil storage and source values.
        };

        //! Combined magnification/minification filtering, in that order below.
        //! Both mipmapped modes select the nearest mip level and linearly sample
        //! within that level; they do not interpolate between mip levels.
        enum class Filter
        {
            NEAREST,        //!< Nearest / nearest.
            LINEAR,         //!< Linear / linear.
            LINEAR_MIPMAP,  //!< Linear / linear mipmap nearest.
            NEAREST_MIPMAP  //!< Nearest / linear mipmap nearest; pixel-art downsampling.
        };

        //! Coordinate wrapping, applied identically to S, T, and R.
        enum class Wrap : GLenum
        {
            CLAMP  = GL_CLAMP_TO_EDGE, //!< Clamp coordinates to the texture edge.
            REPEAT = GL_REPEAT         //!< Repeat the texture outside [0, 1].
        };

        //! Initial pixels for a complete mip level or one complete cube face.
        //! Dimensions are derived from texture storage and the mip level.
        //! Representation is determined by Specs::format; no conversion format
        //! is specified separately. Uploads are processed in vector order after
        //! Specs::pixels, so later uploads can replace earlier data.
        //! With an unpack buffer bound, pixels is a byte offset (including zero).
        struct Upload
        {
            GLint                   level  = 0; //!< Zero-based mip level; dimensions derive from the base-level size.
            //! Cube maps only; absent uploads all six faces in CubeFace order.
            //! Present selects one face; ignored for non-cube textures.
            std::optional<CubeFace> face;
            //! Client pixels or unpack-buffer offset. To leave storage
            //! uninitialized, omit the upload rather than supplying a null pointer.
            const void*             pixels = nullptr;
        };

        //! Texture storage, sampling parameters, and optional initial pixels.
        struct Specs
        {
            std::string         label      = {};              //!< OpenGL object label; empty leaves the texture unlabeled.
            Type                type       = Type::TEXTURE2D; //!< Texture target and dimensionality.
            Format              format     = Format::RGBA8;   //!< GPU storage and source-pixel representation.
            //! Base-level width/height/depth. For 1D, only x is used; for 2D,
            //! x/y are used. Cube maps require square x/y and force z to six.
            //! Unused axes are recorded as one by get_size().
            glm::uvec3          size       = glm::uvec3(1);
            Filter              filter     = Filter::LINEAR; //!< Combined sampling filter; integer formats require NEAREST.
            Wrap                wrap       = Wrap::CLAMP; //!< Wrapping for all axes.
            GLfloat             anisotropy = 1.0f; //!< Anisotropy ratio, from one (disabled) to the implementation limit.
            //! Optional matching-format base-level pixels covering the whole texture.
            //! Use uploads for separate faces, mip levels, or PBO offset zero.
            //! Depth/depth-stencil textures require nullptr and no uploads.
            const void*         pixels     = nullptr;
            //! Additional complete mip-level or cube-face data.
            //! Any explicit level greater than zero suppresses automatic generation.
            //! Otherwise a mipmapped filter generates from supplied base pixels.
            std::vector<Upload> uploads;
        };

        //! Create an empty texture.
        Texture() = default;

        //! Create and initialize a texture without binding it.
        //!
        //! The input pixel data may be released after construction.
        explicit Texture(const Specs& specs);

        //! Destroy the texture.
        ~Texture();

        //! Move construct a texture.
        Texture(Texture&& other) noexcept;

        //! Move assign a texture.
        Texture& operator = (Texture&& other) noexcept;

        //! Get the native OpenGL texture name, or zero for an empty texture.
        GLuint     get_handle() const noexcept;

        //! Get the base-level dimensions.
        //! Cube maps report (width, height, 6); unused axes are one for 1D/2D.
        //! Empty textures report (0, 0, 0).
        glm::uvec3 get_size() const noexcept;

        //! Get the number of mip levels, including the base level.
        //! Mipmapped filters provide a full chain; other filters provide enough
        //! levels for explicit uploads, or one if none are supplied.
        //! The count includes uninitialized levels; empty textures report zero.
        GLsizei    get_mipmap_levels() const noexcept;

        //! Regenerate allocated mip levels from the current base-level contents.
        //!
        //! Useful after rendering into the base level. For cube maps, initialize
        //! all six base faces first. Replaces existing higher-level contents,
        //! including explicitly uploaded or prefiltered levels.
        void generate_mipmaps() const noexcept;

        //! Bind to a zero-based sampler unit without changing the active unit.
        //!
        //! @param unit texture-unit index, not GL_TEXTURE0 + index
        //!
        //! Does not set a shader sampler uniform; that uniform must refer to
        //! the same unit. Context::draw() assigns units for named textures.
        void bind(GLuint unit) const noexcept;

        //! Release the texture, leaving an empty texture.
        void release() noexcept;

    private:
        void upload(const Upload& upload) const;

        GLuint     glid    = 0;
        Type       type    = Type::TEXTURE2D;
        Format     format  = Format::RGBA8;
        glm::uvec3 size    = glm::uvec3(0);
        GLsizei    levels  = 0;

        Texture(const Texture&) = delete;
        Texture& operator = (const Texture&) = delete;
    };
}
