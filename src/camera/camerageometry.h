#ifndef CAMERA_CAMERAGEOMETRY_H
#define CAMERA_CAMERAGEOMETRY_H

#include <cmath>
#include <limits>
#include <optional>
#include <stdexcept>

#include <Eigen/Dense>

#include "camera/cameraintrinsics.h"
#include "camera/cameratypes.h"
#include "ray.h"

namespace Camera
{
    constexpr float kParallelSinEpsilon = 1e-9f;

    // up_world is the world-space direction that should appear up in the image.
    inline Eigen::Matrix3f makeWorldToCameraLookAt(
        const Eigen::Vector3f &forward_world,
        const Eigen::Vector3f &up_world)
    {
        if (forward_world.norm() <= std::numeric_limits<float>::epsilon())
            throw std::invalid_argument("look-at forward direction is zero");

        const Eigen::Vector3f forward_axis_world =
            forward_world.normalized();
        const Eigen::Vector3f right_unscaled_world =
            forward_axis_world.cross(up_world);

        if (right_unscaled_world.norm() <= kParallelSinEpsilon)
            throw std::invalid_argument(
                "look-at forward and up directions are parallel");

        const Eigen::Vector3f right_axis_world =
            right_unscaled_world.normalized();
        const Eigen::Vector3f down_axis_world =
            forward_axis_world.cross(right_axis_world);

        Eigen::Matrix3f R_world_to_camera;
        R_world_to_camera.row(0) = right_axis_world.transpose();
        R_world_to_camera.row(1) = down_axis_world.transpose();
        R_world_to_camera.row(2) = forward_axis_world.transpose();
        return R_world_to_camera;
    }

    inline Eigen::Matrix<float, 3, 4> makeProjectionMatrix(
        const CameraView &camera)
    {
        Eigen::Matrix<float, 3, 4> P;
        P.leftCols<3>() =
            camera.K * camera.R_world_to_camera;
        P.col(3) =
            camera.K * camera.t_world_to_camera;
        return P;
    }

    inline Ray pixelToRay(
        const CameraView &camera,
        float u,
        float v)
    {
        const float fx = camera.K(0, 0);
        const float fy = camera.K(1, 1);
        const float skew = camera.K(0, 1);
        const float cx = camera.K(0, 2);
        const float cy = camera.K(1, 2);

        const Eigen::Vector3f direction_camera{
            ((u - cx) - skew * (v - cy) / fy) / fx,
            (v - cy) / fy,
            1.0f};

        const Eigen::Vector3f direction_world =
            (camera.R_world_to_camera.transpose() *
             direction_camera.normalized())
                .normalized();

        return Ray{camera.cameraCenter(), direction_world};
    }

    // write by codex
    inline std::optional<Eigen::Vector2d> projectPoint(
        const Eigen::Matrix3d &K,
        const Eigen::Matrix3d &R_world_to_camera,
        const Eigen::Vector3d &t_world_to_camera,
        const Eigen::Vector3d &point_world)
    {
        const Eigen::Vector3d point_camera =
            R_world_to_camera * point_world + t_world_to_camera;

        if (!point_camera.allFinite() || point_camera.z() <= 1e-12)
            return std::nullopt;

        const Eigen::Vector3d pixel_homogeneous = K * point_camera;

        if (!pixel_homogeneous.allFinite() ||
            std::abs(pixel_homogeneous.z()) <= 1e-12)
            return std::nullopt;

        return pixel_homogeneous.hnormalized();
    }

    inline CameraView cameraViewFromSceneCamera(const SceneCamera &scene_camera)
    {
        CameraView camera_view(makeIntrinsicMatrixFromCameraIntrinsics(scene_camera.cameraintrinsics),
                               scene_camera.R_world_to_camera,
                               scene_camera.t_world_to_camera);
        return camera_view;
    }
}

#endif
