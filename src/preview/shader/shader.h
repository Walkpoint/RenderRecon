#ifndef PREVIEW_SHADER_H
#define PREVIEW_SHADER_H

#include <glad/glad.h>

#include <string>

#include <glm/glm.hpp>

namespace Preview
{
    class Shader
    {
    public:
        Shader(
            const std::string &vertex_path,
            const std::string &fragment_path);
        ~Shader();

        Shader(const Shader &) = delete;
        Shader &operator=(const Shader &) = delete;

        Shader(Shader &&other) noexcept;
        Shader &operator=(Shader &&other) noexcept;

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
