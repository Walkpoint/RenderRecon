#include "preview/application.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>

#include "preview/camera/orbit_camera.h"
#include "preview/shader/shader.h"

namespace Preview
{
    namespace
    {
        constexpr int kWindowWidth = 1280;
        constexpr int kWindowHeight = 720;

        struct PreviewState
        {
            OrbitCamera camera;
            bool dragging = false;
            bool has_last_cursor = false;
            double last_cursor_x = 0.0;
            double last_cursor_y = 0.0;
        };

        PreviewState *stateFrom(GLFWwindow *window)
        {
            return static_cast<PreviewState *>(
                glfwGetWindowUserPointer(window));
        }

        void framebufferSizeCallback(
            GLFWwindow *,
            int width,
            int height)
        {
            glViewport(0, 0, width, height);
        }

        void mouseButtonCallback(
            GLFWwindow *window,
            int button,
            int action,
            int)
        {
            if (button != GLFW_MOUSE_BUTTON_LEFT)
                return;

            PreviewState *state = stateFrom(window);
            state->dragging = action == GLFW_PRESS;
            state->has_last_cursor = false;
        }

        void cursorPositionCallback(
            GLFWwindow *window,
            double x,
            double y)
        {
            PreviewState *state = stateFrom(window);
            if (!state->dragging)
                return;

            if (!state->has_last_cursor)
            {
                state->last_cursor_x = x;
                state->last_cursor_y = y;
                state->has_last_cursor = true;
                return;
            }

            const float delta_x =
                static_cast<float>(x - state->last_cursor_x);
            const float delta_y =
                static_cast<float>(y - state->last_cursor_y);
            state->last_cursor_x = x;
            state->last_cursor_y = y;

            state->camera.processMouseMovement(delta_x, delta_y);
        }

        void scrollCallback(
            GLFWwindow *window,
            double,
            double y_offset)
        {
            stateFrom(window)->camera.processScroll(
                static_cast<float>(y_offset));
        }

        void keyCallback(
            GLFWwindow *window,
            int key,
            int,
            int action,
            int)
        {
            if (action != GLFW_PRESS)
                return;

            if (key == GLFW_KEY_ESCAPE)
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            else if (key == GLFW_KEY_R)
                stateFrom(window)->camera.reset();
        }
    }

    int run(const std::filesystem::path &executable_path)
    {
        glfwSetErrorCallback([](int code, const char *description) {
            std::cerr << "GLFW error " << code << ": "
                      << description << '\n';
        });

        if (glfwInit() != GLFW_TRUE)
            throw std::runtime_error(
                "Preview::run: glfwInit failed");

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        GLFWwindow *window = glfwCreateWindow(
            kWindowWidth,
            kWindowHeight,
            "RenderRecon Preview",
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

        PreviewState state;
        glfwSetWindowUserPointer(window, &state);
        glfwSetFramebufferSizeCallback(
            window,
            framebufferSizeCallback);
        glfwSetMouseButtonCallback(window, mouseButtonCallback);
        glfwSetCursorPosCallback(window, cursorPositionCallback);
        glfwSetScrollCallback(window, scrollCallback);
        glfwSetKeyCallback(window, keyCallback);

        glEnable(GL_DEPTH_TEST);

        {
            const std::filesystem::path shader_directory =
                std::filesystem::absolute(executable_path)
                    .parent_path() /
                "preview" / "shaders";

            Shader point_shader(
                (shader_directory / "point_cloud.vert").string(),
                (shader_directory / "point_cloud.frag").string());

            while (!glfwWindowShouldClose(window))
            {
                glfwPollEvents();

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

                point_shader.use();
                point_shader.setMat4(
                    "view_projection",
                    view_projection);
                point_shader.setFloat("point_size", 3.0f);

                // Upload point data and issue the draw call here.

                glfwSwapBuffers(window);
            }
        }

        glfwDestroyWindow(window);
        glfwTerminate();
        return 0;
    }
}
