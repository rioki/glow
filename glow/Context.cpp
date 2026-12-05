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

#include "Context.h"
#include "Texture.h"

#include <utility>
#include <stdexcept>

namespace glow
{
    void GLAPIENTRY opengl_trace(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam)
    {
        auto ctx = reinterpret_cast<const Context*>(userParam);
        ctx->trace(source, type, id, severity, std::string_view(message, length));
    }

    Context::Context(Specs specs)
    : trace_func(specs.trace), debug_groups(specs.debug_groups)
    {
        auto r = gladLoadGLLoader(specs.resolver);
        if (!r)
        {
            throw std::runtime_error("glow::Context: failed to load OpenGL functions");
        }

        if (trace_func)
        {
            glEnable(GL_DEBUG_OUTPUT);
            glDebugMessageCallback(opengl_trace, this);
        }
    }

    Context::~Context()
    {
        for (const auto& wshader : shaders)
        {
            if (auto shader = wshader.lock())
            {
                shader->release();
            }
        }
        for (const auto& wvertex_buffer : vertex_buffers)
        {
            if (auto vertex_buffer = wvertex_buffer.lock())
            {
                vertex_buffer->release();
            }
        }
        for (const auto& wframe_buffer : frame_buffers)
        {
            if (auto frame_buffer = wframe_buffer.lock())
            {
                frame_buffer->release();
            }
        }
        for (const auto& wtexture : textures)
        {
            if (auto texture = wtexture.lock())
            {
                texture->release();
            }
        }
        if (trace_func)
        {
            glDebugMessageCallback(nullptr, nullptr);
        }
    }

    void Context::set_viewport(Viewport value)
    {
        current_viewport = value;
        glViewport(current_viewport.position.x, current_viewport.position.y, current_viewport.size.x, current_viewport.size.y);
    }

    const Context::Viewport& Context::get_viewport() const
    {
        return current_viewport;
    }

    void Context::clear(ClearConfig config)
    {
        auto clear_flags = 0u;

        if (config.color)
        {
            clear_flags |= GL_COLOR_BUFFER_BIT;
            glClearColor(config.color->r, config.color->g, config.color->b, config.color->a);
        }

        if (config.depth)
        {
            clear_flags |= GL_DEPTH_BUFFER_BIT;
            glClearDepth(*config.depth);
        }

        glClear(clear_flags);
    }

    std::shared_ptr<Shader> Context::compile(Shader::Code code)
    {
        auto shader = std::make_shared<Shader>(std::move(code));
        shaders.push_back(shader);
        return shader;
    }

    std::shared_ptr<VertexBuffer> Context::upload_vertex_buffer(const VertexBuffer::Data& data)
    {
        auto vertex_buffer = std::make_shared<VertexBuffer>(data);
        vertex_buffers.push_back(vertex_buffer);
        return vertex_buffer;
    }

    std::shared_ptr<Texture> Context::upload_texture(const Texture::Specs& specs)
    {
        auto texture = std::make_shared<Texture>(specs);
        textures.push_back(texture);
        return texture;
    }

    std::shared_ptr<FrameBuffer> Context::create_frame_buffer(const FrameBuffer::Specs& specs)
    {
        auto resolved = specs;
        const auto create_texture = [this](FrameBuffer::Attachment& attachment) {
            if (const auto texture_specs = std::get_if<Texture::Specs>(&attachment.texture))
            {
                attachment.texture = upload_texture(*texture_specs);
            }
        };

        for (auto& [slot, attachment] : resolved.colors)
        {
            create_texture(attachment);
        }
        create_texture(resolved.depth);
        create_texture(resolved.stencil);
        create_texture(resolved.depth_stencil);

        auto frame_buffer = std::make_shared<FrameBuffer>(resolved);
        frame_buffers.push_back(frame_buffer);
        return frame_buffer;
    }

    void set_blend_mode(Context::BlendMode mode)
    {
        switch (mode)
        {
            case Context::BlendMode::NONE:
                glDisable(GL_BLEND);
                break;
            case Context::BlendMode::ALPHA:
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                break;
            case Context::BlendMode::ONE:
                glEnable(GL_BLEND);
                glBlendFunc(GL_ONE, GL_ONE);
                break;
            default:
                std::unreachable();
                break;
        }
    }

    void set_depth_test_mode(Context::DepthTestMode mode)
    {
        switch (mode)
        {
            case Context::DepthTestMode::NONE:
                glDisable(GL_DEPTH_TEST);
                break;
            case Context::DepthTestMode::READ:
                glEnable(GL_DEPTH_TEST);
                glDepthFunc(GL_LEQUAL);
                glDepthMask(GL_FALSE);
                break;
            case Context::DepthTestMode::FULL:
                glEnable(GL_DEPTH_TEST);
                glDepthFunc(GL_LEQUAL);
                glDepthMask(GL_TRUE);
                break;
            default:
                std::unreachable();
                break;
        }
    }

    void Context::start_pass(const Pass& pass)
    {
        if (debug_groups)
        {
            glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, static_cast<GLsizei>(pass.id.size()), pass.id.data());
        }

        current_target = pass.target;
        if (current_target)
        {
            current_target->bind();

            const auto size = current_target->get_size();
            glViewport(0, 0, size.x, size.y);
        }
        else
        {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);

            glViewport(current_viewport.position.x, current_viewport.position.y, current_viewport.size.x, current_viewport.size.y);
        }

        current_mesh = nullptr;
        current_shader = pass.shader;
        current_shader->bind();

        for (const auto& [name, value] : pass.uniforms)
        {
            current_shader->set_uniform(name, value);
        }

        set_blend_mode(pass.blend_mode);
        set_depth_test_mode(pass.depth_test_mode);
    }

    void Context::draw(const DrawCall& draw_call)
    {
        for (const auto& [name, value] : draw_call.uniforms)
        {
            current_shader->set_uniform(name, value);
        }

        auto slot = GLuint{0u};
        for (const auto& [name, texture] : draw_call.textures)
        {
            texture->bind(slot);
            current_shader->set_sampler(name, slot);
            ++slot;
        }

        if (current_mesh != draw_call.mesh)
        {
            current_mesh = draw_call.mesh;
            current_mesh->bind(*current_shader);
        }
        current_mesh->draw();
    }

    void Context::end_pass()
    {
        current_mesh = nullptr;
        current_shader = nullptr;

        if (current_target)
        {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(current_viewport.position.x, current_viewport.position.y,
                       current_viewport.size.x, current_viewport.size.y);
            current_target = nullptr;
        }

        if (debug_groups)
        {
            glPopDebugGroup();
        }
    }

    void Context::trace(GLenum source, GLenum type, GLuint id, GLenum severity, const std::string_view message) const
    {
        if (trace_func)
        {
            trace_func(source, type, id, severity, message);
        }
    }
}
