#ifndef PREVIEW_PREVIEWCAMERAVIEW_H
#define PREVIEW_PREVIEWCAMERAVIEW_H

#include <Eigen/Dense>
#include <glm/glm.hpp>

#include "camera/cameratypes.h"

namespace Preview
{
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
    glm::mat4 makeViewMatrixFromWorldToCamera(
        const Eigen::Matrix3f &R_world_to_camera,
        const Eigen::Vector3f &t_world_to_camera);

    // write by codex
    glm::mat4 makeProjectionFromCameraIntrinsics(
        const Camera::CameraIntrinsics &camera_intrinsics,
        float near_plane,
        float far_plane);

    // write by codex
    PreviewCameraView makePreviewCameraViewFromSceneCamera(
        const Camera::SceneCamera &scene_camera);

}

#endif
