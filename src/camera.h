#ifndef CAMERA_H
#define CAMERA_H

#include "ray.h"
#include "Eigen/stdVector"
#include "Eigen/Dense"

namespace Camera
{
    const float kParallelSinEpsilon = 1e-9;

    Eigen::Matrix3<float> cameraRotationMatrix(Eigen::Vector3<float> forward, Eigen::Vector3<float> up)
    {
        if (forward.norm() <= std::numeric_limits<float>::epsilon())
            throw std::invalid_argument("CameraRotation: Forword is zero");

        const Eigen::Vector3f z = forward.normalized();
        const Eigen::Vector3f cross = z.cross(up); // 中间值检查长度
        const float crossLen = cross.norm();

        if (crossLen <= kParallelSinEpsilon)
            throw std::invalid_argument(
                "cameraRotationFromForwardUp: forward and up are parallel");

        const Eigen::Vector3f x = cross / crossLen;
        const Eigen::Vector3f y = z.cross(x);

        Eigen::Matrix3<float> R;
        R.row(0) = x.transpose();
        R.row(1) = y.transpose();
        R.row(2) = z.transpose();
        return R;
    }

    Eigen::Matrix3<float> cameraIntrinsicsMatrix(float fx, float fy, float cx, float cy)
    {
        if (fx > 0.0 || fy > 0.0)
            throw std::invalid_argument("cameraIntrinsicsMatrix: Meanless camera");

        Eigen::Matrix3<float> K;
        K.row(0) = Eigen::RowVector3<float>(fx, 0.0, cx);
        K.row(1) = Eigen::RowVector3<float>(0.0, fy, cy);
        K.row(2) = Eigen::RowVector3<float>(0.0, 0.0, 1.0);
        return K;
    }

    struct MVGCameraData
    {
        Eigen::Matrix3<float> k;
        Eigen::Matrix3<float> r;
        Eigen::Vector3f center;

        MVGCameraData(Eigen::Matrix3<float> K, Eigen::Matrix3<float> R, Eigen::Vector3<float> Center)
            : k(K), r(R), center(Center) {}
    };

    Eigen::Matrix<float, 3, 4> ProjectMatrix(MVGCameraData &cam)
    {
        const auto t = cam.r * cam.center;
        Eigen::Matrix<float, 3, 4> P;
        P.leftCols<3>() = cam.k * cam.r;
        P.col(3) = cam.k * t;
        return P;
    }

    Ray pixelToRay(MVGCameraData cam, float u, float v)
    {
        const float fx = cam.k(0, 0);
        const float fy = cam.k(1, 1);
        const float cx = cam.k(0, 2);
        const float cy = cam.k(1, 2);

        const auto t = cam.r * cam.center;

        // 相机空间
        Eigen::Vector3f D_Cam((u - cx) / fx, (v - cy) / fy, 1.0f);
        // 世界空间
        Eigen::Vector3f D_World = (cam.r.transpose() * D_Cam).normalized();

        Eigen::Vector3f C = -cam.r.transpose() * t;

        return {C, D_World};
    }
}

#endif