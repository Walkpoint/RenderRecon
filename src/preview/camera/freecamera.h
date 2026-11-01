#ifndef PREVIEW_FREECAMERA_H
#define PREVIEW_FREECAMERA_H

#include <cmath>
#include <stdexcept>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "camera/cameratypes.h"

namespace Preview
{
    // write by codex
    class FreeCamera
    {
    public:
        FreeCamera();

        void processMouseMovement(float delta_x, float delta_y);
        void processKeyboard(
            float forward_axis,
            float right_axis,
            float up_axis,
            float delta_time,
            bool speed_boost);
        void processScroll(float y_offset);
        void reset();

        glm::mat4 viewMatrix() const;

    private:
        glm::vec3 position_{0.0f, 0.0f, 5.0f};
        float yaw_ = 0.0f;
        float pitch_ = 0.0f;
        float movement_speed_ = 5.0f;

        glm::vec3 initial_position_{0.0f, 0.0f, 5.0f};
        float initial_yaw_ = 0.0f;
        float initial_pitch_ = 0.0f;
        float initial_movement_speed_ = 5.0f;
    };

    struct PreviewCameraView
    {
        glm::mat4 view;
        glm::mat4 projection;
        int viewport_x;
        int viewport_y;
        int viewport_width;
        int viewport_height;
    };

    // write by codex
    inline glm::mat4 makeViewMatrixFromWorldToCamera(
        const Eigen::Matrix3f &R_world_to_camera,
        const Eigen::Vector3f &t_world_to_camera)
    {
        // OpenCV camera: +Y down, +Z forward
        // OpenGL camera: +Y up, -Z forward
        const Eigen::Matrix3f axis_flip =
            (Eigen::Matrix3f() << 1.0f, 0.0f, 0.0f,
             0.0f, -1.0f, 0.0f,
             0.0f, 0.0f, -1.0f)
                .finished();

        const Eigen::Matrix3f R_gl =
            axis_flip * R_world_to_camera;

        const Eigen::Vector3f t_gl =
            axis_flip * t_world_to_camera;

        Eigen::Matrix4f view = Eigen::Matrix4f::Identity();
        view.block<3, 3>(0, 0) = R_gl;
        view.block<3, 1>(0, 3) = t_gl;
        return glm::make_mat4(view.data());
    }

    // write by codex
    inline glm::mat4 makeProjectionFromCameraIntrinsics(
        const Camera::CameraIntrinsics &camera_intrinsics,
        float near_plane,
        float far_plane)
    {
        if (camera_intrinsics.image_width <= 0 ||
            camera_intrinsics.image_height <= 0)
        {
            throw std::invalid_argument(
                "makeProjectionFromCameraIntrinsics: "
                "image dimensions must be positive");
        }
        if (camera_intrinsics.fx <= 0.0f ||
            camera_intrinsics.fy <= 0.0f)
        {
            throw std::invalid_argument(
                "makeProjectionFromCameraIntrinsics: "
                "focal lengths must be positive");
        }
        if (!std::isfinite(camera_intrinsics.skew))
        {
            throw std::invalid_argument(
                "makeProjectionFromCameraIntrinsics: "
                "skew must be finite");
        }
        if (!std::isfinite(near_plane) ||
            !std::isfinite(far_plane) ||
            near_plane <= 0.0f ||
            far_plane <= near_plane)
        {
            throw std::invalid_argument(
                "makeProjectionFromCameraIntrinsics: "
                "invalid near/far planes");
        }

        const float width =
            static_cast<float>(camera_intrinsics.image_width);
        const float height =
            static_cast<float>(camera_intrinsics.image_height);

        Eigen::Matrix4f projection = Eigen::Matrix4f::Zero();
        projection(0, 0) = 2.0f * camera_intrinsics.fx / width;
        projection(0, 1) = -2.0f * camera_intrinsics.skew / width;
        projection(0, 2) =
            1.0f - 2.0f * camera_intrinsics.cx / width;
        projection(1, 1) = 2.0f * camera_intrinsics.fy / height;
        projection(1, 2) =
            2.0f * camera_intrinsics.cy / height - 1.0f;
        projection(2, 2) =
            -(far_plane + near_plane) / (far_plane - near_plane);
        projection(2, 3) =
            -2.0f * far_plane * near_plane /
            (far_plane - near_plane);
        projection(3, 2) = -1.0f;
        return glm::make_mat4(projection.data());
    }

    // write by codex
    inline PreviewCameraView makePreviewCameraViewFromSceneCamera(
        const Camera::SceneCamera &scene_camera)
    {
        constexpr float near_plane = 0.01f;
        constexpr float far_plane = 1000.0f;

        PreviewCameraView result;
        result.view = makeViewMatrixFromWorldToCamera(
            scene_camera.R_world_to_camera,
            scene_camera.t_world_to_camera);
        result.projection = makeProjectionFromCameraIntrinsics(
            scene_camera.cameraintrinsics,
            near_plane,
            far_plane);
        result.viewport_x = 0;
        result.viewport_y = 0;
        result.viewport_width =
            scene_camera.cameraintrinsics.image_width;
        result.viewport_height =
            scene_camera.cameraintrinsics.image_height;
        return result;
    }
}

#endif
