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

#include <cstdint>
#include <map>
#include <string>
#include <variant>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "opengl.h"
#include "util.h"
#include "Shader.h"

namespace glow
{
    //! Owning, move-only wrapper for a vertex array and its attribute/index buffers.
    //!
    //! Construction uploads all supplied data using OpenGL direct state access.
    //! Attribute names and element types are chosen by the caller; no position,
    //! normal, or texture-coordinate attribute is required or treated specially.
    //! Each attribute and index set has its own buffer, uploaded with GL_STATIC_DRAW.
    //!
    //! OpenGL functions must be loaded and an OpenGL 4.6 context must be current
    //! when allocating, binding, drawing, or releasing resources, including
    //! destruction and move assignment that release an existing buffer.
    //! Empty wrappers can be created and destroyed without a current context.
    //!
    //! @code
    //! auto mesh = glow::VertexBuffer({
    //!     .attributes = {
    //!         {"position", {std::vector<glm::vec3>{
    //!             {0.0f, 0.0f, 0.0f},
    //!             {1.0f, 0.0f, 0.0f},
    //!             {0.0f, 1.0f, 0.0f}
    //!         }}}
    //!     },
    //!     .indexes = {std::vector<glm::uvec3>{
    //!         {0, 1, 2}
    //!     }}
    //! });
    //! shader.bind();
    //! mesh.bind(shader);
    //! mesh.draw();
    //! @endcode
    class GLOW_API VertexBuffer
    {
    public:

        //! Primitive topology for an explicit index set.
        enum class FaceType
        {
            POINTS,
            LINES,
            LINE_STRIP,
            LINE_LOOP,
            TRIANGLES,
            TRIANGLE_STRIP,
            TRIANGLE_FAN
        };

        //! Owning arrays of scalar, vector, or matrix attribute elements.
        //!
        //! Supports float/double scalars and vectors, signed/unsigned 8-, 16-,
        //! and 32-bit integer scalars and vectors, and float/double matrices.
        //! An array element represents one vertex's attribute value. Matrix
        //! columns are configured as consecutive vertex attributes; byte strides
        //! and column offsets are derived from the GLM element layout.
        using AttributeValues = std::variant<std::vector<float>,
                                           std::vector<glm::vec2>,
                                           std::vector<glm::vec3>,
                                           std::vector<glm::vec4>,
                                           std::vector<double>,
                                           std::vector<glm::dvec2>,
                                           std::vector<glm::dvec3>,
                                           std::vector<glm::dvec4>,
                                           std::vector<std::int8_t>,
                                           std::vector<glm::vec<2, std::int8_t>>,
                                           std::vector<glm::vec<3, std::int8_t>>,
                                           std::vector<glm::vec<4, std::int8_t>>,
                                           std::vector<std::uint8_t>,
                                           std::vector<glm::vec<2, std::uint8_t>>,
                                           std::vector<glm::vec<3, std::uint8_t>>,
                                           std::vector<glm::vec<4, std::uint8_t>>,
                                           std::vector<std::int16_t>,
                                           std::vector<glm::vec<2, std::int16_t>>,
                                           std::vector<glm::vec<3, std::int16_t>>,
                                           std::vector<glm::vec<4, std::int16_t>>,
                                           std::vector<std::uint16_t>,
                                           std::vector<glm::vec<2, std::uint16_t>>,
                                           std::vector<glm::vec<3, std::uint16_t>>,
                                           std::vector<glm::vec<4, std::uint16_t>>,
                                           std::vector<std::int32_t>,
                                           std::vector<glm::vec<2, std::int32_t>>,
                                           std::vector<glm::vec<3, std::int32_t>>,
                                           std::vector<glm::vec<4, std::int32_t>>,
                                           std::vector<std::uint32_t>,
                                           std::vector<glm::vec<2, std::uint32_t>>,
                                           std::vector<glm::vec<3, std::uint32_t>>,
                                           std::vector<glm::vec<4, std::uint32_t>>,
                                           std::vector<glm::mat2>,
                                           std::vector<glm::mat3>,
                                           std::vector<glm::mat4>,
                                           std::vector<glm::mat2x3>,
                                           std::vector<glm::mat2x4>,
                                           std::vector<glm::mat3x2>,
                                           std::vector<glm::mat3x4>,
                                           std::vector<glm::mat4x2>,
                                           std::vector<glm::mat4x3>,
                                           std::vector<glm::dmat2>,
                                           std::vector<glm::dmat3>,
                                           std::vector<glm::dmat4>,
                                           std::vector<glm::dmat2x3>,
                                           std::vector<glm::dmat2x4>,
                                           std::vector<glm::dmat3x2>,
                                           std::vector<glm::dmat3x4>,
                                           std::vector<glm::dmat4x2>,
                                           std::vector<glm::dmat4x3>>;
        //! How integer attribute storage is presented to the vertex shader.
        //! Float and double storage always use their native input representation.
        enum class Conversion
        {
            //! Preserve integer values for int/uint scalar or vector inputs.
            INTEGER,
            //! Convert to floating point without scaling, e.g. byte 128 -> 128.0.
            FLOAT,
            //! Convert unsigned integers to [0, 1], signed integers to [-1, 1].
            //! This maps the storage range; it does not normalize vector length.
            NORMALIZED
        };

        //! Attribute values and their integer conversion policy.
        struct AttributeData
        {
            //! Per-vertex values; the element type determines the storage layout.
            AttributeValues values;

            //! Applies to integer storage only; floating-point storage is unchanged.
            Conversion      conversion = Conversion::INTEGER;
        };

        //! Flat unsigned 8-, 16-, or 32-bit index arrays.
        //! The alternative determines the OpenGL element type used for drawing.
        using IndexValues = std::variant<std::vector<std::uint8_t>,
                                         std::vector<std::uint16_t>,
                                         std::vector<std::uint32_t>>;

        //! An index set with an explicit primitive topology.
        struct ExplicitIndexData
        {
            //! Topology used to interpret the flat index array.
            FaceType    type = FaceType::TRIANGLES;
            //! Vertex indices, in draw order.
            IndexValues values;
        };

        //! An index set with inferred or explicit topology.
        //!
        //! uint32_t arrays describe points, uvec2 arrays describe lines, and
        //! uvec3 arrays describe triangles. ExplicitIndexData supports every
        //! FaceType and all IndexValues storage widths. Grouped GLM indices
        //! are uploaded directly and must have a tightly packed scalar layout.
        using IndexData = std::variant<std::vector<std::uint32_t>,
                                       std::vector<glm::uvec2>,
                                       std::vector<glm::uvec3>,
                                       ExplicitIndexData>;

        //! Complete construction data. Attribute/index validity is not checked.
        //!
        //! The caller is responsible for matching attribute counts, keeping
        //! indices in range, and supplying layouts and topologies compatible
        //! with the shader and OpenGL limits.
        struct Data
        {
            //! Attribute arrays indexed by their GLSL input names.
            std::map<std::string, AttributeData> attributes;
            //! Independently drawable index sets, selected by draw(set).
            std::vector<IndexData>              indexes;
        };

        //! Create an empty wrapper without allocating OpenGL resources.
        VertexBuffer() = default;

        //! Allocate a vertex array and upload all attributes and index sets.
        //!
        //! @param data complete attribute and index data to upload
        //!
        //! No references to the input arrays are retained; they may be modified
        //! or destroyed after this constructor returns. Construction does not
        //! change the current vertex array or buffer bindings.
        VertexBuffer(const Data& data);

        //! Release the owned OpenGL resources, if any.
        ~VertexBuffer();

        //! Transfer ownership and binding metadata; leave other empty.
        VertexBuffer(VertexBuffer&& other) noexcept;

        //! Release the current resources and take ownership from other.
        //! Leaves other empty unless assigning to itself.
        //! @return this wrapper
        VertexBuffer& operator = (VertexBuffer&& other) noexcept;

        //! Bind the vertex array and configure its attributes for a shader.
        //!
        //! @param shader linked program whose attribute locations are used
        //! @pre This wrapper owns a vertex array.
        //!
        //! Missing or inactive attributes are ignored. Previously enabled
        //! attributes are disabled before configuring the new locations.
        //! Does not bind the shader program or change array-buffer bindings.
        void bind(Shader& shader);

        //! Bind the vertex array and draw one index set with glDrawElements.
        //!
        //! @param set zero-based index into Data::indexes; defaults to the first
        //! @pre This wrapper owns a vertex array and set is a valid index set.
        //! @pre bind(shader) has configured the attributes and that shader is
        //!      current, with the required uniforms and render state set.
        //!
        //! Uses the selected set's topology, scalar index count, and storage
        //! type. Leaves this vertex array and the selected index buffer bound.
        void draw(unsigned int set = 0);

        //! Delete all owned OpenGL resources and leave this wrapper empty.
        //! Does nothing if already empty; subsequent bind()/draw() require
        //! another populated buffer to be move-assigned into this wrapper.
        void release();

    private:
        class BufferStorage
        {
        public:
            BufferStorage() = default;
            BufferStorage(GLsizeiptr size, const void* data);
            ~BufferStorage();

            BufferStorage(BufferStorage&& other) noexcept;
            BufferStorage& operator = (BufferStorage&& other) noexcept;

            GLuint get_handle() const noexcept;
            void release() noexcept;

        private:
            GLuint handle = 0;

            BufferStorage(const BufferStorage&) = delete;
            BufferStorage& operator = (const BufferStorage&) = delete;
        };

        struct BufferInfo
        {
            BufferInfo(const std::string& name, const AttributeData& data);

            void bind(GLuint vao, Shader& shader, std::vector<GLuint>& enabled) const;

            BufferStorage storage;
            std::string   attribute;
            GLenum        type          = GL_FLOAT;
            GLint         components    = 1;
            GLsizei       stride        = 0;
            GLuint        columns       = 1;
            std::size_t   column_stride = 0;
            Conversion    conversion    = Conversion::INTEGER;
        };

        struct IndexInfo
        {
            IndexInfo(const IndexData& data);

            void draw(GLuint vao) const;

            BufferStorage storage;
            GLenum        topology = GL_TRIANGLES;
            GLenum        type     = GL_UNSIGNED_INT;
            GLsizei       count    = 0;
        };

        GLuint                  vao = 0;
        std::vector<BufferInfo> buffers;
        std::vector<IndexInfo>  indexes;
        std::vector<GLuint>     enabled_attributes;

        VertexBuffer(const VertexBuffer&) = delete;
        VertexBuffer& operator = (const VertexBuffer&) = delete;
    };
}
