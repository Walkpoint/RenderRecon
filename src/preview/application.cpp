#include "preview/application.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/gtc/matrix_transform.hpp>

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "io/gltfloader.h"

#include "preview/input/input.h"
#include "preview/loadshader/loadshader.h"
#include "preview/mesh/meshbuffer.h"

namespace Preview
{
    namespace
    {
        constexpr int kWindowWidth = 1280;
        constexpr int kWindowHeight = 720;

        void framebufferSizeCallback(
            GLFWwindow *,
            int width,
            int height)
        {
            glViewport(0, 0, width, height);
        }
    }

    int run(const std::filesystem::path &executable_path)
    {
        glfwSetErrorCallback([](int code, const char *description)
                             { std::cerr << "GLFW error " << code << ": "
                                         << description << '\n'; });

        if (glfwInit() != GLFW_TRUE)
            throw std::runtime_error(
                "Preview::run: glfwInit failed");

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        GLFWwindow *window = glfwCreateWindow(
            kWindowWidth,
            kWindowHeight,
            "RenderRecon Preview | RMB look | WASD move | Q/E down/up | "
            "Shift boost | Wheel speed | R reset",
            nullptr,
            nullptr);
        if (!window)
        {
            glfwTerminate();
            throw std::runtime_error(
                "Preview::run: glfwCreateWindow failed");
        }

        glfwMakeContextCurrent(window);
        glfwSwapInterval(1);

        if (!gladLoadGLLoader(
                reinterpret_cast<GLADloadproc>(
                    glfwGetProcAddress)))
        {
            glfwDestroyWindow(window);
            glfwTerminate();
            throw std::runtime_error(
                "Preview::run: gladLoadGLLoader failed");
        }

        PreviewInputState state;
        glfwSetFramebufferSizeCallback(
            window,
            framebufferSizeCallback);
        installInputCallbacks(window, state);

        glEnable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);

        {
            const std::filesystem::path shader_directory =
                std::filesystem::absolute(executable_path)
                    .parent_path() /
                "preview" / "mesh";

            ShaderProgram mesh_shader(
                (shader_directory / "mesh.vert").string(),
                (shader_directory / "mesh.frag").string());

            const SceneData scene = io::readGLTF("suzanne.glb");

            std::vector<MeshInstanceBatchData> mesh_instance = buildMeshInstanceBatchesFromSceneData(scene);

            std::vector<GpuInstancedMesh> gpu_meshes;
            gpu_meshes.reserve(mesh_instance.size());

            for (std::uint32_t i = 0; i < mesh_instance.size(); i++)
            {
                gpu_meshes.emplace_back(
                    scene.mesh[mesh_instance[i].mesh_idx],
                    mesh_instance[i].instances);
            }

            double previous_time = glfwGetTime();
            while (!glfwWindowShouldClose(window))
            {
                glfwPollEvents();

                const double current_time = glfwGetTime();
                const float delta_time =
                    static_cast<float>(current_time - previous_time);
                previous_time = current_time;
                processInput(window, state, delta_time);

                int framebuffer_width = 0;
                int framebuffer_height = 0;
                glfwGetFramebufferSize(
                    window,
                    &framebuffer_width,
                    &framebuffer_height);
                if (framebuffer_width <= 0 || framebuffer_height <= 0)
                    continue;

                glViewport(
                    0,
                    0,
                    framebuffer_width,
                    framebuffer_height);
                glClearColor(0.94f, 0.90f, 0.78f, 1.0f);
                glClear(
                    GL_COLOR_BUFFER_BIT |
                    GL_DEPTH_BUFFER_BIT);

                const glm::mat4 projection = glm::perspective(
                    glm::radians(45.0f),
                    static_cast<float>(framebuffer_width) /
                        static_cast<float>(framebuffer_height),
                    0.01f,
                    1000.0f);
                const glm::mat4 view_projection =
                    projection * state.camera.viewMatrix();

                mesh_shader.use();
                mesh_shader.setMat4(
                    "view_projection",
                    view_projection);

                // write by codex
                // Temporary wireframe mode until lighting and materials exist.
                glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                glLineWidth(1.0f);

                for (const GpuInstancedMesh &gpu_mesh : gpu_meshes)
                    gpu_mesh.draw();

                // write by codex
                // Restore fill mode so later draw passes are not wireframe.
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

                glfwSwapBuffers(window);
            }
        }

        glfwDestroyWindow(window);
        glfwTerminate();
        return 0;
    }
}
