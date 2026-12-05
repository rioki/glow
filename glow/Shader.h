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
    //! Numeric #line directives preserve included and parent source locations.
    //! The root source has ID zero and is not prefixed, preserving #version.
    //! No OpenGL context is required. Include cycles are not supported.
    //! @throws std::runtime_error if a source file cannot be opened
    GLOW_API std::string load_glsl(const std::filesystem::path& file);

    //! Load GLSL and replace source_files with the source-ID-to-path mapping.
    //! IDs are assigned in include traversal order, starting at zero for file.
    GLOW_API std::string load_glsl(const std::filesystem::path& file, std::map<unsigned int, std::filesystem::path>& source_files);

    //! Owning, move-only wrapper for a linked OpenGL shader program.
    //!
    //! Compiles GLSL source for each supplied stage and links the stages into
    //! one program. Uniform and vertex attribute locations are cached.
    //!
    //! OpenGL functions must be loaded and a compatible OpenGL context must be
    //! current when creating, using, or releasing a program, including destruction
    //! and move assignment that releases an existing program.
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
            COMPUTE         = GL_COMPUTE_SHADER,
            VERTEX          = GL_VERTEX_SHADER,
            TESS_CONTROL    = GL_TESS_CONTROL_SHADER,
            TESS_EVALUATION = GL_TESS_EVALUATION_SHADER,
            GEOMETRY        = GL_GEOMETRY_SHADER,
            FRAGMENT        = GL_FRAGMENT_SHADER
        };

        //! GLSL source indexed by stage, with at most one source per stage.
        using Code = std::map<Type, std::string>;

        //! Create an empty wrapper without allocating an OpenGL program.
        Shader() = default;

        //! Compile and link a shader program.
        //!
        //! @param code GLSL source for the stages to compile and link
        //! @throws std::runtime_error if compilation or linking fails
        //!
        //! Compiler and linker logs are written to standard output.
        Shader(const Code& code);

        //! Release the owned program, if any.
        ~Shader();

        //! Transfer ownership of the program and its cached locations.
        //!
        //! @param other wrapper to move from; left without a program
        Shader(Shader&& other) noexcept;

        //! Release the current program and take ownership from another wrapper.
        //!
        //! @param other wrapper to move from; left without a program unless
        //!              assigning to itself
        //! @return this wrapper
        Shader& operator = (Shader&& other) noexcept;

        //! Make this program current for rendering.
        void bind() noexcept;

        //! Set a uniform directly in this program using direct state access.
        //!
        //! @param id the uniform variable name
        //! @param value the uniform value; its type must match the GLSL uniform
        //!
        //! This wrapper must own a linked program, but it need not be bound.
        //! These functions do not change the currently bound program.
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

        //! Set a uniform by dispatching to the overload for the stored value.
        //!
        //! @param name the uniform variable name
        //! @param value the uniform value
        //! @note The same program and type requirements apply as for the
        //!       typed overloads.
        void set_uniform(const std::string& name, const Value& value);

        //! Set a sampler uniform to a texture unit using direct state access.
        //!
        //! @param id the sampler uniform name
        //! @param unit the texture unit index, not a GL_TEXTUREi enum
        //!
        //! This wrapper must own a linked program, but it need not be bound.
        //! Does not change the currently bound program or bind a texture.
        //! Missing or inactive samplers are ignored.
        void set_sampler(const std::string& id, const GLuint unit);

        //! Look up and cache a uniform location in this program.
        //!
        //! @param id the uniform variable name
        //! @return the location, or -1 if the uniform is missing or inactive
        //! @pre This wrapper owns a linked program; it need not be bound.
        int get_uniform_location(const std::string& id);

        //! Look up and cache a vertex attribute location in this program.
        //!
        //! @param id the vertex attribute name
        //! @return the location, or -1 if the attribute is missing or inactive
        //! @pre This wrapper owns a linked program; it need not be bound.
        int get_attribute_location(const std::string& id);

        //! Delete the owned program and clear its cached locations.
        //!
        //! Does nothing if this wrapper has no program. OpenGL defers deletion
        //! of a currently bound program until it is no longer in use; this
        //! function does not unbind it. The wrapper is left empty.
        void release();

    private:
        GLuint handle = 0u;

        std::map<std::string, int> uniform_locations;
        std::map<std::string, int> attribute_locations;

        Shader(const Shader&) = delete;
        const Shader& operator = (const Shader&) = delete;
    };
}
