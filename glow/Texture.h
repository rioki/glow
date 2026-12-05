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
#include "config.h"

#include <optional>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "opengl.h"

namespace glow
{
    //! Owning, move-only OpenGL 4.6 texture with immutable storage.
    //!
    //! Construction allocates storage, configures sampling, and uploads any
    //! supplied pixels before returning. Source pixels match the storage format:
    //! 8-/16-bit components use matching byte/short types, 16F uses half floats,
    //! 32F uses floats, and packed formats use matching packed words. sRGB input
    //! is encoded bytes. Depth/depth-stencil storage is allocated without pixels.
    //! No data validation is performed.
    //!
    //! Supports 1D, 2D, 3D, and cube-map textures. Storage dimensions, format,
    //! and sampling parameters are fixed at construction; there is no public
    //! pixel-update or sampling-update API. Immutable storage does not prevent
    //! rendering into the texture through a framebuffer.
    //!
    //! Mipmapped filters allocate a complete mip chain. When base pixels are
    //! supplied and no higher levels are supplied explicitly, that chain is
    //! generated automatically. Explicit higher-level uploads are preserved,
    //! not regenerated; the caller must supply any required missing levels.
    //!
    //! All configuration uses direct state access and preserves texture bindings
    //! and the active texture unit. Pixel uploads use the caller's unpack state,
    //! including buffer bindings, alignment, row length, and image height.
    //! Input pointers are not retained. Unsupplied texels remain uninitialized.
    //! In particular, tightly packed rows may require changing unpack alignment
    //! from OpenGL's default of four bytes before construction.
    //!
    //! Loaded functions and a current OpenGL 4.6 context are required when
    //! allocating, using, or releasing resources. Default/moved-from/released
    //! wrappers own nothing and can be destroyed without a context.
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
            XPOS,
            XNEG,
            YPOS,
            YNEG,
            ZPOS,
            ZNEG
        };

        //! Texture target. Unused size axes are ignored during construction.
        enum class Type : GLenum
        {
            TEXTURE1D = GL_TEXTURE_1D,
            TEXTURE2D = GL_TEXTURE_2D,
            TEXTURE3D = GL_TEXTURE_3D,
            CUBE_MAP  = GL_TEXTURE_CUBE_MAP
        };

        //! Sized GPU storage formats; also determine the source pixel representation.
        //!
        //! R/RG/RGB/RGBA determine source channel count and order. Unsuffixed
        //! 8-/16-bit formats use unsigned normalized components; SNORM uses
        //! signed components. I/UI formats preserve signed/unsigned integers
        //! and require matching integer samplers and Filter::NEAREST.
        //! F formats use half- or single-precision floating-point components.
        //!
        //! RGB10_A2 and RGB10_A2UI use a 32-bit 2/10/10/10 reversed word;
        //! R11F_G11F_B10F uses a 32-bit 10F/11F/11F reversed word, and RGB9_E5
        //! uses a 32-bit 5/9/9/9 reversed word, matching the corresponding
        //! OpenGL packed-pixel types. STENCIL_INDEX8 uses unsigned bytes.
        //! DEPTH_COMPONENT* and DEPTH*_STENCIL* formats are storage-only:
        //! construct them with Specs::pixels == nullptr and no uploads.
        enum class Format : GLenum
        {
            R8                                          = GL_R8,
            R8_SNORM                                    = GL_R8_SNORM,
            R16                                         = GL_R16,
            R16_SNORM                                   = GL_R16_SNORM,
            RG8                                         = GL_RG8,
            RG8_SNORM                                   = GL_RG8_SNORM,
            RG16                                        = GL_RG16,
            RG16_SNORM                                  = GL_RG16_SNORM,
            RGB8                                        = GL_RGB8,
            RGB8_SNORM                                  = GL_RGB8_SNORM,
            RGB16                                       = GL_RGB16,
            RGB16_SNORM                                 = GL_RGB16_SNORM,
            RGBA8                                       = GL_RGBA8,
            RGBA8_SNORM                                 = GL_RGBA8_SNORM,
            RGBA16                                      = GL_RGBA16,
            RGBA16_SNORM                                = GL_RGBA16_SNORM,
            RGB10_A2                                    = GL_RGB10_A2,
            RGB10_A2UI                                  = GL_RGB10_A2UI,
            SRGB8                                       = GL_SRGB8,
            SRGB8_ALPHA8                                = GL_SRGB8_ALPHA8,
            R16F                                        = GL_R16F,
            RG16F                                       = GL_RG16F,
            RGB16F                                      = GL_RGB16F,
            RGBA16F                                     = GL_RGBA16F,
            R32F                                        = GL_R32F,
            RG32F                                       = GL_RG32F,
            RGB32F                                      = GL_RGB32F,
            RGBA32F                                     = GL_RGBA32F,
            R11F_G11F_B10F                              = GL_R11F_G11F_B10F,
            RGB9_E5                                     = GL_RGB9_E5,
            R8I                                         = GL_R8I,
            R8UI                                        = GL_R8UI,
            R16I                                        = GL_R16I,
            R16UI                                       = GL_R16UI,
            R32I                                        = GL_R32I,
            R32UI                                       = GL_R32UI,
            RG8I                                        = GL_RG8I,
            RG8UI                                       = GL_RG8UI,
            RG16I                                       = GL_RG16I,
            RG16UI                                      = GL_RG16UI,
            RG32I                                       = GL_RG32I,
            RG32UI                                      = GL_RG32UI,
            RGB8I                                       = GL_RGB8I,
            RGB8UI                                      = GL_RGB8UI,
            RGB16I                                      = GL_RGB16I,
            RGB16UI                                     = GL_RGB16UI,
            RGB32I                                      = GL_RGB32I,
            RGB32UI                                     = GL_RGB32UI,
            RGBA8I                                      = GL_RGBA8I,
            RGBA8UI                                     = GL_RGBA8UI,
            RGBA16I                                     = GL_RGBA16I,
            RGBA16UI                                    = GL_RGBA16UI,
            RGBA32I                                     = GL_RGBA32I,
            RGBA32UI                                    = GL_RGBA32UI,
            DEPTH_COMPONENT16                           = GL_DEPTH_COMPONENT16,
            DEPTH_COMPONENT24                           = GL_DEPTH_COMPONENT24,
            DEPTH_COMPONENT32F                          = GL_DEPTH_COMPONENT32F,
            DEPTH24_STENCIL8                            = GL_DEPTH24_STENCIL8,
            DEPTH32F_STENCIL8                           = GL_DEPTH32F_STENCIL8,
            STENCIL_INDEX8                              = GL_STENCIL_INDEX8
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
            //! Zero-based mip level. Each spatial axis shrinks by powers of two,
            //! with a minimum extent of one; cube-face count does not shrink.
            GLint                   level  = 0;
            //! Cube maps only; absent uploads all six faces in CubeFace order.
            //! Present selects one face; ignored for non-cube textures.
            std::optional<CubeFace> face;
            //! Client pixels or unpack-buffer offset. To leave storage
            //! uninitialized, omit the upload rather than supplying a null pointer.
            const void*             pixels = nullptr;
        };

        //! Complete texture construction description.
        //! The caller supplies valid dimensions, matching pixel storage, legal
        //! mip levels, and parameters supported by the current OpenGL context.
        struct Specs
        {
            //! OpenGL object label; an empty string leaves it unlabeled.
            std::string         label      = {};
            //! Target used for immutable storage allocation and sampler binding.
            Type                type       = Type::TEXTURE2D;
            //! GPU storage and source-pixel representation.
            Format              format     = Format::RGBA8;
            //! Base-level width/height/depth. For 1D, only x is used; for 2D,
            //! x/y are used. Cube maps require square x/y and force z to six.
            //! Unused axes are recorded as one by get_size().
            glm::uvec3          size       = glm::uvec3(1);
            //! Combined sampling filter. Integer formats require Filter::NEAREST.
            Filter              filter     = Filter::LINEAR;
            Wrap                wrap       = Wrap::CLAMP; //!< All axes; clamps to edge.
            //! Anisotropic filtering ratio, from one to the implementation limit.
            //! One disables anisotropic filtering; this value is not clamped.
            GLfloat             anisotropy = 1.0f;
            //! Optional matching-format base-level pixels covering the whole texture.
            //! Use uploads for separate faces, mip levels, or PBO offset zero.
            //! Depth/depth-stencil textures require nullptr and no uploads.
            const void*         pixels     = nullptr;
            //! Additional complete mip-level or cube-face data.
            //! Any explicit level greater than zero suppresses automatic generation.
            //! Otherwise a mipmapped filter generates from supplied base pixels.
            std::vector<Upload> uploads;
        };

        //! Empty wrapper; does not allocate a texture.
        Texture() = default;

        //! Allocate and initialize a complete texture without binding it.
        //!
        //! @param specs storage, fixed sampling parameters, and optional initial pixels
        //!
        //! Base pixels are uploaded first, then explicit uploads, followed by
        //! automatic mip generation when needed. No pointers or references to
        //! specs are retained. The input data may be released after this returns.
        explicit Texture(const Specs& specs);

        //! Release the owned texture, if any.
        ~Texture();

        //! Transfer ownership and metadata; leave other empty.
        Texture(Texture&& other) noexcept;

        //! Release the current texture and take ownership from other.
        //! Leaves other empty unless assigning to itself.
        //! @return this wrapper
        Texture& operator = (Texture&& other) noexcept;

        //! Borrow the native OpenGL name for framebuffer attachment or integration.
        //! Returns zero for empty, moved-from, or released wrappers. Ownership
        //! remains with this wrapper; do not delete the returned name separately.
        GLuint     get_handle() const noexcept;

        //! Recorded base-level dimensions, without querying OpenGL.
        //! Cube maps report (width, height, 6); unused axes are one for 1D/2D.
        //! Empty, moved-from, and released wrappers report (0, 0, 0).
        glm::uvec3 get_size() const noexcept;

        //! Allocated level count, derived from dimensions, filter, and uploads.
        //! Mipmapped filters allocate 1 + floor(log2(largest spatial dimension))
        //! levels. Otherwise one level is allocated, extended to include any
        //! explicit mip uploads. Cube faces are not a spatial dimension.
        //! This reports allocated storage, not initialized contents or the
        //! GL_TEXTURE_MAX_LEVEL index. Empty wrappers report zero.
        GLsizei    get_mipmap_levels() const noexcept;

        //! Regenerate allocated mip levels from the current base-level contents.
        //!
        //! Useful after rendering into the base level; initialize all six base
        //! faces of a cube map before calling. Replaces existing lower-level
        //! contents, including explicitly uploaded or prefiltered mip levels.
        //! Does not allocate storage, change sampling parameters, or bind textures.
        //! A texture with only one allocated level has no lower levels to generate.
        //! @pre This wrapper owns a texture with a format supporting mip generation,
        //!      and a compatible OpenGL context is current.
        void generate_mipmaps() const noexcept;

        //! Bind to a zero-based sampler unit without changing the active unit.
        //!
        //! @param unit texture-unit index, not GL_TEXTURE0 + index
        //! @pre This wrapper owns a texture.
        //!
        //! Replaces that unit's binding for this target and leaves it bound.
        //! Does not set a shader sampler uniform; that uniform must refer to
        //! the same unit. Context::draw() assigns units for named textures.
        void bind(GLuint unit) const noexcept;

        //! Delete the texture and reset metadata. Safe to call repeatedly.
        //! Leaves get_handle(), get_size(), and get_mipmap_levels() at zero.
        //! A released wrapper must receive another texture by move assignment
        //! before it can be bound again. A current context is needed only if
        //! this wrapper still owns a texture.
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
