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

#include "VertexBuffer.h"

#include <glad/glad.h>

#include <cassert>
#include <type_traits>
#include <utility>

namespace glow
{
    template <typename T>
    struct AttributeLayout
    {
        using Scalar = T;
        static constexpr GLint       components    = 1;
        static constexpr GLuint      columns       = 1;
        static constexpr std::size_t column_stride = sizeof(T);
    };

    template <glm::length_t N, typename T, glm::qualifier Q>
    struct AttributeLayout<glm::vec<N, T, Q>>
    {
        using Scalar = T;
        static constexpr GLint       components    = N;
        static constexpr GLuint      columns       = 1;
        static constexpr std::size_t column_stride = sizeof(glm::vec<N, T, Q>);
    };

    template <glm::length_t C, glm::length_t R, typename T, glm::qualifier Q>
    struct AttributeLayout<glm::mat<C, R, T, Q>>
    {
        using Scalar = T;
        static constexpr GLint       components    = R;
        static constexpr GLuint      columns       = C;
        static constexpr std::size_t column_stride = sizeof(glm::vec<R, T, Q>);
    };

    template <typename T>
    constexpr GLenum scalar_type()
    {
        if constexpr (std::is_same_v<T, float>)
        {
            return GL_FLOAT;
        }
        else if constexpr (std::is_same_v<T, double>)
        {
            return GL_DOUBLE;
        }
        else if constexpr (std::is_same_v<T, std::int8_t>)
        {
            return GL_BYTE;
        }
        else if constexpr (std::is_same_v<T, std::uint8_t>)
        {
            return GL_UNSIGNED_BYTE;
        }
        else if constexpr (std::is_same_v<T, std::int16_t>)
        {
            return GL_SHORT;
        }
        else if constexpr (std::is_same_v<T, std::uint16_t>)
        {
            return GL_UNSIGNED_SHORT;
        }
        else if constexpr (std::is_same_v<T, std::int32_t>)
        {
            return GL_INT;
        }
        else if constexpr (std::is_same_v<T, std::uint32_t>)
        {
            return GL_UNSIGNED_INT;
        }
        else
        {
            static_assert(sizeof(T) == 0, "Unsupported vertex scalar type");
        }
    }

    static GLenum togl(VertexBuffer::FaceType type)
    {
        using enum VertexBuffer::FaceType;
        switch (type)
        {
        case POINTS:
            return GL_POINTS;
        case LINES:
            return GL_LINES;
        case LINE_STRIP:
            return GL_LINE_STRIP;
        case LINE_LOOP:
            return GL_LINE_LOOP;
        case TRIANGLES:
            return GL_TRIANGLES;
        case TRIANGLE_STRIP:
            return GL_TRIANGLE_STRIP;
        case TRIANGLE_FAN:
            return GL_TRIANGLE_FAN;
        }
        std::unreachable();
    }

    template <typename T>
    std::ptrdiff_t byte_size(const std::vector<T>& values)
    {
        return static_cast<std::ptrdiff_t>(values.size() * sizeof(T));
    }

    template <typename Visitor>
    void visit_indexes(const VertexBuffer::IndexData& data, Visitor&& visitor)
    {
        std::visit([&](const auto& values) {
            using T = std::decay_t<decltype(values)>;
            if constexpr (std::is_same_v<T, VertexBuffer::ExplicitIndexData>)
            {
                const auto mode = togl(values.type);
                std::visit([&](const auto& flat) { visitor(mode, flat); }, values.values);
            }
            else if constexpr (std::is_same_v<typename T::value_type, std::uint32_t>)
            {
                visitor(GL_POINTS, values);
            }
            else
            {
                using Element = typename T::value_type;
                constexpr auto n = Element::length();
                visitor(n == 2 ? GL_LINES : GL_TRIANGLES, values);
            }
        }, data);
    }

    VertexBuffer::BufferStorage::BufferStorage(std::ptrdiff_t size, const void* data)
    {
        glCreateBuffers(1, &handle);
        glNamedBufferData(handle, size, data, GL_STATIC_DRAW);
    }

    VertexBuffer::BufferStorage::~BufferStorage()
    {
        release();
    }

    VertexBuffer::BufferStorage::BufferStorage(BufferStorage&& other) noexcept
    : handle(std::exchange(other.handle, 0)) {}

    VertexBuffer::BufferStorage& VertexBuffer::BufferStorage::operator = (BufferStorage&& other) noexcept
    {
        if (this != &other)
        {
            release();
            handle = std::exchange(other.handle, 0);
        }
        return *this;
    }

    GLuint VertexBuffer::BufferStorage::get_handle() const noexcept
    {
        return handle;
    }

    void VertexBuffer::BufferStorage::release() noexcept
    {
        if (handle != 0)
        {
            glDeleteBuffers(1, &handle);
            handle = 0;
        }
    }

    VertexBuffer::BufferInfo::BufferInfo(const std::string& name, const AttributeData& data)
    : attribute(name), conversion(data.conversion)
    {
        std::visit([&](const auto& values) {
            using T       = typename std::decay_t<decltype(values)>::value_type;
            using Layout  = AttributeLayout<T>;
            type          = scalar_type<typename Layout::Scalar>();
            components    = Layout::components;
            stride        = sizeof(T);
            columns       = Layout::columns;
            column_stride = Layout::column_stride;
            storage       = BufferStorage(byte_size(values), values.data());
        }, data.values);
    }

    void VertexBuffer::BufferInfo::bind(GLuint vao, Shader& shader, std::vector<GLuint>& enabled) const
    {
        const auto location = shader.get_attribute_location(attribute);
        if (location < 0)
        {
            return;
        }

        glVertexArrayVertexBuffer(vao, location, storage.get_handle(), 0, stride);
        for (GLuint column = 0; column < columns; ++column)
        {
            const auto address = static_cast<GLuint>(location) + column;
            const auto offset  = static_cast<GLuint>(column * column_stride);
            if (type == GL_DOUBLE)
            {
                glVertexArrayAttribLFormat(vao, address, components, type, offset);
            }
            else if (type == GL_FLOAT)
            {
                glVertexArrayAttribFormat(vao, address, components, type, GL_FALSE, offset);
            }
            else
            {
                switch (conversion)
                {
                case Conversion::INTEGER:
                    glVertexArrayAttribIFormat(vao, address, components, type, offset);
                    break;
                case Conversion::FLOAT:
                    glVertexArrayAttribFormat(vao, address, components, type, GL_FALSE, offset);
                    break;
                case Conversion::NORMALIZED:
                    glVertexArrayAttribFormat(vao, address, components, type, GL_TRUE, offset);
                    break;
                default:
                    std::unreachable();
                }
            }
            glVertexArrayAttribBinding(vao, address, location);
            glEnableVertexArrayAttrib(vao, address);
            enabled.push_back(address);
        }
    }

    VertexBuffer::IndexInfo::IndexInfo(const IndexData& data)
    {
        visit_indexes(data, [&](GLenum mode, const auto& values) {
            using T      = typename std::decay_t<decltype(values)>::value_type;
            using Layout = AttributeLayout<T>;
            topology     = mode;
            type         = scalar_type<typename Layout::Scalar>();
            count        = static_cast<GLsizei>(values.size() * Layout::components);
            storage      = BufferStorage(byte_size(values), values.data());
        });
    }

    void VertexBuffer::IndexInfo::draw(GLuint vao) const
    {
        glVertexArrayElementBuffer(vao, storage.get_handle());
        glDrawElements(topology, count, type, nullptr);
    }

    VertexBuffer::VertexBuffer(const Data& data)
    : VertexBuffer()
    {
        buffers.reserve(data.attributes.size());
        indexes.reserve(data.indexes.size());
        glCreateVertexArrays(1, &vao);

        std::size_t location_count = 0;
        for (const auto& [name, attribute] : data.attributes)
        {
            location_count += buffers.emplace_back(name, attribute).columns;
        }
        enabled_attributes.reserve(location_count);
        for (const auto& index : data.indexes)
        {
            indexes.emplace_back(index);
        }
    }

    VertexBuffer::~VertexBuffer()
    {
        release();
    }

    VertexBuffer::VertexBuffer(VertexBuffer&& other) noexcept
    : vao(std::exchange(other.vao, 0)),
      buffers(std::exchange(other.buffers, {})),
      indexes(std::exchange(other.indexes, {})),
      enabled_attributes(std::exchange(other.enabled_attributes, {}))
    {}

    VertexBuffer& VertexBuffer::operator = (VertexBuffer&& other) noexcept
    {
        if (this != &other)
        {
            release();
            vao                = std::exchange(other.vao, 0);
            buffers            = std::exchange(other.buffers, {});
            indexes            = std::exchange(other.indexes, {});
            enabled_attributes = std::exchange(other.enabled_attributes, {});
        }
        return *this;
    }

    void VertexBuffer::bind(Shader& shader)
    {
        assert(vao != 0);
        glBindVertexArray(vao);
        for (auto location : enabled_attributes)
        {
            glDisableVertexArrayAttrib(vao, location);
        }
        enabled_attributes.clear();

        for (const auto& info : buffers)
        {
            info.bind(vao, shader, enabled_attributes);
        }
    }

    void VertexBuffer::draw(unsigned int set)
    {
        assert(vao != 0);
        assert(set < indexes.size());
        glBindVertexArray(vao);
        indexes[set].draw(vao);
    }

    void VertexBuffer::release()
    {
        if (vao != 0)
        {
            glDeleteVertexArrays(1, &vao);
            vao = 0;
            buffers.clear();
            indexes.clear();
            enabled_attributes.clear();
        }
    }
}
