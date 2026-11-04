#include "preview/application.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "camera/camerageometry.h"
#include "io/gltfloader.h"

#include "preview/camera/previewcameraview.h"
#include "preview/input/input.h"
#include "preview/loadshader/loadshader.h"
#include "preview/mesh/meshbuffer.h"
#include "preview/previewstate.h"

namespace Preview
{
    namespace
    {
        constexpr int kWindowWidth = 1280;
        constexpr int kWindowHeight = 720;

        // write by codex
        struct PreviewViewportRect
        {
            int x;
            int y;
            int width;
            int height;
        };

        // write by codex
        PreviewViewportRect makeFullFramebufferViewport(
            int framebuffer_width,
            int framebuffer_height)
        {
            if (framebuffer_width <= 0 ||
                framebuffer_height <= 0)
            {
                throw std::invalid_argument(
                    "makeFullFramebufferViewport: "
                    "framebuffer dimensions must be positive");
            }

            return {
                0,
                0,
                framebuffer_width,
                framebuffer_height};
        }

        // write by codex
        PreviewViewportRect makeAspectFitViewport(
            int framebuffer_width,
            int framebuffer_height,
            int image_width,
            int image_height)
        {
            if (framebuffer_width <= 0 ||
                framebuffer_height <= 0)
            {
                throw std::invalid_argument(
                    "makeAspectFitViewport: "
                    "framebuffer dimensions must be positive");
            }
            if (image_width <= 0 || image_height <= 0)
            {
                throw std::invalid_argument(
                    "makeAspectFitViewport: "
                    "image dimensions must be positive");
            }

            const double framebuffer_aspect =
                static_cast<double>(framebuffer_width) /
                static_cast<double>(framebuffer_height);
            const double image_aspect =
                static_cast<double>(image_width) /
                static_cast<double>(image_height);

            int viewport_width = framebuffer_width;
            int viewport_height = framebuffer_height;

            if (framebuffer_aspect > image_aspect)
            {
                viewport_width = std::max(
                    1,
                    static_cast<int>(std::lround(
                        static_cast<double>(viewport_height) *
                        image_aspect)));
            }
            else
            {
                viewport_height = std::max(
                    1,
                    static_cast<int>(std::lround(
                        static_cast<double>(viewport_width) /
                        image_aspect)));
            }

            return {
                (framebuffer_width - viewport_width) / 2,
                (framebuffer_height - viewport_height) / 2,
                viewport_width,
                viewport_height};
        }

        // write by codex
        PreviewRenderView makeFreeCameraRenderView(
            const FreeCamera &camera,
            float vertical_fov_radians,
            int framebuffer_width,
            int framebuffer_height,
            float near_plane,
            float far_plane)
        {
            const PreviewViewportRect viewport =
                makeFullFramebufferViewport(
                    framebuffer_width,
                    framebuffer_height);
            const glm::mat4 projection = glm::perspective(
                vertical_fov_radians,
                static_cast<float>(framebuffer_width) /
                    static_cast<float>(framebuffer_height),
                near_plane,
                far_plane);

            PreviewRenderView result;
            result.view = camera.viewMatrix();
            result.projection = projection;
            result.viewport_x = viewport.x;
            result.viewport_y = viewport.y;
            result.viewport_width = viewport.width;
            result.viewport_height = viewport.height;
            return result;
        }

        // write by codex
        PreviewRenderView makeSceneCameraRenderView(
            const Camera::SceneCamera &scene_camera,
            int framebuffer_width,
            int framebuffer_height)
        {
            PreviewRenderView result =
                makePreviewCameraViewFromSceneCamera(scene_camera);
            const PreviewViewportRect viewport =
                makeAspectFitViewport(
                    framebuffer_width,
                    framebuffer_height,
                    result.viewport_width,
                    result.viewport_height);

            result.viewport_x = viewport.x;
            result.viewport_y = viewport.y;
            result.viewport_width = viewport.width;
            result.viewport_height = viewport.height;
            return result;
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

        // write by codex
        // The scene camera initially matches the FreeCamera view direction.
        constexpr float kSceneCameraVerticalFovDegrees = 45.0f;
        constexpr float kFreeCameraVerticalFovDegrees = 45.0f;
        constexpr float kNearPlane = 0.01f;
        constexpr float kFarPlane = 1000.0f;

        const float scene_camera_focal_length_px =
            static_cast<float>(kWindowHeight) * 0.5f /
            std::tan(
                glm::radians(kSceneCameraVerticalFovDegrees) * 0.5f);

        const Camera::CameraIntrinsics scene_camera_intrinsics{
            kWindowWidth,
            kWindowHeight,
            scene_camera_focal_length_px,
            scene_camera_focal_length_px,
            static_cast<float>(kWindowWidth) * 0.5f,
            static_cast<float>(kWindowHeight) * 0.5f,
            0.0f};

        const Eigen::Vector3f scene_camera_center_world{
            0.0f, 0.0f, 5.0f};
        const Eigen::Vector3f scene_camera_target_world{
            0.0f, 0.0f, 0.0f};
        const Eigen::Vector3f scene_camera_up_world{
            0.0f, 1.0f, 0.0f};
        const Eigen::Matrix3f scene_camera_R_world_to_camera =
            Camera::makeWorldToCameraLookAt(
                scene_camera_target_world - scene_camera_center_world,
                scene_camera_up_world);

        const Camera::SceneCamera scene_camera{
            scene_camera_intrinsics,
            scene_camera_R_world_to_camera,
            -scene_camera_R_world_to_camera *
                scene_camera_center_world};

        FreeCamera free_camera;

        PreviewState preview_state(free_camera);
        // write by codex
        // Start with the authored scene camera and its native image size.
        preview_state.view_mode = PreviewViewMode::SceneCamera;

        PreviewInputState state(preview_state);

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

            std::vector<MeshInstanceBatchData>
                mesh_instance = buildMeshInstanceBatchesFromSceneData(scene);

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

                glClearColor(0.94f, 0.90f, 0.78f, 1.0f);
                glClear(
                    GL_COLOR_BUFFER_BIT |
                    GL_DEPTH_BUFFER_BIT);

                PreviewRenderView render_view;

                if (preview_state.view_mode == PreviewViewMode::FreeCamera)
                {
                    render_view = makeFreeCameraRenderView(
                        preview_state.camera,
                        glm::radians(kFreeCameraVerticalFovDegrees),
                        framebuffer_width,
                        framebuffer_height,
                        kNearPlane,
                        kFarPlane);
                }
                else if (preview_state.view_mode ==
                         PreviewViewMode::SceneCamera)
                {
                    render_view = makeSceneCameraRenderView(
                        scene_camera,
                        framebuffer_width,
                        framebuffer_height);
                }
                else
                {
                    throw std::runtime_error(
                        "Preview::run: invalid preview view mode");
                }

                glViewport(
                    render_view.viewport_x,
                    render_view.viewport_y,
                    render_view.viewport_width,
                    render_view.viewport_height);

                mesh_shader.use();
                mesh_shader.setMat4(
                    "view_projection",
                    render_view.projection * render_view.view);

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
