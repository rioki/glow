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

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <variant>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.h"

namespace glow
{
    //! Indexed geometry with named vertex attributes and one or more index sets.
    //!
    //! Attributes are matched to shader inputs by name when bound. No attribute
    //! name, such as position or normal, has special meaning to Glow.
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
            POINTS,         //!< Each index describes one independent point.
            LINES,          //!< Each pair of indices describes an independent line segment.
            LINE_STRIP,     //!< Consecutive indices describe connected line segments.
            LINE_LOOP,      //!< A line strip with an additional segment joining the last vertex to the first.
            TRIANGLES,      //!< Each group of three indices describes an independent triangle.
            TRIANGLE_STRIP, //!< Each vertex after the first two adds a triangle with alternating winding.
            TRIANGLE_FAN    //!< Each vertex after the first two adds a triangle sharing the first vertex.
        };

        //! Arrays of per-vertex scalar, vector, or matrix values.
        //!
        //! Matrix columns occupy consecutive attribute locations. GLM layouts
        //! with padding are supported for attribute values.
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
            INTEGER, //!< Preserve integer values for int/uint scalar or vector inputs.
            FLOAT,   //!< Convert to floating point without scaling, e.g. byte 128 -> 128.0.
            //! Convert unsigned integers to [0, 1], signed integers to [-1, 1].
            //! This maps the storage range; it does not normalize vector length.
            NORMALIZED
        };

        //! Attribute values and their integer conversion policy.
        struct AttributeData
        {
            AttributeValues values; //!< Per-vertex values; the element type determines the storage layout.

            Conversion      conversion = Conversion::INTEGER; //!< Integer-storage conversion; floating-point storage is unchanged.
        };

        //! Flat unsigned 8-, 16-, or 32-bit index arrays.
        //! The element type determines the index width used for drawing.
        using IndexValues = std::variant<std::vector<std::uint8_t>,
                                         std::vector<std::uint16_t>,
                                         std::vector<std::uint32_t>>;

        //! An index set with an explicit primitive topology.
        struct ExplicitIndexData
        {
            FaceType    type = FaceType::TRIANGLES; //!< Topology used to interpret the flat index array.
            IndexValues values;                    //!< Vertex indices in draw order; the element type determines index width.
        };

        //! An index set with inferred or explicit topology.
        //!
        //! uint32_t arrays describe points, uvec2 arrays describe lines, and
        //! uvec3 arrays describe triangles. ExplicitIndexData supports every
        //! FaceType and all IndexValues storage widths. Grouped GLM indices
        //! require a tightly packed scalar layout.
        using IndexData = std::variant<std::vector<std::uint32_t>,
                                       std::vector<glm::uvec2>,
                                       std::vector<glm::uvec3>,
                                       ExplicitIndexData>;

        //! Vertex attributes and independently drawable index sets.
        struct Data
        {
            std::map<std::string, AttributeData> attributes; //!< Attribute arrays indexed by their GLSL input names.
            std::vector<IndexData>              indexes;    //!< Independently drawable index sets, selected by draw(set).
        };

        //! Create an empty vertex buffer.
        VertexBuffer() = default;

        //! Upload all attributes and index sets without changing current bindings.
        //!
        //! The input arrays may be modified or destroyed after construction.
        VertexBuffer(const Data& data);

        //! Destroy the vertex buffer.
        ~VertexBuffer();

        //! Move construct a vertex buffer.
        VertexBuffer(VertexBuffer&& other) noexcept;

        //! Move assign a vertex buffer.
        VertexBuffer& operator = (VertexBuffer&& other) noexcept;

        //! Bind the geometry, matching attributes to shader inputs by name.
        //!
        //! Attributes without an active shader input are ignored. Rebinding
        //! adapts the geometry to the new shader without binding that program.
        void bind(Shader& shader);

        //! Draw one index set using its topology and index width.
        //!
        //! @param set zero-based index into Data::indexes; defaults to the first
        //! @pre Call bind(shader) to match attributes, and make that shader current.
        void draw(unsigned int set = 0);

        //! Release the geometry, leaving an empty vertex buffer.
        void release();

    private:
        class BufferStorage
        {
        public:
            BufferStorage() = default;
            BufferStorage(std::ptrdiff_t size, const void* data);
            ~BufferStorage();

            BufferStorage(BufferStorage&& other) noexcept;
            BufferStorage& operator = (BufferStorage&& other) noexcept;

            unsigned int get_handle() const noexcept;
            void release() noexcept;

        private:
            unsigned int handle = 0;

            BufferStorage(const BufferStorage&) = delete;
            BufferStorage& operator = (const BufferStorage&) = delete;
        };

        struct BufferInfo
        {
            BufferInfo(const std::string& name, const AttributeData& data);

            void bind(unsigned int vao, Shader& shader, std::vector<unsigned int>& enabled) const;

            BufferStorage storage;
            std::string   attribute;
            unsigned int  type          = 0; // Assigned from the attribute storage type.
            int           components    = 1;
            int           stride        = 0;
            unsigned int  columns       = 1;
            std::size_t   column_stride = 0;
            Conversion    conversion    = Conversion::INTEGER;
        };

        struct IndexInfo
        {
            IndexInfo(const IndexData& data);

            void draw(unsigned int vao) const;

            BufferStorage storage;
            unsigned int  topology = 0; // Assigned from the index data.
            unsigned int  type     = 0;
            int           count    = 0;
        };

        unsigned int            vao = 0;
        std::vector<BufferInfo> buffers;
        std::vector<IndexInfo>  indexes;
        std::vector<unsigned int> enabled_attributes;

        VertexBuffer(const VertexBuffer&) = delete;
        VertexBuffer& operator = (const VertexBuffer&) = delete;
    };
}
