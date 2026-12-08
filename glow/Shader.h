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

#include <filesystem>
#include <string>
#include <variant>
#include <map>

#include <glm/glm.hpp>

#include "opengl.h"

namespace glow
{
    //! Load GLSL source, recursively expanding lines starting with #include ".
    //! Quoted include paths are relative to the file containing the directive.
    //! #line directives preserve source locations in compiler diagnostics.
    //! No OpenGL context is required. Include cycles are not supported.
    //! @throws std::runtime_error if a source file cannot be opened
    GLOW_API std::string load_glsl(const std::filesystem::path& file);

    //! Load GLSL and replace source_files with the source-ID-to-path mapping.
    //! IDs are assigned in include traversal order, starting at zero for file.
    //! @see load_glsl(const std::filesystem::path&)
    //! @throws std::runtime_error if a source file cannot be opened
    GLOW_API std::string load_glsl(const std::filesystem::path& file, std::map<unsigned int, std::filesystem::path>& source_files);

    //! A shader program compiled and linked from GLSL sources.
    class GLOW_API Shader
    {
    public:
        //! Values accepted by Shader::set_uniform.
        using Value = std::variant<bool, GLint, GLuint, float, double,
                                   glm::ivec2, glm::uvec2, glm::vec2,
                                   glm::ivec3, glm::uvec3, glm::vec3,
                                   glm::ivec4, glm::uvec4, glm::vec4,
                                   glm::mat2,  glm::mat3,  glm::mat4,
                                   glm::mat2x3, glm::mat2x4, glm::mat3x2,
                                   glm::mat3x4, glm::mat4x2, glm::mat4x3,
                                   glm::dvec2, glm::dvec3, glm::dvec4,
                                   glm::dmat2, glm::dmat3, glm::dmat4,
                                   glm::dmat2x3, glm::dmat2x4, glm::dmat3x2,
                                   glm::dmat3x4, glm::dmat4x2, glm::dmat4x3>;


        //! GLSL shader stage.
        enum class Type : GLenum
        {
            COMPUTE         = GL_COMPUTE_SHADER,         //!< Compute dispatch; cannot be linked with graphics stages.
            VERTEX          = GL_VERTEX_SHADER,          //!< Process vertex attributes and produce clip-space positions.
            TESS_CONTROL    = GL_TESS_CONTROL_SHADER,    //!< Process patch control points and set tessellation levels.
            TESS_EVALUATION = GL_TESS_EVALUATION_SHADER, //!< Evaluate generated vertices within tessellated patches.
            GEOMETRY        = GL_GEOMETRY_SHADER,        //!< Process input primitives and optionally emit new primitives.
            FRAGMENT        = GL_FRAGMENT_SHADER        //!< Shade rasterized fragments and produce framebuffer outputs.
        };

        //! GLSL source indexed by stage, with at most one source per stage.
        using Code = std::map<Type, std::string>;

        //! Create an empty shader.
        Shader() = default;

        //! Compile and link a shader program.
        //!
        //! @param code GLSL source for the stages to compile and link
        //! @throws std::runtime_error if compilation or linking fails
        //!
        //! Compiler and linker logs are sent to the centrally registered trace function.
        Shader(const Code& code);

        //! Destroy the shader.
        ~Shader();

        //! Move construct a shader.
        Shader(Shader&& other) noexcept;

        //! Move assign a shader.
        Shader& operator = (Shader&& other) noexcept;

        //! Make this program current for rendering.
        void bind() noexcept;

        //! Set a uniform without binding the shader or changing the current program.
        //!
        //! @param value the uniform value; its type must match the GLSL uniform
        //!
        //! Missing or inactive uniforms are ignored.
        //!
        //! @{
        void set_uniform(const std::string& id, const bool value);
        void set_uniform(const std::string& id, const GLint value);
        void set_uniform(const std::string& id, const GLuint value);
        void set_uniform(const std::string& id, const float value);
        void set_uniform(const std::string& id, const double value);

        void set_uniform(const std::string& id, const glm::ivec2& value);
        void set_uniform(const std::string& id, const glm::ivec3& value);
        void set_uniform(const std::string& id, const glm::ivec4& value);
        void set_uniform(const std::string& id, const glm::uvec2& value);
        void set_uniform(const std::string& id, const glm::uvec3& value);
        void set_uniform(const std::string& id, const glm::uvec4& value);
        void set_uniform(const std::string& id, const glm::vec2& value);
        void set_uniform(const std::string& id, const glm::vec3& value);
        void set_uniform(const std::string& id, const glm::vec4& value);
        void set_uniform(const std::string& id, const glm::dvec2& value);
        void set_uniform(const std::string& id, const glm::dvec3& value);
        void set_uniform(const std::string& id, const glm::dvec4& value);

        void set_uniform(const std::string& id, const glm::mat2& value);
        void set_uniform(const std::string& id, const glm::mat3& value);
        void set_uniform(const std::string& id, const glm::mat4& value);
        void set_uniform(const std::string& id, const glm::mat2x3& value);
        void set_uniform(const std::string& id, const glm::mat2x4& value);
        void set_uniform(const std::string& id, const glm::mat3x2& value);
        void set_uniform(const std::string& id, const glm::mat3x4& value);
        void set_uniform(const std::string& id, const glm::mat4x2& value);
        void set_uniform(const std::string& id, const glm::mat4x3& value);

        void set_uniform(const std::string& id, const glm::dmat2& value);
        void set_uniform(const std::string& id, const glm::dmat3& value);
        void set_uniform(const std::string& id, const glm::dmat4& value);
        void set_uniform(const std::string& id, const glm::dmat2x3& value);
        void set_uniform(const std::string& id, const glm::dmat2x4& value);
        void set_uniform(const std::string& id, const glm::dmat3x2& value);
        void set_uniform(const std::string& id, const glm::dmat3x4& value);
        void set_uniform(const std::string& id, const glm::dmat4x2& value);
        void set_uniform(const std::string& id, const glm::dmat4x3& value);
        //! @}

        //! Set a uniform with the same semantics as the typed set_uniform() overloads.
        void set_uniform(const std::string& name, const Value& value);

        //! Set a sampler uniform to a texture unit without binding the shader.
        //!
        //! @param unit the texture unit index, not a GL_TEXTUREi enum
        //!
        //! Does not change the currently bound program or bind a texture.
        //! Missing or inactive samplers are ignored.
        void set_sampler(const std::string& id, const GLuint unit);

        //! Look up a uniform location; the shader does not need to be bound.
        //!
        //! @return the location, or -1 if the uniform is missing or inactive
        int get_uniform_location(const std::string& id);

        //! Look up a vertex attribute location; the shader does not need to be bound.
        //!
        //! @return the location, or -1 if the attribute is missing or inactive
        int get_attribute_location(const std::string& id);

        //! Release the shader program, leaving an empty shader without unbinding it.
        void release();

    private:
        GLuint handle = 0u;

        std::map<std::string, int> uniform_locations;
        std::map<std::string, int> attribute_locations;

        Shader(const Shader&) = delete;
        const Shader& operator = (const Shader&) = delete;
    };
}
