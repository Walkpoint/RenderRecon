#ifndef CAMERA_CAMERATYPES_H
#define CAMERA_CAMERATYPES_H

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
    // This file only defines the MVG camera data. It does not define world axes,
    // Euler angles, quaternions, graphics view matrices, clip space, or NDC.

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

    struct CameraIntrinsics
    {
        int image_width, image_height;
        float fx, fy;
        float cx, cy;
        float skew;
    };

    struct SceneCamera
    {
        CameraIntrinsics cameraintrinsics;
        Eigen::Matrix3f R_world_to_camera;
        Eigen::Vector3f t_world_to_camera;
    };
}

#endif
