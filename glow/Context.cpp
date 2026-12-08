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

#include <glad/glad.h>

#include <utility>
#include <stdexcept>

namespace glow
{
    static GLenum togl(Context::CompareFunc value)
    {
        using enum Context::CompareFunc;
        switch (value)
        {
        case NEVER:         return GL_NEVER;
        case LESS:          return GL_LESS;
        case EQUAL:         return GL_EQUAL;
        case LESS_EQUAL:    return GL_LEQUAL;
        case GREATER:       return GL_GREATER;
        case NOT_EQUAL:     return GL_NOTEQUAL;
        case GREATER_EQUAL: return GL_GEQUAL;
        case ALWAYS:        return GL_ALWAYS;
        }
        std::unreachable();
    }

    static GLenum togl(Context::BlendFactor value)
    {
        using enum Context::BlendFactor;
        switch (value)
        {
        case ZERO:                     return GL_ZERO;
        case ONE:                      return GL_ONE;
        case SRC_COLOR:                return GL_SRC_COLOR;
        case ONE_MINUS_SRC_COLOR:      return GL_ONE_MINUS_SRC_COLOR;
        case DST_COLOR:                return GL_DST_COLOR;
        case ONE_MINUS_DST_COLOR:      return GL_ONE_MINUS_DST_COLOR;
        case SRC_ALPHA:                return GL_SRC_ALPHA;
        case ONE_MINUS_SRC_ALPHA:      return GL_ONE_MINUS_SRC_ALPHA;
        case DST_ALPHA:                return GL_DST_ALPHA;
        case ONE_MINUS_DST_ALPHA:      return GL_ONE_MINUS_DST_ALPHA;
        case CONSTANT_COLOR:           return GL_CONSTANT_COLOR;
        case ONE_MINUS_CONSTANT_COLOR: return GL_ONE_MINUS_CONSTANT_COLOR;
        case CONSTANT_ALPHA:           return GL_CONSTANT_ALPHA;
        case ONE_MINUS_CONSTANT_ALPHA: return GL_ONE_MINUS_CONSTANT_ALPHA;
        case SRC_ALPHA_SATURATE:       return GL_SRC_ALPHA_SATURATE;
        }
        std::unreachable();
    }

    static GLenum togl(Context::BlendEquation value)
    {
        using enum Context::BlendEquation;
        switch (value)
        {
        case ADD:              return GL_FUNC_ADD;
        case SUBTRACT:         return GL_FUNC_SUBTRACT;
        case REVERSE_SUBTRACT: return GL_FUNC_REVERSE_SUBTRACT;
        case MIN:              return GL_MIN;
        case MAX:              return GL_MAX;
        }
        std::unreachable();
    }

    static GLenum togl(Context::CullMode value)
    {
        using enum Context::CullMode;
        switch (value)
        {
        case NONE:           return GL_NONE;
        case FRONT:          return GL_FRONT;
        case BACK:           return GL_BACK;
        case FRONT_AND_BACK: return GL_FRONT_AND_BACK;
        }
        std::unreachable();
    }

    static GLenum togl(Context::FrontFace value)
    {
        using enum Context::FrontFace;
        switch (value)
        {
        case CLOCKWISE:         return GL_CW;
        case COUNTER_CLOCKWISE: return GL_CCW;
        }
        std::unreachable();
    }

    static GLenum togl(Context::PolygonMode value)
    {
        using enum Context::PolygonMode;
        switch (value)
        {
        case POINT: return GL_POINT;
        case LINE:  return GL_LINE;
        case FILL:  return GL_FILL;
        }
        std::unreachable();
    }

    static GLenum togl(Context::StencilOp value)
    {
        using enum Context::StencilOp;
        switch (value)
        {
        case KEEP:           return GL_KEEP;
        case ZERO:           return GL_ZERO;
        case REPLACE:        return GL_REPLACE;
        case INCREMENT:      return GL_INCR;
        case DECREMENT:      return GL_DECR;
        case INVERT:         return GL_INVERT;
        case INCREMENT_WRAP: return GL_INCR_WRAP;
        case DECREMENT_WRAP: return GL_DECR_WRAP;
        }
        std::unreachable();
    }

    template <typename T>
    auto track(std::vector<std::weak_ptr<T>>& registry, std::shared_ptr<T> resource)
    {
        std::erase_if(registry, [](const auto& entry) {
            return entry.expired();
        });

        registry.push_back(resource);
        return resource;
    }

    template <typename T>
    void release_all(std::vector<std::weak_ptr<T>>& registry)
    {
        for (const auto& entry : registry)
        {
            if (auto resource = entry.lock())
            {
                resource->release();
            }
        }
        registry.clear();
    }

    void init(FunctionResolver resolver)
    {
        if (!gladLoadGLLoader(resolver))
        {
            throw std::runtime_error("glow::init: failed to load OpenGL functions");
        }
    }

    void GLAPIENTRY opengl_trace(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void*)
    {
        trace(source, type, id, severity, std::string_view(message, length));
    }

    Context::Context(Specs specs)
    : debug_groups(specs.debug_groups)
    {
        init(specs.resolver);

        glEnable(GL_DEBUG_OUTPUT);
        glDebugMessageCallback(opengl_trace, nullptr);
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_FRAMEBUFFER_SRGB);
        glDepthRange(0, 1);
        auto viewport = std::array<GLint, 4>();
        glGetIntegerv(GL_VIEWPORT, viewport.data());
        current_viewport = {.position = {viewport[0], viewport[1]}, .size = {viewport[2], viewport[3]}};
        apply_state(pass_state);
    }

    Context::~Context()
    {
        release_all(shaders);
        release_all(vertex_buffers);
        release_all(frame_buffers);
        release_all(textures);

        glDebugMessageCallback(nullptr, nullptr);
    }

    void Context::set_target(std::shared_ptr<FrameBuffer> target, std::optional<Viewport> viewport)
    {
        current_target = std::move(target);
        if (current_target)
        {
            current_target->bind();
            if (!viewport)
            {
                viewport = Viewport{.size = current_target->get_size()};
            }
        }
        else
        {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }
        if (viewport)
        {
            set_viewport(*viewport);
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
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        }

        if (config.depth)
        {
            clear_flags |= GL_DEPTH_BUFFER_BIT;
            glClearDepth(*config.depth);
            glDepthMask(GL_TRUE);
        }

        if (config.stencil)
        {
            clear_flags |= GL_STENCIL_BUFFER_BIT;
            glClearStencil(*config.stencil);
            glStencilMaskSeparate(GL_FRONT, ~GLuint{0});
            glStencilMaskSeparate(GL_BACK, ~GLuint{0});
        }

        glClear(clear_flags);
        if (config.color)
        {
            const auto& mask = applied_state->color_write;
            glColorMask(mask[0], mask[1], mask[2], mask[3]);
        }
        if (config.depth)
        {
            glDepthMask(applied_state->depth.write);
        }
        if (config.stencil)
        {
            glStencilMaskSeparate(GL_FRONT, applied_state->stencil.front.write_mask);
            glStencilMaskSeparate(GL_BACK, applied_state->stencil.back.write_mask);
        }
    }

    std::shared_ptr<Shader> Context::compile(Shader::Code code)
    {
        return track(shaders, std::make_shared<Shader>(code));
    }

    std::shared_ptr<VertexBuffer> Context::upload_vertex_buffer(const VertexBuffer::Data& data)
    {
        return track(vertex_buffers, std::make_shared<VertexBuffer>(data));
    }

    std::shared_ptr<Texture> Context::upload_texture(const Texture::Specs& specs)
    {
        return track(textures, std::make_shared<Texture>(specs));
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

        return track(frame_buffers, std::make_shared<FrameBuffer>(resolved));
    }

    void set_capability(GLenum capability, bool enabled)
    {
        if (enabled)
        {
            glEnable(capability);
        }
        else
        {
            glDisable(capability);
        }
    }

    void set_stencil_face(GLenum face, const Context::StencilFaceState& state)
    {
        glStencilFuncSeparate(face, togl(state.compare), state.reference, state.read_mask);
        glStencilMaskSeparate(face, state.write_mask);
        glStencilOpSeparate(face, togl(state.fail), togl(state.depth_fail), togl(state.pass));
    }

    void Context::apply_state(const RenderState& state)
    {
        if (!applied_state || applied_state->depth != state.depth)
        {
            set_capability(GL_DEPTH_TEST, state.depth.test);
            glDepthFunc(togl(state.depth.compare));
            glDepthMask(state.depth.write);
        }
        if (!applied_state || applied_state->blend != state.blend)
        {
            const auto& blend = state.blend;
            set_capability(GL_BLEND, blend.enabled);
            glBlendFuncSeparate(togl(blend.src_rgb), togl(blend.dst_rgb), togl(blend.src_alpha), togl(blend.dst_alpha));
            glBlendEquationSeparate(togl(blend.equation_rgb), togl(blend.equation_alpha));
            glBlendColor(blend.constant.r, blend.constant.g, blend.constant.b, blend.constant.a);
        }
        if (!applied_state || applied_state->raster != state.raster)
        {
            const auto& raster = state.raster;
            set_capability(GL_CULL_FACE, raster.cull != CullMode::NONE);
            if (raster.cull != CullMode::NONE)
            {
                glCullFace(togl(raster.cull));
            }
            glFrontFace(togl(raster.front_face));
            glPolygonMode(GL_FRONT_AND_BACK, togl(raster.polygon_mode));
            set_capability(GL_DEPTH_CLAMP, raster.depth_clamp);
            set_capability(GL_POLYGON_OFFSET_FILL, raster.depth_bias);
            set_capability(GL_POLYGON_OFFSET_LINE, raster.depth_bias);
            set_capability(GL_POLYGON_OFFSET_POINT, raster.depth_bias);
            glPolygonOffset(raster.depth_bias_factor, raster.depth_bias_units);
        }
        if (!applied_state || applied_state->stencil != state.stencil)
        {
            set_capability(GL_STENCIL_TEST, state.stencil.test);
            set_stencil_face(GL_FRONT, state.stencil.front);
            set_stencil_face(GL_BACK, state.stencil.back);
        }
        if (!applied_state || applied_state->color_write != state.color_write)
        {
            const auto& mask = state.color_write;
            glColorMask(mask[0], mask[1], mask[2], mask[3]);
        }
        applied_state = state;
    }

    void Context::start_pass(const Pass& pass)
    {
        if (debug_groups)
        {
            glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, static_cast<GLsizei>(pass.id.size()), pass.id.data());
        }

        set_target(pass.target, pass.viewport);

        if (applied_scissor != pass.scissor)
        {
            set_capability(GL_SCISSOR_TEST, pass.scissor.has_value());
            if (pass.scissor)
            {
                glScissor(pass.scissor->position.x, pass.scissor->position.y, pass.scissor->size.x, pass.scissor->size.y);
            }
            applied_scissor = pass.scissor;
        }
        if (applied_depth_range != pass.depth_range)
        {
            glDepthRange(pass.depth_range[0], pass.depth_range[1]);
            applied_depth_range = pass.depth_range;
        }
        if (applied_framebuffer_srgb != pass.framebuffer_srgb)
        {
            set_capability(GL_FRAMEBUFFER_SRGB, pass.framebuffer_srgb);
            applied_framebuffer_srgb = pass.framebuffer_srgb;
        }

        current_mesh = nullptr;
        current_shader = pass.shader;
        current_shader->bind();

        for (const auto& [name, value] : pass.uniforms)
        {
            current_shader->set_uniform(name, value);
        }

        pass_state = {
            .depth       = pass.depth,
            .blend       = pass.blend,
            .raster      = pass.raster,
            .stencil     = pass.stencil,
            .color_write = pass.color_write
        };
        apply_state(pass_state);
    }

    void Context::draw(const DrawCall& draw_call)
    {
        apply_state({
            .depth       = draw_call.depth.value_or(pass_state.depth),
            .blend       = draw_call.blend.value_or(pass_state.blend),
            .raster      = draw_call.raster.value_or(pass_state.raster),
            .stencil     = draw_call.stencil.value_or(pass_state.stencil),
            .color_write = draw_call.color_write.value_or(pass_state.color_write)
        });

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
            current_target = nullptr;
        }
        if (applied_scissor)
        {
            glDisable(GL_SCISSOR_TEST);
            applied_scissor.reset();
        }

        if (debug_groups)
        {
            glPopDebugGroup();
        }
    }

}
