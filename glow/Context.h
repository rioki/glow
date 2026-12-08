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
#include <string_view>
#include <memory>

#include <glm/glm.hpp>

#include <glad/glad.h>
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
            GLADloadproc resolver     = nullptr; //!< Loader for the current native context's OpenGL entry points.
            bool         debug_groups = false;   //!< Label render passes with OpenGL debug groups using Pass::id.
        };

        //! A framebuffer-pixel rectangle with a lower-left origin.
        struct Viewport
        {
            glm::uvec2 position = glm::uvec2(0u); //!< Lower-left corner in framebuffer pixels.
            glm::uvec2 size     = glm::uvec2(0u); //!< Width and height in framebuffer pixels.

            bool operator == (const Viewport&) const = default; //!< Compare position and size.
        };

        //! Clear values; absent entries leave the corresponding buffers unchanged.
        struct ClearConfig
        {
            std::optional<glm::vec4> color   = std::nullopt; //!< RGBA clear value for all active color buffers.
            std::optional<float>     depth   = std::nullopt; //!< Depth clear value, clamped to [0, 1].
            std::optional<GLint>     stencil = std::nullopt; //!< Stencil clear value, limited to the buffer's bit depth.
        };

        //! Depth/stencil comparison of an incoming value against the stored buffer value.
        //! Depth compares fragment depth; stencil compares the reference, with both operands read-masked.
        enum class CompareFunc : GLenum
        {
            NEVER         = GL_NEVER,    //!< Always fail.
            LESS          = GL_LESS,     //!< Incoming < stored.
            EQUAL         = GL_EQUAL,    //!< Incoming == stored.
            LESS_EQUAL    = GL_LEQUAL,   //!< Incoming <= stored.
            GREATER       = GL_GREATER,  //!< Incoming > stored.
            NOT_EQUAL     = GL_NOTEQUAL, //!< Incoming != stored.
            GREATER_EQUAL = GL_GEQUAL,   //!< Incoming >= stored.
            ALWAYS        = GL_ALWAYS   //!< Always pass.
        };

        //! Multiplier for source (fragment) or destination (framebuffer) blend contributions.
        enum class BlendFactor : GLenum
        {
            ZERO                     = GL_ZERO,                     //!< Discard the contribution.
            ONE                      = GL_ONE,                      //!< Keep the contribution unscaled.
            SRC_COLOR                = GL_SRC_COLOR,                //!< Source color components.
            ONE_MINUS_SRC_COLOR      = GL_ONE_MINUS_SRC_COLOR,      //!< One minus source color components.
            DST_COLOR                = GL_DST_COLOR,                //!< Destination color components.
            ONE_MINUS_DST_COLOR      = GL_ONE_MINUS_DST_COLOR,      //!< One minus destination color components.
            SRC_ALPHA                = GL_SRC_ALPHA,                //!< Source alpha for every component.
            ONE_MINUS_SRC_ALPHA      = GL_ONE_MINUS_SRC_ALPHA,      //!< One minus source alpha.
            DST_ALPHA                = GL_DST_ALPHA,                //!< Destination alpha for every component.
            ONE_MINUS_DST_ALPHA      = GL_ONE_MINUS_DST_ALPHA,      //!< One minus destination alpha.
            CONSTANT_COLOR           = GL_CONSTANT_COLOR,           //!< BlendState::constant components.
            ONE_MINUS_CONSTANT_COLOR = GL_ONE_MINUS_CONSTANT_COLOR, //!< One minus BlendState::constant components.
            CONSTANT_ALPHA           = GL_CONSTANT_ALPHA,           //!< BlendState::constant alpha for every component.
            ONE_MINUS_CONSTANT_ALPHA = GL_ONE_MINUS_CONSTANT_ALPHA, //!< One minus BlendState::constant alpha.
            SRC_ALPHA_SATURATE       = GL_SRC_ALPHA_SATURATE         //!< min(source alpha, 1 - destination alpha) for RGB; alpha factor is one.
        };

        //! Combine the weighted source and destination contributions independently per component.
        enum class BlendEquation : GLenum
        {
            ADD              = GL_FUNC_ADD,              //!< Source + destination.
            SUBTRACT         = GL_FUNC_SUBTRACT,         //!< Source - destination.
            REVERSE_SUBTRACT = GL_FUNC_REVERSE_SUBTRACT, //!< Destination - source.
            MIN              = GL_MIN,                  //!< Component-wise minimum; ignores blend factors.
            MAX              = GL_MAX                   //!< Component-wise maximum; ignores blend factors.
        };

        //! Polygon faces discarded during rasterization, classified using FrontFace.
        enum class CullMode : GLenum
        {
            NONE           = GL_NONE,          //!< Keep both front and back faces.
            FRONT          = GL_FRONT,         //!< Discard front faces.
            BACK           = GL_BACK,          //!< Discard back faces.
            FRONT_AND_BACK = GL_FRONT_AND_BACK //!< Discard all polygon faces; points and lines are unaffected.
        };

        //! Vertex winding that identifies a front-facing polygon in window coordinates.
        enum class FrontFace : GLenum
        {
            CLOCKWISE         = GL_CW, //!< Clockwise winding is front-facing.
            COUNTER_CLOCKWISE = GL_CCW //!< Counter-clockwise winding is front-facing.
        };

        //! Rasterization mode for both front- and back-facing polygons.
        enum class PolygonMode : GLenum
        {
            POINT = GL_POINT, //!< Draw polygon vertices as points.
            LINE  = GL_LINE,  //!< Draw polygon boundaries as lines.
            FILL  = GL_FILL   //!< Fill polygon interiors.
        };

        //! Operation on a stored stencil value; results are restricted by the face's write mask.
        enum class StencilOp : GLenum
        {
            KEEP           = GL_KEEP,      //!< Leave the value unchanged.
            ZERO           = GL_ZERO,      //!< Set the value to zero.
            REPLACE        = GL_REPLACE,   //!< Replace with StencilFaceState::reference.
            INCREMENT      = GL_INCR,      //!< Increment, clamping at the maximum stencil value.
            DECREMENT      = GL_DECR,      //!< Decrement, clamping at zero.
            INVERT         = GL_INVERT,    //!< Invert the stencil bits.
            INCREMENT_WRAP = GL_INCR_WRAP, //!< Increment, wrapping the maximum value to zero.
            DECREMENT_WRAP = GL_DECR_WRAP  //!< Decrement, wrapping zero to the maximum value.
        };

        //! Depth comparison and writes, configured independently.
        //! Disabling testing also prevents depth writes regardless of write; use ALWAYS for unconditional writes.
        struct DepthState
        {
            bool        test    = true;                    //!< Enable depth testing.
            CompareFunc compare = CompareFunc::LESS_EQUAL; //!< Compare fragment depth against stored depth.
            bool        write   = true;                    //!< Write passing fragments' depth values.

            bool operator == (const DepthState&) const = default; //!< Compare all depth settings.
        };

        //! Blending applied to all color attachments.
        struct BlendState
        {
            bool          enabled        = true;                             //!< Blend instead of replacing destination color.
            BlendFactor   src_rgb        = BlendFactor::SRC_ALPHA;           //!< Source RGB multiplier.
            BlendFactor   dst_rgb        = BlendFactor::ONE_MINUS_SRC_ALPHA; //!< Destination RGB multiplier.
            BlendFactor   src_alpha      = BlendFactor::SRC_ALPHA;           //!< Source alpha multiplier.
            BlendFactor   dst_alpha      = BlendFactor::ONE_MINUS_SRC_ALPHA; //!< Destination alpha multiplier.
            BlendEquation equation_rgb   = BlendEquation::ADD;               //!< RGB combination operation.
            BlendEquation equation_alpha = BlendEquation::ADD;               //!< Alpha combination operation.
            glm::vec4     constant       = glm::vec4(0);                     //!< Constant blend color, clamped to [0, 1].

            bool operator == (const BlendState&) const = default; //!< Compare all blend settings.
        };

        //! Polygon culling, winding, drawing mode, and depth clipping/bias settings.
        struct RasterState
        {
            CullMode    cull              = CullMode::NONE;                //!< Faces discarded before rasterization.
            FrontFace   front_face        = FrontFace::COUNTER_CLOCKWISE; //!< Winding used to classify front faces.
            PolygonMode polygon_mode      = PolygonMode::FILL;            //!< Polygon drawing mode for both faces.
            bool        depth_clamp       = false;                        //!< Clamp depth instead of clipping at near/far planes.
            bool        depth_bias        = false;                        //!< Enable polygon offset for fill, line, and point modes.
            float       depth_bias_factor = 0;                            //!< Slope-dependent polygon depth offset scale.
            float       depth_bias_units  = 0;                            //!< Additional offset in implementation-defined depth units.

            bool operator == (const RasterState&) const = default; //!< Compare all raster settings.
        };

        //! Comparison, masks, and update operations for one polygon face's stencil test.
        struct StencilFaceState
        {
            CompareFunc compare    = CompareFunc::ALWAYS; //!< Compare masked reference against masked stored stencil.
            GLint       reference  = 0;                   //!< Comparison/replacement value, clamped to the buffer's range.
            GLuint      read_mask  = ~GLuint{0};          //!< Bits used from both comparison operands.
            GLuint      write_mask = ~GLuint{0};          //!< Bits that stencil operations may change.
            StencilOp   fail       = StencilOp::KEEP;     //!< Operation when stencil testing fails.
            StencilOp   depth_fail = StencilOp::KEEP;     //!< Operation when stencil passes but depth testing fails.
            StencilOp   pass       = StencilOp::KEEP;     //!< Operation when both tests pass, or stencil passes with depth testing disabled.

            bool operator == (const StencilFaceState&) const = default; //!< Compare all per-face stencil settings.
        };

        //! Stencil testing with separate front/back face comparisons and operations.
        struct StencilState
        {
            bool             test = false; //!< Enable stencil testing and stencil update operations.
            StencilFaceState front;        //!< Front-facing polygons, points, and lines.
            StencilFaceState back;         //!< Back-facing polygons.

            bool operator == (const StencilState&) const = default; //!< Compare both faces and the test enable.
        };

        //! A rendering destination, shader, uniforms, and default draw state.
        struct Pass
        {
            std::string                          id               = "Unnamed Pass"; //!< Label used when debug groups are enabled.
            std::shared_ptr<FrameBuffer>         target;                            //!< Destination; null selects the window framebuffer.
            std::shared_ptr<Shader>              shader;                            //!< Program bound at pass start and used by every draw.
            std::map<std::string, Shader::Value> uniforms;                          //!< Uniform values applied once at pass start.
            DepthState                           depth;                            //!< Depth defaults inherited by draws without a depth override.
            BlendState                           blend;                            //!< Blend defaults inherited by draws without a blend override.
            RasterState                          raster;                           //!< Raster defaults inherited by draws without a raster override.
            StencilState                         stencil;                          //!< Stencil defaults inherited by draws without a stencil override.
            //! Default RGBA write enables for all color attachments; inherited by draws without a color_write override.
            std::array<bool, 4>                  color_write      = {true, true, true, true};
            //! Initial viewport. Absent uses the full target, or retains the active viewport for the window.
            //! Subsequent attachment changes do not alter the viewport automatically.
            std::optional<Viewport>              viewport;
            std::optional<Viewport>              scissor; //!< Pixel rectangle limiting writes; absent disables scissor testing.
            //! Window-depth mapping of normalized near/far depth, independent of the depth comparison function.
            std::array<double, 2>                depth_range      = {0, 1};
            bool                                 framebuffer_srgb = false; //!< Enable linear-to-sRGB writes and linear-space blending for sRGB attachments.
        };

        //! Geometry and shader parameters for one draw within a pass.
        struct DrawCall
        {
            std::shared_ptr<VertexBuffer>                     mesh;     //!< Geometry drawn with its first index set and the pass shader.
            std::map<std::string, Shader::Value>              uniforms; //!< Updates to the pass shader; values persist until set again.
            //! Textures indexed by sampler uniform name; draw assigns texture units.
            //! Supply all textures needed by this draw, since units are reassigned each time.
            std::map<std::string, std::shared_ptr<Texture>>   textures;
            //! Depth override for this draw; absent inherits Pass::depth, not the preceding draw.
            //! A supplied value replaces the whole group; omitted fields use DepthState defaults.
            std::optional<DepthState>                         depth;
            //! Blend override for this draw; absent inherits Pass::blend, not the preceding draw.
            //! A supplied value replaces the whole group; omitted fields use BlendState defaults.
            std::optional<BlendState>                         blend;
            //! Raster override for this draw; absent inherits Pass::raster, not the preceding draw.
            //! A supplied value replaces the whole group; omitted fields use RasterState defaults.
            std::optional<RasterState>                        raster;
            //! Stencil override for this draw; absent inherits Pass::stencil, not the preceding draw.
            //! A supplied value replaces the whole group; omitted fields use StencilState defaults.
            std::optional<StencilState>                       stencil;
            //! RGBA write enables for all color attachments for this draw only.
            //! Absent inherits Pass::color_write, not the preceding draw's mask.
            std::optional<std::array<bool, 4>>                 color_write;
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

    private:
        struct RenderState
        {
            DepthState         depth;
            BlendState         blend;
            RasterState        raster;
            StencilState       stencil;
            std::array<bool, 4> color_write = {true, true, true, true};
        };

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
