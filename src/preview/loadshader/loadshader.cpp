#include "preview/loadshader/loadshader.h"

#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace Preview
{
    namespace
    {
        std::string readTextFile(const std::string &path)
        {
            std::ifstream input(path);
            if (!input)
                throw std::runtime_error(
                    "ShaderProgram: failed to open '" + path + "'");

            std::ostringstream contents;
            contents << input.rdbuf();
            return contents.str();
        }

        GLuint compileShader(GLenum type, const std::string &source)
        {
            const GLuint shader = glCreateShader(type);
            const char *source_ptr = source.c_str();
            glShaderSource(shader, 1, &source_ptr, nullptr);
            glCompileShader(shader);

            GLint success = GL_FALSE;
            glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
            if (success == GL_FALSE)
            {
                char log[2048];
                glGetShaderInfoLog(
                    shader,
                    sizeof(log),
                    nullptr,
                    log);
                glDeleteShader(shader);
                throw std::runtime_error(
                    std::string(
                        "ShaderProgram: compilation failed: ") + log);
            }
            return shader;
        }
    }

    ShaderProgram::ShaderProgram(
        const std::string &vertex_path,
        const std::string &fragment_path)
    {
        const GLuint vertex = compileShader(
            GL_VERTEX_SHADER,
            readTextFile(vertex_path));
        const GLuint fragment = compileShader(
            GL_FRAGMENT_SHADER,
            readTextFile(fragment_path));

        id_ = glCreateProgram();
        glAttachShader(id_, vertex);
        glAttachShader(id_, fragment);
        glLinkProgram(id_);
        glDeleteShader(vertex);
        glDeleteShader(fragment);

        GLint success = GL_FALSE;
        glGetProgramiv(id_, GL_LINK_STATUS, &success);
        if (success == GL_FALSE)
        {
            char log[2048];
            glGetProgramInfoLog(
                id_,
                sizeof(log),
                nullptr,
                log);
            glDeleteProgram(id_);
            id_ = 0;
            throw std::runtime_error(
                std::string(
                    "ShaderProgram: linking failed: ") + log);
        }
    }

    ShaderProgram::~ShaderProgram()
    {
        if (id_ != 0)
            glDeleteProgram(id_);
    }

    ShaderProgram::ShaderProgram(
        ShaderProgram &&other) noexcept
        : id_(std::exchange(other.id_, 0))
    {
    }

    ShaderProgram &ShaderProgram::operator=(
        ShaderProgram &&other) noexcept
    {
        if (this != &other)
        {
            if (id_ != 0)
                glDeleteProgram(id_);
            id_ = std::exchange(other.id_, 0);
        }
        return *this;
    }

    void ShaderProgram::use() const
    {
        glUseProgram(id_);
    }

    void ShaderProgram::setFloat(
        const std::string &name,
        float value) const
    {
        glUniform1f(
            glGetUniformLocation(id_, name.c_str()),
            value);
    }

    void ShaderProgram::setMat4(
        const std::string &name,
        const glm::mat4 &value) const
    {
        glUniformMatrix4fv(
            glGetUniformLocation(id_, name.c_str()),
            1,
            GL_FALSE,
            glm::value_ptr(value));
    }
}
