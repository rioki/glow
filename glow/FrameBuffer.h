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

#include <map>
#include <memory>
#include <string>
#include <variant>

#include "Texture.h"

namespace glow
{
    //! Owning, move-only OpenGL 4.6 framebuffer with replaceable texture attachments.
    //!
    //! Construction creates or attaches texture storage and configures draw/read
    //! buffers using direct state access, without changing framebuffer bindings.
    //! Texture wrappers are kept alive by shared ownership. Their storage must
    //! remain valid while attached. Replacing an attachment releases only this
    //! framebuffer's reference to its previous texture.
    //!
    //! The caller supplies compatible, renderable attachment formats, valid mip
    //! levels/layers, and a complete framebuffer configuration. No completeness
    //! checks or OpenGL error polling are performed.
    //!
    //! Loaded functions and a current OpenGL 4.6 context are required when
    //! creating, attaching, binding, or releasing resources, including destruction and
    //! move assignment that release an existing framebuffer. Empty wrappers
    //! can be created and destroyed without a context.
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
        //! GLint selects a 3D slice. Whole cube/3D images are layered attachments.
        using Layer = std::variant<std::monostate, Texture::CubeFace, GLint>;

        //! Initial attachment. A Texture::Specs creates a new texture; a shared
        //! pointer reuses existing storage. Null pointers mean no attachment.
        struct Attachment
        {
            std::variant<std::shared_ptr<Texture>, Texture::Specs> texture;
            GLint                                                 level = 0;
            Layer                                                 layer;
        };

        //! Complete initial configuration. Null depth/stencil texture pointers mean
        //! no attachment; use either depth_stencil or separate depth/stencil.
        //! Whole cube/3D mip images are layered; other attachments must be
        //! compatible with that layered configuration or select individual layers.
        struct Specs
        {
            std::string                  label;
            //! Color attachment indices also select fragment-output locations.
            //! Missing indices are disabled; the first color is the read buffer.
            std::map<GLuint, Attachment> colors;
            Attachment                   depth;
            Attachment                   stencil;
            Attachment                   depth_stencil;
        };

        //! Empty wrapper; does not allocate an OpenGL framebuffer.
        FrameBuffer() = default;

        //! Allocate and configure all attachments without binding the framebuffer.
        //! Texture::Specs entries are constructed immediately; shared pointers
        //! reuse existing textures. Construction data is not retained.
        //! Depth-only/stencil-only configurations disable color draw/read buffers.
        explicit FrameBuffer(const Specs& specs);

        //! Release the owned framebuffer and its references to attached textures.
        ~FrameBuffer();

        //! Transfer ownership and attachment references; leave other empty.
        FrameBuffer(FrameBuffer&& other) noexcept;
        //! Release the current framebuffer and take ownership from other.
        //! Leaves other empty unless assigning to itself. Returns this wrapper.
        FrameBuffer& operator = (FrameBuffer&& other) noexcept;

        //! Borrow the native framebuffer name; zero for an empty wrapper.
        GLuint get_handle() const noexcept;
        //! Effective width/height: the minimum mip dimensions of all attachments.
        //! Empty wrappers report (0, 0). Does not query OpenGL.
        glm::uvec2 get_size() const noexcept;

        //! Attached textures, whether created internally or supplied by the caller.
        //! Return nullptr when that point is detached. Returned shared ownership
        //! keeps a texture alive even if its attachment is later replaced.
        //! A combined depth/stencil attachment is returned by both depth and
        //! stencil getters.
        std::shared_ptr<Texture> get_color_texture(GLuint slot = 0) const;
        std::shared_ptr<Texture> get_depth_texture() const;
        std::shared_ptr<Texture> get_stencil_texture() const;

        //! Replace an attachment without binding the framebuffer or reallocating
        //! texture storage. nullptr detaches it. Layer selects a cube face or 3D
        //! slice; omit it for the whole mip image. Size and color routing update
        //! automatically. Change dimensions between Context passes so the next
        //! start_pass() can select the new viewport.
        //! @pre This wrapper owns a framebuffer.
        //! @{
        void attach(GLuint slot, std::shared_ptr<Texture> texture, GLint level = 0, Layer layer = {});
        void attach_depth(std::shared_ptr<Texture> texture, GLint level = 0, Layer layer = {});
        void attach_stencil(std::shared_ptr<Texture> texture, GLint level = 0, Layer layer = {});
        void attach_depth_stencil(std::shared_ptr<Texture> texture, GLint level = 0, Layer layer = {});
        //! @}

        //! Bind for drawing and reading; does not change the viewport.
        //! @pre This wrapper owns a framebuffer.
        void bind() const noexcept;

        //! Delete the framebuffer, drop texture references, and reset its size.
        //! Does not call Texture::release() on attachments. Safe to repeat.
        void release() noexcept;

    private:
        struct BoundAttachment
        {
            std::shared_ptr<Texture> texture;
            GLint                    level = 0;
            Layer                    layer;
        };

        void set_attachment(GLenum point, std::shared_ptr<Texture> texture, GLint level, Layer layer);
        std::shared_ptr<Texture> get_texture(GLenum point) const;
        void update_size();
        void update_buffers();

        GLuint                           glid = 0;
        glm::uvec2                       size = glm::uvec2(0);
        std::map<GLenum, BoundAttachment> attachments;

        FrameBuffer(const FrameBuffer&) = delete;
        FrameBuffer& operator = (const FrameBuffer&) = delete;
    };
}
