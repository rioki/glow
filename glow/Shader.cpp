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

#include "Shader.h"

#include <cassert>
#include <stdexcept>
#include <utility>

#include <glm/gtc/type_ptr.hpp>

#include "tinyformat.h"

namespace glow
{
    std::string get_shader_log(GLuint shader)
    {
        auto length = GLint{0};
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

        if (length > 0)
        {
            auto log = std::string(length, '\0');
            glGetShaderInfoLog(shader, length, nullptr, log.data());
            return log;
        }
        return {};
    }

    std::string get_program_log(GLuint program)
    {
        auto length = GLint{0};
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);

        if (length > 0)
        {
            auto log = std::string(length, '\0');
            glGetProgramInfoLog(program, length, nullptr, log.data());
            return log;
        }
        return {};
    }

    class ShaderStage
    {
    public:
        ShaderStage() = default;

        ShaderStage(Shader::Type type)
        {
            handle = glCreateShader(std::to_underlying(type));
        }

        ShaderStage(ShaderStage&& rhs) noexcept
        : handle(std::exchange(rhs.handle, 0u)) {}

        ~ShaderStage()
        {
            if (handle != 0u)
            {
                glDeleteShader(handle);
            }
        }

        ShaderStage& operator = (ShaderStage&& rhs) noexcept
        {
            if (this != &rhs)
            {
                if (handle != 0u)
                {
                    glDeleteShader(handle);
                }
                handle = std::exchange(rhs.handle, 0u);
            }
            return *this;
        }

        operator GLuint () const
        {
            return handle;
        }

        bool compile(const std::vector<const char*>& code)
        {
            glShaderSource(handle, static_cast<GLsizei>(code.size()), code.data(), nullptr);
            glCompileShader(handle);

            auto info_log = get_shader_log(handle);
            if (info_log.empty() == false)
            {
                tfm::printf("%s\n", info_log);
            }

            auto success = GLint{0};
            glGetShaderiv(handle, GL_COMPILE_STATUS, &success);
            return success;
        }

        GLuint release()
        {
            auto t = handle;
            handle = 0u;
            return t;
        }

    private:
        GLuint handle = 0u;

        ShaderStage(const ShaderStage&) = delete;
        ShaderStage& operator = (const ShaderStage&) = delete;
    };

    class ShaderProgram
    {
    public:
        ShaderProgram()
        {
            handle = glCreateProgram();
        }

        ShaderProgram(ShaderProgram&& rhs) noexcept
        : handle(std::exchange(rhs.handle, 0u)) {}

        ~ShaderProgram()
        {
            if (handle != 0u)
            {
                glDeleteProgram(handle);
            }
        }

        ShaderProgram& operator = (ShaderProgram&& rhs) noexcept
        {
            if (this != &rhs)
            {
                if (handle != 0u)
                {
                    glDeleteProgram(handle);
                }
                handle = std::exchange(rhs.handle, 0u);
            }
            return *this;
        }

        bool link(const std::vector<ShaderStage>& stages)
        {
            for (const auto& stage : stages)
            {
                glAttachShader(handle, stage);
            }

            glLinkProgram(handle);

            auto info_log = get_program_log(handle);
            if (info_log.empty() == false)
            {
                tfm::printf("%s\n", info_log);
            }

            auto success = GLint{0};
            glGetProgramiv(handle, GL_LINK_STATUS, &success);

            for (const auto& stage : stages)
            {
                glDetachShader(handle, stage);
            }

            return success;
        }

        GLuint release()
        {
            auto t = handle;
            handle = 0u;
            return t;
        }

    private:
        GLuint handle = 0u;

        ShaderProgram(const ShaderProgram&) = delete;
        ShaderProgram& operator = (const ShaderProgram&) = delete;
    };

    GLuint compile(const Shader::Code& code)
    {
        auto stages = std::vector<ShaderStage>();
        stages.reserve(code.size());

        for (const auto& [type, source] : code)
        {
            auto stage = ShaderStage(type);
            auto s = stage.compile({source.data()});
            if (s)
            {
                stages.push_back(std::move(stage));
            }
            else
            {
                throw std::runtime_error("Failed to compile shader");
            }
        }

        auto program = ShaderProgram();
        auto s = program.link(stages);

        if (s)
        {
            return program.release();
        }
        else
        {
            throw std::runtime_error("Failed to link shader");
        }
    }

    Shader::Shader(const Code& code)
    : handle(compile(code)) {}

    Shader::~Shader()
    {
        release();
    }

    Shader::Shader(Shader&& other) noexcept
    : handle(std::exchange(other.handle, 0u)),
      uniform_locations(std::move(other.uniform_locations)),
      attribute_locations(std::move(other.attribute_locations)) {}

    Shader& Shader::operator = (Shader&& other) noexcept
    {
        if (this != &other)
        {
            release();
            handle              = std::exchange(other.handle, 0u);
            uniform_locations   = std::move(other.uniform_locations);
            attribute_locations = std::move(other.attribute_locations);
        }
        return *this;
    }

    void Shader::bind() noexcept
    {
        assert(handle != 0u);
        glUseProgram(handle);
    }

    void Shader::set_uniform(const std::string& id, const bool value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform1i(loc, value);
        }
    }

    void Shader::set_uniform(const std::string& id, const GLint value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform1i(loc, value);
        }
    }

    void Shader::set_uniform(const std::string& id, const GLuint value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform1i(loc, value);
        }
    }

    void Shader::set_uniform(const std::string& id, const float value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform1f(loc, value);
        }
    }

    void Shader::set_uniform(const std::string& id, const double value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform1d(loc, value);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::ivec2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform2i(loc, value.x, value.y);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::ivec3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform3i(loc, value.x, value.y, value.z);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::ivec4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform4i(loc, value.x, value.y, value.z, value.w);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::uvec2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform2ui(loc, value.x, value.y);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::uvec3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform3ui(loc, value.x, value.y, value.z);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::uvec4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform4ui(loc, value.x, value.y, value.z, value.w);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::vec2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform2f(loc, value.x, value.y);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::vec3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform3f(loc, value.x, value.y, value.z);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::vec4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform4f(loc, value.x, value.y, value.z, value.w);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dvec2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform2d(loc, value.x, value.y);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dvec3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform3d(loc, value.x, value.y, value.z);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dvec4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniform4d(loc, value.x, value.y, value.z, value.w);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix2fv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix3fv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix4fv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat2x3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix2x3fv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat2x4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix2x4fv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat3x2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix3x2fv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat3x4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix3x4fv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat4x2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix4x2fv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat4x3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix4x3fv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix2dv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix3dv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix4dv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat2x3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix2x3dv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat2x4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix2x4dv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat3x2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix3x2dv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat3x4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix3x4dv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat4x2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix4x2dv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat4x3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glUniformMatrix4x3dv(loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const UniformValue& value)
    {
        std::visit([this, &id](const auto& v) { set_uniform(id, v); }, value);
    }

    int Shader::get_uniform_location(const std::string& id)
    {
        assert(handle != 0u);
        auto it = uniform_locations.find(id);
        if (it != uniform_locations.end())
        {
            return it->second;
        }

        auto location = glGetUniformLocation(handle, id.c_str());
        uniform_locations.emplace(id, location);
        return location;
    }

    int Shader::get_attribute_location(const std::string& id)
    {
        assert(handle != 0u);
        auto it = attribute_locations.find(id);
        if (it != attribute_locations.end())
        {
            return it->second;
        }

        auto location = glGetAttribLocation(handle, id.c_str());
        attribute_locations.emplace(id, location);
        return location;
    }

    void Shader::release()
    {
        if (handle != 0u)
        {
            glDeleteProgram(handle);
            handle = 0u;

            uniform_locations.clear();
            attribute_locations.clear();
        }
    }
}
