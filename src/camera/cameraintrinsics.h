#ifndef CAMERA_CAMERAINTRINSICS_H
#define CAMERA_CAMERAINTRINSICS_H

#include <stdexcept>

#include <Eigen/Dense>

#include "camera/cameratypes.h"

namespace Camera
{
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

    // write by codex
    inline Eigen::Matrix3f makeIntrinsicMatrixFromCameraIntrinsics(
        const CameraIntrinsics &cameraintrinsics)
    {
        Eigen::Matrix3f k = makeIntrinsicMatrix(cameraintrinsics.fx,
                                                cameraintrinsics.fy,
                                                cameraintrinsics.cx,
                                                cameraintrinsics.cy,
                                                cameraintrinsics.skew);
        return k;
    }
}

#endif
