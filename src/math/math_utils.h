#ifndef MATH_UTILS_H
#define MATH_UTILS_H

#include <Eigen/StdVector>
#include <Eigen/Dense>

namespace Math
{
    inline Eigen::Matrix3d skew(const Eigen::Vector3d &v)
    {
        Eigen::Matrix3d m;
        m << 0.0f, -v.z(), v.y(),
            v.z(), 0.0f, -v.x(),
            -v.y(), v.x(), 0.0f;
        return m;
    }

    inline Eigen::Matrix3d project_to_rank2(const Eigen::Matrix3d &F)
    {
        Eigen::JacobiSVD<Eigen::Matrix3d> svd(F, Eigen::ComputeFullU | Eigen::ComputeFullV);
        Eigen::Vector3d s = svd.singularValues();
        s(2) = 0.0;
        return svd.matrixU() * s.asDiagonal() * svd.matrixV().transpose();
    }
}

#endif
