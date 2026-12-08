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

#include <map>
#include <memory>
#include <string>
#include <variant>

#include "Texture.h"

namespace glow
{
    //! An offscreen render target with replaceable texture attachments.
    //!
    //! Attachments can use existing textures or create new ones from Texture::Specs.
    //! Construction and attachment changes preserve framebuffer bindings.
    //! Framebuffer completeness is not checked.
    //!
    //! @code
    //! auto target = glow::FrameBuffer({
    //!     .label = "Offscreen",
    //!     .colors = {{0, {glow::Texture::Specs{.size = {128, 128, 1}}}}}
    //! });
    //! auto color = target.get_color_texture();
    //! @endcode
    //!
    //! @see Context::create_frame_buffer()
    //! @see Context::Pass::target
    class GLOW_API FrameBuffer
    {
    public:
        //! Absent selects a whole mip image; CubeFace selects a cube face and
        //! int selects a 3D slice. Whole cube/3D images are layered attachments.
        using Layer = std::variant<std::monostate, Texture::CubeFace, int>;

        //! Initial attachment. A Texture::Specs creates a new texture; a shared
        //! pointer reuses existing storage. Null pointers mean no attachment.
        struct Attachment
        {
            std::variant<std::shared_ptr<Texture>, Texture::Specs> texture;   //!< Existing texture or specifications for new storage; null detaches.
            int                                                   level = 0; //!< Zero-based mip level to attach.
            Layer                                                 layer;     //!< Cube face, 3D slice, or the whole mip image when absent.
        };

        //! Initial attachments; use depth_stencil or separate depth/stencil entries.
        struct Specs
        {
            std::string                  label; //!< OpenGL object label; empty leaves the framebuffer unlabeled.
            //! Color attachment indices also select fragment-output locations.
            //! Missing indices are disabled; the first color is the read buffer.
            std::map<unsigned int, Attachment> colors;
            Attachment                   depth;         //!< Separate depth attachment; omit when using depth_stencil.
            Attachment                   stencil;       //!< Separate stencil attachment; omit when using depth_stencil.
            Attachment                   depth_stencil; //!< Combined depth/stencil attachment; omit when using separate entries.
        };

        //! Create an empty framebuffer.
        FrameBuffer() = default;

        //! Create a framebuffer with the specified attachments without binding it.
        //! Depth-only/stencil-only configurations disable color draw/read buffers.
        explicit FrameBuffer(const Specs& specs);

        //! Destroy the framebuffer.
        ~FrameBuffer();

        //! Move construct a framebuffer.
        FrameBuffer(FrameBuffer&& other) noexcept;
        //! Move assign a framebuffer.
        FrameBuffer& operator = (FrameBuffer&& other) noexcept;

        //! Get the native OpenGL framebuffer name, or zero for an empty framebuffer.
        unsigned int get_handle() const noexcept;
        //! Effective width/height: the minimum mip dimensions of all attachments.
        //! Framebuffers without attachments report (0, 0).
        glm::uvec2 get_size() const noexcept;

        //! Get an attached texture, or nullptr if that attachment is absent.
        //! A combined depth/stencil attachment is returned by both depth and
        //! stencil getters.
        //! @{
        std::shared_ptr<Texture> get_color_texture(unsigned int slot = 0) const;
        std::shared_ptr<Texture> get_depth_texture() const;
        std::shared_ptr<Texture> get_stencil_texture() const;
        //! @}

        //! Replace an attachment, or detach it with nullptr.
        //! Layer selects a cube face or 3D slice; omit it for the whole mip image.
        //! Size and color routing update automatically, but the viewport is unchanged.
        //! @{
        void attach(unsigned int slot, std::shared_ptr<Texture> texture, int level = 0, Layer layer = {});
        void attach_depth(std::shared_ptr<Texture> texture, int level = 0, Layer layer = {});
        void attach_stencil(std::shared_ptr<Texture> texture, int level = 0, Layer layer = {});
        void attach_depth_stencil(std::shared_ptr<Texture> texture, int level = 0, Layer layer = {});
        //! @}

        //! Bind for drawing and reading; does not change the viewport.
        void bind() const noexcept;

        //! Release the framebuffer, leaving it empty; shared textures remain usable.
        void release() noexcept;

    private:
        struct BoundAttachment
        {
            std::shared_ptr<Texture> texture;
            int                      level = 0;
            Layer                    layer;
        };

        void set_attachment(unsigned int point, std::shared_ptr<Texture> texture, int level, Layer layer);
        std::shared_ptr<Texture> get_texture(unsigned int point) const;
        void update_size();
        void update_buffers();

        unsigned int                     glid = 0;
        glm::uvec2                       size = glm::uvec2(0);
        std::map<unsigned int, BoundAttachment> attachments;

        FrameBuffer(const FrameBuffer&) = delete;
        FrameBuffer& operator = (const FrameBuffer&) = delete;
    };
}
