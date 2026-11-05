#include <stdexcept>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "previewimgui.h"

#include "preview/camera/freecamera.h"
#include "preview/camera/renderview.h"
#include "camera/cameratypes.h"
#include "preview/previewstate.h"

namespace Preview
{
    void drawPreviewCameraCard(
        PreviewViewMode view_mode,
        std::uint32_t selected_camera_idx,
        const FreeCamera &free_camera,
        const Camera::SceneCamera &scene_camera,
        const PreviewRenderView &render_view,
        int framebuffer_width,
        int framebuffer_height)
    {
        ImGui::SetNextWindowPos(
            ImVec2(16.0f, 16.0f),
            ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(
            ImVec2(380.0f, 0.0f),
            ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowBgAlpha(0.92f);

        if (!ImGui::Begin("Preview Camera"))
        {
            ImGui::End();
            return;
        }

        if (view_mode == PreviewViewMode::FreeCamera)
        {
            const glm::vec3 position = free_camera.position();
            const glm::vec3 forward = free_camera.forward();
            const glm::vec3 up = free_camera.up();

            ImGui::TextUnformatted("Mode: Free Camera");
            ImGui::Separator();
            ImGui::Text(
                "Position: %.3f, %.3f, %.3f",
                position.x,
                position.y,
                position.z);
            ImGui::Text(
                "Forward: %.3f, %.3f, %.3f",
                forward.x,
                forward.y,
                forward.z);
            ImGui::Text(
                "Up: %.3f, %.3f, %.3f",
                up.x,
                up.y,
                up.z);
            ImGui::Text(
                "Yaw / Pitch: %.2f / %.2f deg",
                glm::degrees(free_camera.yawRadians()),
                glm::degrees(free_camera.pitchRadians()));
            ImGui::Text(
                "Move Speed: %.2f",
                free_camera.movementSpeed());
            ImGui::Separator();
            ImGui::Text(
                "Window: %d x %d",
                framebuffer_width,
                framebuffer_height);
        }
        else if (view_mode == PreviewViewMode::SceneCamera)
        {
            const Camera::CameraIntrinsics &intrinsics =
                scene_camera.cameraintrinsics;
            const Eigen::Vector3f center_world =
                -scene_camera.R_world_to_camera.transpose() *
                scene_camera.t_world_to_camera;
            const Eigen::Vector3f forward_world =
                scene_camera.R_world_to_camera.row(2).transpose();
            const Eigen::Vector3f up_world =
                -scene_camera.R_world_to_camera.row(1).transpose();

            ImGui::TextUnformatted("Mode: Scene Camera");
            ImGui::Text(
                "Camera: Camera %u",
                selected_camera_idx);
            ImGui::Separator();
            ImGui::Text(
                "Position: %.3f, %.3f, %.3f",
                center_world.x(),
                center_world.y(),
                center_world.z());
            ImGui::Text(
                "Forward: %.3f, %.3f, %.3f",
                forward_world.x(),
                forward_world.y(),
                forward_world.z());
            ImGui::Text(
                "Up: %.3f, %.3f, %.3f",
                up_world.x(),
                up_world.y(),
                up_world.z());
            ImGui::Separator();
            ImGui::Text(
                "Image: %d x %d",
                intrinsics.image_width,
                intrinsics.image_height);
            ImGui::Text(
                "fx / fy: %.3f / %.3f",
                intrinsics.fx,
                intrinsics.fy);
            ImGui::Text(
                "cx / cy: %.3f / %.3f",
                intrinsics.cx,
                intrinsics.cy);
            ImGui::Text(
                "Skew: %.3f",
                intrinsics.skew);
        }
        else
        {
            ImGui::TextUnformatted("Mode: Unknown");
        }

        ImGui::Separator();
        ImGui::Text(
            "Framebuffer: %d x %d",
            framebuffer_width,
            framebuffer_height);
        ImGui::Text(
            "Viewport: %d, %d, %d, %d",
            render_view.viewport_x,
            render_view.viewport_y,
            render_view.viewport_width,
            render_view.viewport_height);
        ImGui::Separator();
        ImGui::TextDisabled("Tab toggles FreeCamera / SceneCamera");

        ImGui::End();
    }
}