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

#include <string>
#include <string_view>
#include <variant>
#include <map>

#include <glm/glm.hpp>

#include "opengl.h"

namespace glow
{
	//! All accepted uniform variable types.
    using UniformValue = std::variant<bool, GLint, GLuint, float,
                                      glm::ivec2, glm::uvec2, glm::vec2,
                                      glm::ivec3, glm::uvec3, glm::vec3,
                                      glm::ivec4, glm::uvec4, glm::vec4,
                                      glm::mat2,  glm::mat3,  glm::mat4>;

    //! GLSL Shader
    class GLOW_API Shader
    {
    public:
        enum class Type : GLenum
        {
            COMPUTE         = GL_COMPUTE_SHADER,
            VERTEX          = GL_VERTEX_SHADER,
            TESS_CONTROL    = GL_TESS_CONTROL_SHADER,
            TESS_EVALUATION = GL_TESS_EVALUATION_SHADER,
            GEOMETRY        = GL_GEOMETRY_SHADER,
            FRAGMENT        = GL_FRAGMENT_SHADER
        };

        using Code = std::map<Type, std::string>;

        //! Create shader from code and compile it
        Shader(const Code& code);

        ~Shader();

        //! Bind the shader.
        void bind() noexcept;

        void set_uniform(const std::string_view  id, const bool value);
        void set_uniform(const std::string_view  id, const GLint value);
        void set_uniform(const std::string_view  id, const GLuint value);
        void set_uniform(const std::string_view  id, const float value);
        void set_uniform(const std::string_view  id, const glm::vec2& value);
        void set_uniform(const std::string_view  id, const glm::vec3& value);
        void set_uniform(const std::string_view  id, const glm::vec4& value);
        void set_uniform(const std::string_view  id, const glm::uvec2& value);
        void set_uniform(const std::string_view  id, const glm::uvec3& value);
        void set_uniform(const std::string_view  id, const glm::uvec4& value);
        void set_uniform(const std::string_view  id, const glm::ivec2& value);
        void set_uniform(const std::string_view  id, const glm::ivec3& value);
        void set_uniform(const std::string_view  id, const glm::ivec4& value);
        void set_uniform(const std::string_view  id, const glm::mat2& value);
        void set_uniform(const std::string_view  id, const glm::mat3& value);
        void set_uniform(const std::string_view  id, const glm::mat4& value);

        //! Set uniform variable.
        //!
        //! @param name the uniform variable name
        //! @param value the uniform value
        //!
        //! @note To bind textures first bind the texture to a given slot
        //! and then bind the slot as uint to the variable.
        void set_uniform(const std::string_view name, const UniformValue& value);

        int get_uniform_location(const std::string_view id);
        int get_attribute_location(const std::string_view id);

        //! Bind output to channel.
        //!
        //! @param name the variable name
        //! @param channel the chanel index.
        void bind_output(const std::string_view name, GLuint channel);

        void release();

    private:
        GLuint handle = 0;

        std::map<std::string, int, std::less<>> uniform_locations;
        std::map<std::string, int, std::less<>> attribute_locations;

        Shader(const Shader&) = delete;
        const Shader& operator = (const Shader&) = delete;
    };
}
