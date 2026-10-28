#ifndef EPIPOLAR_H
#define EPIPOLAR_H

#include <Eigen/StdVector>
#include <Eigen/Dense>
#include <vector>

#include "math/math_utils.h"

namespace Parallax
{
    struct Correspondence
    {
        Eigen::Vector2d x1;
        Eigen::Vector2d x2;
    };

    struct RelativePose
    {
        Eigen::Matrix3d R;
        Eigen::Vector3d t;
    };

    inline Eigen::Matrix3d essentialMatrix(Eigen::Matrix3d &r, Eigen::Vector3d &t)
    {
        return Math::skew(t) * r;
    }

    inline RelativePose calcReativePose(Eigen::Matrix3d &r1, Eigen::Vector3d &t1,
                                 Eigen::Matrix3d &r2, Eigen::Vector3d &t2)
    {
        Eigen::Matrix3d r = r2 * r1.transpose();
        return {r, r * t1};
    }

    inline Eigen::Matrix3d fundamentalFromEssential(Eigen::Matrix3d &k1,
                                             Eigen::Matrix3d &k2,
                                             Eigen::Matrix3d &e)
    {
        return k2.transpose().inverse() * e * k1.inverse();
    }

    inline Eigen::Matrix3f fundamentalFromPose(Eigen::Matrix3d &k1, Eigen::Matrix3d &k2,
                                        Eigen::Matrix3d &r, Eigen::Vector3d &t)
    {
        return fundamentalFromEssential(k1, k2, essentialMatrix(r, t));
    }

    inline Eigen::Matrix3f essentialFromFundamental(Eigen::Matrix3f &k1, Eigen::Matrix3f &k2, Eigen::Matrix3f &f)
    {
        return k2.transpose() * f * k1;
    }

    // 上面是已知相机参数重建点
    // 还在慢慢看 introduce to lenear algebra 大致知道是怎么计算的 但具体细节并不清楚

    struct NormalizedPoint
    {
        Eigen::Matrix3d T;
        std::vector<Eigen::Vector2d> points;
    };

    inline NormalizedPoint normalizedPoint(std::vector<Eigen::Vector2d> &in)
    {
        const double n = static_cast<double>(in.size());

        Eigen::Vector2d c(0.0, 0.0);
        for (const auto &p : in)
            c += p;
        c /= n;

        double mean_d = 0.0;
        for (const auto &p : in)
            mean_d += (p - c).norm();
        mean_d /= n;

        const double s = std::sqrt(2.0) / mean_d;

        Eigen::Matrix3d T;
        T << s, 0.0, -s * c.x(),
            0.0, s, -s * c.y(),
            0.0, 0.0, 1.0;

        std::vector<Eigen::Vector2d> out;
        out.reserve(in.size());
        for (const auto &p : in)
        {
            out.push_back((p - c) * s);
        }

        return {T, std::move(out)};
    }

    inline Eigen::Matrix3d fundamentalMatrix(std::vector<Correspondence> corr)
    {
        if (corr.size() < 8)
        {
            throw std::invalid_argument(
                "fundamentalMatrix: The number of point is less than eight");
        }

        std::vector<Eigen::Vector2d> pst1, pst2;
        pst1.reserve(corr.size());
        pst2.reserve(corr.size());
        for (const auto &c : corr)
        {
            pst1.push_back(c.x1);
            pst2.push_back(c.x2);
        }

        auto [t1, n1] = normalizedPoint(pst1);
        auto [t2, n2] = normalizedPoint(pst2);

        const int n = static_cast<int>(corr.size());
        Eigen::Matrix<double, Eigen::Dynamic, 9, Eigen::RowMajor> A(n, 9);
        for (int i = 0; i < n; i++)
        {
            const double x = n1[i].x(), y = n1[i].y();
            const double u = n2[i].x(), v = n2[i].y();
            A.row(i) << u * x, u * y, u, v * x, v * y, v, x, y, 1.0;
        }

        Eigen::JacobiSVD<Eigen::MatrixXd> svd(A, Eigen::ComputeFullV);
        Eigen::VectorXd f = svd.matrixV().col(8);

        Eigen::Matrix3d F;
        F << f(0), f(1), f(2),
            f(3), f(4), f(5),
            f(6), f(7), f(8);

        F = Math::project_to_rank2(F);
        return Eigen::Matrix3d(t2.transpose() * F * t1);
    }
}

#endif