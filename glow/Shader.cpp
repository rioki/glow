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

#include <glad/glad.h>

#include <cassert>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

#include <glm/gtc/type_ptr.hpp>

#include "trace.h"

namespace glow
{
    std::string load_glsl_source(const std::filesystem::path& file, unsigned int source_id, std::map<unsigned int, std::filesystem::path>& source_files)
    {
        auto stream = std::ifstream(file);
        if (!stream)
        {
            throw std::runtime_error("Failed to open shader " + file.string());
        }

        auto result = std::ostringstream();
        auto line   = std::string();
        auto line_number = 0u;
        while (std::getline(stream, line))
        {
            ++line_number;
            if (line.starts_with("#include \""))
            {
                const auto end = line.find('"', 10);
                const auto include_file = file.parent_path() / line.substr(10, end - 10);
                const auto include_id = static_cast<unsigned int>(source_files.size());
                source_files.emplace(include_id, include_file);

                result << "#line 1 " << include_id << '\n';
                result << load_glsl_source(include_file, include_id, source_files);
                result << "#line " << line_number + 1 << ' ' << source_id << '\n';
            }
            else
            {
                result << line << '\n';
            }
        }
        return result.str();
    }

    std::string load_glsl(const std::filesystem::path& file)
    {
        auto source_files = std::map<unsigned int, std::filesystem::path>();
        return load_glsl(file, source_files);
    }

    std::string load_glsl(const std::filesystem::path& file, std::map<unsigned int, std::filesystem::path>& source_files)
    {
        source_files = {{0, file}};
        return load_glsl_source(file, 0, source_files);
    }

    std::string get_shader_log(GLuint shader)
    {
        auto length = GLint{0};
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

        if (length > 0)
        {
            auto log = std::string(length, '\0');
            auto written = GLsizei{0};
            glGetShaderInfoLog(shader, length, &written, log.data());
            log.resize(written);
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
            auto written = GLsizei{0};
            glGetProgramInfoLog(program, length, &written, log.data());
            log.resize(written);
            return log;
        }
        return {};
    }

    static GLenum togl(Shader::Type value)
    {
        using enum Shader::Type;
        switch (value)
        {
        case COMPUTE:         return GL_COMPUTE_SHADER;
        case VERTEX:          return GL_VERTEX_SHADER;
        case TESS_CONTROL:    return GL_TESS_CONTROL_SHADER;
        case TESS_EVALUATION: return GL_TESS_EVALUATION_SHADER;
        case GEOMETRY:        return GL_GEOMETRY_SHADER;
        case FRAGMENT:        return GL_FRAGMENT_SHADER;
        }
        std::unreachable();
    }

    class ShaderStage
    {
    public:
        ShaderStage() = default;

        ShaderStage(Shader::Type type)
        {
            handle = glCreateShader(togl(type));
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

            auto success = GLint{0};
            glGetShaderiv(handle, GL_COMPILE_STATUS, &success);
            const auto info_log = get_shader_log(handle);
            if (info_log.empty() == false)
            {
                const GLenum source   = GL_DEBUG_SOURCE_SHADER_COMPILER;
                const GLenum type     = success ? GL_DEBUG_TYPE_OTHER : GL_DEBUG_TYPE_ERROR;
                const GLuint id       = handle;
                const GLenum severity = success ? GL_DEBUG_SEVERITY_MEDIUM : GL_DEBUG_SEVERITY_HIGH;
                trace(source, type, id, severity, info_log);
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

            auto success = GLint{0};
            glGetProgramiv(handle, GL_LINK_STATUS, &success);
            const auto info_log = get_program_log(handle);
            if (info_log.empty() == false)
            {
                const GLenum source   = GL_DEBUG_SOURCE_SHADER_COMPILER;
                const GLenum type     = success ? GL_DEBUG_TYPE_OTHER : GL_DEBUG_TYPE_ERROR;
                const GLuint id       = handle;
                const GLenum severity = success ? GL_DEBUG_SEVERITY_MEDIUM : GL_DEBUG_SEVERITY_HIGH;
                trace(source, type, id, severity, info_log);
            }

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
            glProgramUniform1i(handle, loc, value);
        }
    }

    void Shader::set_uniform(const std::string& id, const GLint value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform1i(handle, loc, value);
        }
    }

    void Shader::set_uniform(const std::string& id, const GLuint value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform1ui(handle, loc, value);
        }
    }

    void Shader::set_uniform(const std::string& id, const float value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform1f(handle, loc, value);
        }
    }

    void Shader::set_uniform(const std::string& id, const double value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform1d(handle, loc, value);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::ivec2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform2i(handle, loc, value.x, value.y);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::ivec3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform3i(handle, loc, value.x, value.y, value.z);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::ivec4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform4i(handle, loc, value.x, value.y, value.z, value.w);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::uvec2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform2ui(handle, loc, value.x, value.y);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::uvec3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform3ui(handle, loc, value.x, value.y, value.z);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::uvec4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform4ui(handle, loc, value.x, value.y, value.z, value.w);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::vec2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform2f(handle, loc, value.x, value.y);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::vec3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform3f(handle, loc, value.x, value.y, value.z);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::vec4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform4f(handle, loc, value.x, value.y, value.z, value.w);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dvec2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform2d(handle, loc, value.x, value.y);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dvec3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform3d(handle, loc, value.x, value.y, value.z);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dvec4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform4d(handle, loc, value.x, value.y, value.z, value.w);
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix2fv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix3fv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix4fv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat2x3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix2x3fv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat2x4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix2x4fv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat3x2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix3x2fv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat3x4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix3x4fv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat4x2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix4x2fv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::mat4x3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix4x3fv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix2dv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix3dv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix4dv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat2x3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix2x3dv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat2x4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix2x4dv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat3x2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix3x2dv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat3x4& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix3x4dv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat4x2& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix4x2dv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const glm::dmat4x3& value)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniformMatrix4x3dv(handle, loc, 1u, GL_FALSE, glm::value_ptr(value));
        }
    }

    void Shader::set_uniform(const std::string& id, const Value& value)
    {
        std::visit([this, &id](const auto& v) { set_uniform(id, v); }, value);
    }

    void Shader::set_sampler(const std::string& id, const GLuint unit)
    {
        auto loc = get_uniform_location(id);
        if (loc != -1)
        {
            glProgramUniform1i(handle, loc, static_cast<GLint>(unit));
        }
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
