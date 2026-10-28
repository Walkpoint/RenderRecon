#ifndef TRIANGULATION_H
#define TRIANGULATION_H

#include <Eigen/StdVector>
#include <Eigen/Dense>
#include <optional>

namespace Parallex
{
    // 返回 2 * 4 约束矩阵的两行
    inline Eigen::Matrix<double, 2, 4> dltConstraintRows(
        const Eigen::Matrix<double, 3, 4> &P,
        const Eigen::Vector2d &x)
    {
        Eigen::Matrix<double, 2, 4> C;
        C.row(0) = x.x() * P.row(2) - P.row(0);
        C.row(1) = x.y() * P.row(2) - P.row(1);
        return C;
    }

    std::optional<Eigen::Vector3d> triangulateDLT(
        const Eigen::Matrix3d p1,
        const Eigen::Matrix3d p2,
        const Eigen::Vector2d x1,
        const Eigen::Vector2d x2)
    {
        Eigen::Matrix4d A;
        A.block<2, 4>(0, 0) = dltConstraintRows(p1, x1);
        A.block<2, 4>(2, 0) = dltConstraintRows(p2, x2);

        Eigen::JacobiSVD<Eigen::Matrix4d> svd(A, Eigen::ComputeFullV);
        Eigen::Vector4d h = svd.matrixV().col(3);

        if (!h.allFinite() || std::abs(h.w()) < 1e-9 * h.norm())
        {
            return std::nullopt;
        }

        Eigen::Vector3d X = h.head<3>() / h.w();
        if (!X.allFinite())
            return std::nullopt;
        return X;
    }

    double triangulationDegeneracy(
        const Eigen::Matrix<double, 3, 4> &p1,
        const Eigen::Matrix<double, 3, 4> &p2,
        const Eigen::Vector2d &x1,
        const Eigen::Vector2d &x2)
    {
        Eigen::Matrix4d A;
        A.block<2, 4>(0, 0) = dltConstraintRows(p1, x1);
        A.block<2, 4>(2, 0) = dltConstraintRows(p2, x2);

        Eigen::JacobiSVD<Eigen::Matrix4d> svd(A, Eigen::ComputeFullU);
        auto s = svd.singularValues();
        return s(2) / s(0);
    }
}

#endif