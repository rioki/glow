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

#include "FrameBuffer.h"

#include <glad/glad.h>

#include <cassert>
#include <type_traits>
#include <utility>
#include <vector>

namespace glow
{
    static GLint togl(Texture::CubeFace face)
    {
        using enum Texture::CubeFace;
        switch (face)
        {
        case XPOS: return 0;
        case XNEG: return 1;
        case YPOS: return 2;
        case YNEG: return 3;
        case ZPOS: return 4;
        case ZNEG: return 5;
        }
        std::unreachable();
    }

    std::shared_ptr<Texture> frame_buffer_texture(const FrameBuffer::Attachment& attachment)
    {
        if (const auto texture = std::get_if<std::shared_ptr<Texture>>(&attachment.texture))
        {
            return *texture;
        }
        return std::make_shared<Texture>(std::get<Texture::Specs>(attachment.texture));
    }

    FrameBuffer::FrameBuffer(const Specs& specs)
    : FrameBuffer()
    {
        glCreateFramebuffers(1, &glid);

        if (!specs.label.empty())
        {
            glObjectLabel(GL_FRAMEBUFFER, glid,
                          static_cast<GLsizei>(specs.label.size()), specs.label.data());
        }

        for (const auto& [slot, attachment] : specs.colors)
        {
            attach(slot, frame_buffer_texture(attachment), attachment.level, attachment.layer);
        }

        if (auto texture = frame_buffer_texture(specs.depth))
        {
            attach_depth(std::move(texture), specs.depth.level, specs.depth.layer);
        }
        if (auto texture = frame_buffer_texture(specs.stencil))
        {
            attach_stencil(std::move(texture), specs.stencil.level, specs.stencil.layer);
        }
        if (auto texture = frame_buffer_texture(specs.depth_stencil))
        {
            attach_depth_stencil(std::move(texture), specs.depth_stencil.level, specs.depth_stencil.layer);
        }

        update_buffers();
    }

    FrameBuffer::~FrameBuffer()
    {
        release();
    }

    FrameBuffer::FrameBuffer(FrameBuffer&& other) noexcept
    : glid(std::exchange(other.glid, 0)),
      size(std::exchange(other.size, glm::uvec2(0))),
      attachments(std::exchange(other.attachments, {}))
    {}

    FrameBuffer& FrameBuffer::operator = (FrameBuffer&& other) noexcept
    {
        if (this != &other)
        {
            release();
            glid        = std::exchange(other.glid, 0);
            size        = std::exchange(other.size, glm::uvec2(0));
            attachments = std::exchange(other.attachments, {});
        }
        return *this;
    }

    GLuint FrameBuffer::get_handle() const noexcept
    {
        return glid;
    }

    glm::uvec2 FrameBuffer::get_size() const noexcept
    {
        return size;
    }

    std::shared_ptr<Texture> FrameBuffer::get_texture(GLenum point) const
    {
        const auto it = attachments.find(point);
        return it == attachments.end() ? nullptr : it->second.texture;
    }

    std::shared_ptr<Texture> FrameBuffer::get_color_texture(GLuint slot) const
    {
        return get_texture(GL_COLOR_ATTACHMENT0 + slot);
    }

    std::shared_ptr<Texture> FrameBuffer::get_depth_texture() const
    {
        return get_texture(GL_DEPTH_ATTACHMENT);
    }

    std::shared_ptr<Texture> FrameBuffer::get_stencil_texture() const
    {
        return get_texture(GL_STENCIL_ATTACHMENT);
    }

    void FrameBuffer::attach(GLuint slot, std::shared_ptr<Texture> texture, GLint level, Layer layer)
    {
        set_attachment(GL_COLOR_ATTACHMENT0 + slot, std::move(texture), level, std::move(layer));
    }

    void FrameBuffer::attach_depth(std::shared_ptr<Texture> texture, GLint level, Layer layer)
    {
        set_attachment(GL_DEPTH_ATTACHMENT, std::move(texture), level, std::move(layer));
    }

    void FrameBuffer::attach_stencil(std::shared_ptr<Texture> texture, GLint level, Layer layer)
    {
        set_attachment(GL_STENCIL_ATTACHMENT, std::move(texture), level, std::move(layer));
    }

    void FrameBuffer::attach_depth_stencil(std::shared_ptr<Texture> texture, GLint level, Layer layer)
    {
        attach_depth(texture, level, layer);
        attach_stencil(std::move(texture), level, std::move(layer));
    }

    void FrameBuffer::bind() const noexcept
    {
        assert(glid != 0);
        glBindFramebuffer(GL_FRAMEBUFFER, glid);
    }

    void FrameBuffer::release() noexcept
    {
        if (glid != 0)
        {
            glDeleteFramebuffers(1, &glid);
            glid = 0;
            size = glm::uvec2(0);
            attachments.clear();
        }
    }

    void FrameBuffer::set_attachment(GLenum point, std::shared_ptr<Texture> texture, GLint level, Layer layer)
    {
        assert(glid != 0);
        if (texture)
        {
            auto& attachment = attachments.insert_or_assign(point, BoundAttachment{
                .texture = std::move(texture), .level = level, .layer = std::move(layer)
            }).first->second;

            const auto handle = attachment.texture->get_handle();
            std::visit([&](auto selected_layer) {
                if constexpr (std::is_same_v<decltype(selected_layer), std::monostate>)
                {
                    glNamedFramebufferTexture(glid, point, handle, attachment.level);
                }
                else if constexpr (std::is_same_v<decltype(selected_layer), Texture::CubeFace>)
                {
                    glNamedFramebufferTextureLayer(glid, point, handle,
                                                   attachment.level, togl(selected_layer));
                }
                else
                {
                    glNamedFramebufferTextureLayer(glid, point, handle,
                                                   attachment.level, selected_layer);
                }
            }, attachment.layer);
        }
        else
        {
            glNamedFramebufferTexture(glid, point, 0, 0);
            attachments.erase(point);
        }

        update_size();
        update_buffers();
    }

    void FrameBuffer::update_size()
    {
        size = glm::uvec2(0);
        for (const auto& [point, attachment] : attachments)
        {
            const auto mip_size = glm::uvec2(attachment.texture->get_size()) >> static_cast<GLuint>(attachment.level);
            const auto extent   = glm::max(mip_size, glm::uvec2(1));
            size = point == attachments.begin()->first ? extent : glm::min(size, extent);
        }
    }

    void FrameBuffer::update_buffers()
    {
        auto draw_buffers = std::vector<GLenum>();
        auto read_buffer  = GLenum{GL_NONE};
        for (const auto& [point, attachment] : attachments)
        {
            if (point >= GL_COLOR_ATTACHMENT0 && point < GL_DEPTH_ATTACHMENT)
            {
                const auto slot = point - GL_COLOR_ATTACHMENT0;
                draw_buffers.resize(slot + 1, GL_NONE);
                draw_buffers[slot] = point;
                if (read_buffer == GL_NONE)
                {
                    read_buffer = point;
                }
            }
        }

        glNamedFramebufferDrawBuffers(glid, static_cast<GLsizei>(draw_buffers.size()), draw_buffers.data());
        glNamedFramebufferReadBuffer(glid, read_buffer);
    }
}
