#ifndef CAMERA_H
#define CAMERA_H

#include <cmath>
#include <limits>
#include <optional>
#include <stdexcept>

#include "ray.h"
#include <Eigen/stdVector>
#include <Eigen/Dense>

namespace Camera
{
    // Camera coordinates follow OpenCV/COLMAP: +X right, +Y down, +Z forward.
    // They are right-handed. Pixel coordinates start at the image top-left,
    // with U right and V down; the center of pixel (x, y) is (x + 0.5, y + 0.5).
    //
    // CameraView stores a world-to-camera transform:
    //     x_camera = R_world_to_camera * x_world + t_world_to_camera
    // and points with Z_camera > 0 lie in front of the camera. Consequently,
    // P = K [R | t] maps homogeneous world points to homogeneous pixels.
    //
    // This namespace only defines the existing MVG camera and pinhole projection.
    // It does not define world axes, Euler angles, quaternions, graphics view
    // matrices, clip space, or NDC.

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

    inline Eigen::Matrix3f makeIntrinsicMatrix(
        float fx,
        float fy,
        float cx,
        float cy,
        float skew = 0.0f)
    {
        if (fx <= 0.0f || fy <= 0.0f)
            throw std::invalid_argument(
                "makeIntrinsicMatrix: focal lengths must be positive");

        Eigen::Matrix3f K;
        K.row(0) = Eigen::RowVector3f(fx, skew, cx);
        K.row(1) = Eigen::RowVector3f(0.0f, fy, cy);
        K.row(2) = Eigen::RowVector3f(0.0f, 0.0f, 1.0f);
        return K;
    }

    struct CameraView
    {
        // x_camera = R_world_to_camera * x_world + t_world_to_camera.
        Eigen::Matrix3f K;
        Eigen::Matrix3f R_world_to_camera;
        Eigen::Vector3f t_world_to_camera;

        CameraView(
            const Eigen::Matrix3f &K_,
            const Eigen::Matrix3f &R_world_to_camera_,
            const Eigen::Vector3f &t_world_to_camera_)
            : K(K_),
              R_world_to_camera(R_world_to_camera_),
              t_world_to_camera(t_world_to_camera_)
        {
        }

        Eigen::Vector3f cameraCenter() const
        {
            return -R_world_to_camera.transpose() *
                   t_world_to_camera;
        }
    };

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

    std::optional<Eigen::Vector2d> projectPoint(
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
}

#endif
