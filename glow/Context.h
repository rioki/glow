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
#include <string_view>
#include <functional>
#include <memory>

#include <glm/glm.hpp>

#include "glad.h"
#include "Shader.h"
#include "VertexBuffer.h"
#include "Texture.h"
#include "FrameBuffer.h"

namespace glow
{
    class GLOW_API Context
    {
    public:

        using TraceFunc = std::function<void (GLenum, GLenum, GLuint, GLenum, const std::string_view)>;

        struct Specs
        {
            GLADloadproc resolver = nullptr;
            TraceFunc    trace;
            bool         debug_groups = false;
        };

        struct Viewport
        {
            glm::uvec2 position = glm::uvec2(0u);
            glm::uvec2 size = glm::uvec2(0u);
        };

        struct ClearConfig
        {
            std::optional<glm::vec4> color = std::nullopt;
            std::optional<float>     depth = std::nullopt;
        };

        enum class BlendMode
        {
            NONE,
            ALPHA,
            ONE
        };

        enum class DepthTestMode
        {
            NONE,
            READ,
            FULL
        };

        struct Pass
        {
            std::string                         id              = "Unnamed Pass";
            //! Null renders to the window viewport; otherwise use the target's full size.
            std::shared_ptr<FrameBuffer>         target;
            std::shared_ptr<Shader>              shader;
            std::map<std::string, Shader::Value> uniforms;
            BlendMode                           blend_mode      = BlendMode::ALPHA;
            DepthTestMode                       depth_test_mode = DepthTestMode::FULL;
        };

        struct DrawCall
        {
            std::shared_ptr<VertexBuffer>                    mesh;
            std::map<std::string, Shader::Value>             uniforms;
            //! Textures indexed by sampler uniform name; draw assigns texture units.
            std::map<std::string, std::shared_ptr<Texture>>   textures;
        };

        Context(Specs specs);

        ~Context();

        void set_viewport(Viewport value);
        const Viewport& get_viewport() const;

        void clear(ClearConfig config);

        std::shared_ptr<Shader> compile(Shader::Code code);

        std::shared_ptr<VertexBuffer> upload_vertex_buffer(const VertexBuffer::Data& data);
        //! Construct a complete texture; release its GL resources when this context dies.
        std::shared_ptr<Texture> upload_texture(const Texture::Specs& specs);
        //! Construct a framebuffer; release it before tracked textures at context destruction.
        //! Embedded texture specifications are created and tracked through upload_texture().
        std::shared_ptr<FrameBuffer> create_frame_buffer(const FrameBuffer::Specs& specs);

        void start_pass(const Pass& pass);
        void draw(const DrawCall& draw_call);
        //! Finish the pass; offscreen passes restore the window framebuffer/viewport.
        void end_pass();

        void trace(GLenum source, GLenum type, GLuint id, GLenum severity, const std::string_view message) const;

    private:
        const bool                    debug_groups;
        const TraceFunc               trace_func;

        Viewport                       current_viewport;
        std::shared_ptr<FrameBuffer>    current_target;
        std::shared_ptr<Shader>         current_shader;
        std::shared_ptr<VertexBuffer> current_mesh;

        std::vector<std::weak_ptr<Shader>>       shaders;
        std::vector<std::weak_ptr<VertexBuffer>> vertex_buffers;
        std::vector<std::weak_ptr<FrameBuffer>>   frame_buffers;
        std::vector<std::weak_ptr<Texture>>      textures;

        Context(const Context&) = delete;
        Context& operator = (const Context&) = delete;
    };
}
