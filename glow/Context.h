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
#include <memory>

#include <glm/glm.hpp>

#include "glad.h"
#include "Shader.h"
#include "VertexBuffer.h"
#include "Texture.h"
#include "trace.h"
#include "FrameBuffer.h"
#include <array>

namespace glow
{
    //! Load OpenGL entry points for an already-current native context.
    //! Does not create a context, change render state, or install debug callbacks.
    //! Call before using wrappers directly without constructing Context.
    //! @throws std::runtime_error if OpenGL entry points cannot be loaded
    GLOW_API void init(GLADloadproc resolver);

    //! Render passes, draw state, and resource creation for a native OpenGL context.
    //!
    //! Use start_pass(), draw(), and end_pass() to render with a common target
    //! and shader. Change managed state through Context rather than raw OpenGL
    //! calls, including viewport, scissor, framebuffer, program, and vertex-array
    //! bindings. Seamless cube-map filtering is enabled at construction.
    //! OpenGL debug output is routed through the library-wide set_trace_func() sink.
    //!
    //! Resources created through this Context have their OpenGL resources
    //! released when it is destroyed, even if shared pointers to them remain.
    //! The native OpenGL context must outlive this object.
    class GLOW_API Context
    {
    public:

        //! Function loading and pass debug annotations.
        struct Specs
        {
            //! Resolver used to load OpenGL functions.
            GLADloadproc resolver = nullptr;
            //! Label render passes with OpenGL debug groups using Pass::id.
            bool         debug_groups = false;
        };

        //! A framebuffer-pixel rectangle with a lower-left origin.
        struct Viewport
        {
            glm::uvec2 position = glm::uvec2(0u);
            glm::uvec2 size = glm::uvec2(0u);

            bool operator == (const Viewport&) const = default;
        };

        //! Clear values; absent entries leave the corresponding buffers unchanged.
        struct ClearConfig
        {
            std::optional<glm::vec4> color = std::nullopt;
            std::optional<float>     depth = std::nullopt;
            std::optional<GLint>     stencil = std::nullopt;
        };

        enum class CompareFunc : GLenum
        {
            NEVER         = GL_NEVER,
            LESS          = GL_LESS,
            EQUAL         = GL_EQUAL,
            LESS_EQUAL    = GL_LEQUAL,
            GREATER       = GL_GREATER,
            NOT_EQUAL     = GL_NOTEQUAL,
            GREATER_EQUAL = GL_GEQUAL,
            ALWAYS        = GL_ALWAYS
        };

        enum class BlendFactor : GLenum
        {
            ZERO                     = GL_ZERO,
            ONE                      = GL_ONE,
            SRC_COLOR                = GL_SRC_COLOR,
            ONE_MINUS_SRC_COLOR      = GL_ONE_MINUS_SRC_COLOR,
            DST_COLOR                = GL_DST_COLOR,
            ONE_MINUS_DST_COLOR      = GL_ONE_MINUS_DST_COLOR,
            SRC_ALPHA                = GL_SRC_ALPHA,
            ONE_MINUS_SRC_ALPHA      = GL_ONE_MINUS_SRC_ALPHA,
            DST_ALPHA                = GL_DST_ALPHA,
            ONE_MINUS_DST_ALPHA      = GL_ONE_MINUS_DST_ALPHA,
            CONSTANT_COLOR           = GL_CONSTANT_COLOR,
            ONE_MINUS_CONSTANT_COLOR = GL_ONE_MINUS_CONSTANT_COLOR,
            CONSTANT_ALPHA           = GL_CONSTANT_ALPHA,
            ONE_MINUS_CONSTANT_ALPHA = GL_ONE_MINUS_CONSTANT_ALPHA,
            SRC_ALPHA_SATURATE       = GL_SRC_ALPHA_SATURATE
        };

        enum class BlendEquation : GLenum
        {
            ADD              = GL_FUNC_ADD,
            SUBTRACT         = GL_FUNC_SUBTRACT,
            REVERSE_SUBTRACT = GL_FUNC_REVERSE_SUBTRACT,
            MIN              = GL_MIN,
            MAX              = GL_MAX
        };

        enum class CullMode : GLenum
        {
            NONE           = GL_NONE,
            FRONT          = GL_FRONT,
            BACK           = GL_BACK,
            FRONT_AND_BACK = GL_FRONT_AND_BACK
        };

        enum class FrontFace : GLenum
        {
            CLOCKWISE         = GL_CW,
            COUNTER_CLOCKWISE = GL_CCW
        };

        enum class PolygonMode : GLenum
        {
            POINT = GL_POINT,
            LINE  = GL_LINE,
            FILL  = GL_FILL
        };

        enum class StencilOp : GLenum
        {
            KEEP           = GL_KEEP,
            ZERO           = GL_ZERO,
            REPLACE        = GL_REPLACE,
            INCREMENT      = GL_INCR,
            DECREMENT      = GL_DECR,
            INVERT         = GL_INVERT,
            INCREMENT_WRAP = GL_INCR_WRAP,
            DECREMENT_WRAP = GL_DECR_WRAP
        };

        struct DepthState
        {
            bool        test    = true;
            CompareFunc compare = CompareFunc::LESS_EQUAL;
            bool        write   = true;

            bool operator == (const DepthState&) const = default;
        };

        //! Blending applied to all color attachments.
        struct BlendState
        {
            bool          enabled        = true;
            BlendFactor   src_rgb        = BlendFactor::SRC_ALPHA;
            BlendFactor   dst_rgb        = BlendFactor::ONE_MINUS_SRC_ALPHA;
            BlendFactor   src_alpha      = BlendFactor::SRC_ALPHA;
            BlendFactor   dst_alpha      = BlendFactor::ONE_MINUS_SRC_ALPHA;
            BlendEquation equation_rgb   = BlendEquation::ADD;
            BlendEquation equation_alpha = BlendEquation::ADD;
            glm::vec4     constant       = glm::vec4(0);

            bool operator == (const BlendState&) const = default;
        };

        struct RasterState
        {
            CullMode    cull              = CullMode::NONE;
            FrontFace   front_face        = FrontFace::COUNTER_CLOCKWISE;
            PolygonMode polygon_mode      = PolygonMode::FILL;
            bool        depth_clamp       = false;
            bool        depth_bias        = false;
            float       depth_bias_factor = 0;
            float       depth_bias_units  = 0;

            bool operator == (const RasterState&) const = default;
        };

        struct StencilFaceState
        {
            CompareFunc compare    = CompareFunc::ALWAYS;
            GLint       reference  = 0;
            GLuint      read_mask  = ~GLuint{0};
            GLuint      write_mask = ~GLuint{0};
            StencilOp   fail       = StencilOp::KEEP;
            StencilOp   depth_fail = StencilOp::KEEP;
            StencilOp   pass       = StencilOp::KEEP;

            bool operator == (const StencilFaceState&) const = default;
        };

        struct StencilState
        {
            bool             test = false;
            StencilFaceState front;
            StencilFaceState back;

            bool operator == (const StencilState&) const = default;
        };

        //! Render settings used as pass defaults or a complete per-draw override.
        struct RenderState
        {
            DepthState         depth;
            BlendState         blend;
            RasterState        raster;
            StencilState       stencil;
            //! RGBA write enables, applied to all color attachments.
            std::array<bool, 4> color_write = {true, true, true, true};

            bool operator == (const RenderState&) const = default;
        };

        //! A rendering destination, shader, uniforms, and default draw state.
        struct Pass
        {
            //! Label used when debug groups are enabled.
            std::string                          id               = "Unnamed Pass";
            //! Null renders to the window framebuffer.
            std::shared_ptr<FrameBuffer>         target;
            std::shared_ptr<Shader>              shader;
            //! Uniform values applied once at pass start.
            std::map<std::string, Shader::Value> uniforms;
            //! Defaults applied at pass start and to draws without an override.
            RenderState                          state;
            //! Initial viewport. Absent uses the full target, or retains the active viewport for the window.
            //! Subsequent attachment changes do not alter the viewport automatically.
            std::optional<Viewport>              viewport;
            //! Absent disables scissor testing. Coordinates are framebuffer pixels.
            std::optional<Viewport>              scissor;
            std::array<double, 2>                depth_range      = {0, 1};
            bool                                 framebuffer_srgb = false;
        };

        //! Geometry and shader parameters for one draw within a pass.
        struct DrawCall
        {
            std::shared_ptr<VertexBuffer>                     mesh;
            //! Updates to the pass shader; values persist until set again.
            std::map<std::string, Shader::Value>              uniforms;
            //! Textures indexed by sampler uniform name; draw assigns texture units.
            //! Supply all textures needed by this draw, since units are reassigned each time.
            std::map<std::string, std::shared_ptr<Texture>>   textures;
            //! Complete override for this draw only; absent uses the pass defaults.
            std::optional<RenderState>                        state;
        };

        //! Load OpenGL functions and initialize rendering state in the current context.
        //! Retains the viewport and applies default render state, scissor,
        //! depth-range, and framebuffer-sRGB settings.
        //! @throws std::runtime_error if OpenGL functions cannot be loaded
        Context(Specs specs);

        //! Release resources created through this context and remove its debug callback.
        ~Context();

        //! Bind a destination, including within a pass. Null selects the window framebuffer.
        //! An explicit viewport takes precedence; otherwise a target uses its full current size.
        //! Selecting the window without a viewport leaves the active viewport unchanged.
        void set_target(std::shared_ptr<FrameBuffer> target, std::optional<Viewport> viewport = std::nullopt);

        //! Change the active viewport immediately, without changing the target.
        void set_viewport(Viewport value);
        //! Get the active viewport, initially captured from OpenGL at construction.
        const Viewport& get_viewport() const;

        //! Clear selected buffers independently of draw-state write masks.
        //! Respects the active scissor and preserves the draw-state write masks.
        void clear(ClearConfig config);

        //! Compile and link a shader program.
        //! @throws std::runtime_error if compilation or linking fails
        std::shared_ptr<Shader> compile(Shader::Code code);

        //! Upload vertex attributes and index sets.
        std::shared_ptr<VertexBuffer> upload_vertex_buffer(const VertexBuffer::Data& data);
        //! Create a texture with optional initial pixels.
        std::shared_ptr<Texture> upload_texture(const Texture::Specs& specs);
        //! Create a framebuffer and any textures specified by Texture::Specs entries.
        //! Such textures are also released when this context is destroyed;
        //! supplied texture pointers retain their existing lifetime policy.
        std::shared_ptr<FrameBuffer> create_frame_buffer(const FrameBuffer::Specs& specs);

        //! Begin a pass, binding its target and shader and applying its settings.
        //! Clears are explicit; call clear() when needed. Passes must not overlap.
        void start_pass(const Pass& pass);
        //! Draw the mesh's first index set with the active pass shader.
        //! Uniform values persist until set again rather than reverting to pass
        //! values. Render-state overrides apply only to this draw, with pass
        //! defaults used by the next draw without an override.
        void draw(const DrawCall& draw_call);
        //! Finish the pass; unbind offscreen targets and disable scissor.
        //! The active viewport and other managed state remain applied.
        void end_pass();

        //! Forward a diagnostic to the configured callback, if any.
    private:
        void apply_state(const RenderState& state);

        const bool                      debug_groups;

        Viewport                        current_viewport;
        std::shared_ptr<FrameBuffer>    current_target;
        std::shared_ptr<Shader>         current_shader;
        std::shared_ptr<VertexBuffer>   current_mesh;
        RenderState                     pass_state;
        std::optional<RenderState>      applied_state;
        std::optional<Viewport>         applied_scissor;
        std::array<double, 2>           applied_depth_range      = {0, 1};
        bool                            applied_framebuffer_srgb = false;

        std::vector<std::weak_ptr<Shader>>       shaders;
        std::vector<std::weak_ptr<VertexBuffer>> vertex_buffers;
        std::vector<std::weak_ptr<FrameBuffer>>  frame_buffers;
        std::vector<std::weak_ptr<Texture>>      textures;

        Context(const Context&) = delete;
        Context& operator = (const Context&) = delete;
    };
}
