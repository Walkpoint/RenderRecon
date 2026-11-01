#ifndef PREVIEW_LOADSHADER_H
#define PREVIEW_LOADSHADER_H

#include <glad/glad.h>

#include <string>

#include <glm/glm.hpp>

namespace Preview
{
    class ShaderProgram
    {
    public:
        ShaderProgram(
            const std::string &vertex_path,
            const std::string &fragment_path);
        ~ShaderProgram();

        ShaderProgram(const ShaderProgram &) = delete;
        ShaderProgram &operator=(const ShaderProgram &) = delete;

        ShaderProgram(ShaderProgram &&other) noexcept;
        ShaderProgram &operator=(ShaderProgram &&other) noexcept;

        void use() const;
        void setFloat(const std::string &name, float value) const;
        void setMat4(
            const std::string &name,
            const glm::mat4 &value) const;

    private:
        GLuint id_ = 0;
    };
}

#endif
