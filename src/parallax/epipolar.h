#ifndef EPIPOLAR_H
#define EPIPOLAR_H

#include <array>
#include <cstddef>
#include <cmath>
#include <Eigen/StdVector>
#include <Eigen/Dense>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "math/math_utils.h"
#include "parallax/triangulation.h"

namespace Parallax
{
    // 多视角几何的矩阵内部类型统一用 double 不用 float

    struct Correspondence
    {
        Eigen::Vector2d x1;
        Eigen::Vector2d x2;
    };

    struct RelativePose
    {
        // Transforms a point from camera 1 to camera 2:
        //     x_camera2 = R * x_camera1 + t
        // R rotates camera-1 coordinates into camera-2 coordinates.
        // t is the translation expressed in camera-2 coordinates.
        // When recovered from an essential matrix, its scale is unknown.
        Eigen::Matrix3d R;
        Eigen::Vector3d t;
    };

    struct TriangulatedPoint
    {
        // Index of the original correspondence represented by point_camera1.
        std::size_t correspondence_index;
        Eigen::Vector3d point_camera1;
    };

    inline Eigen::Matrix3d essentialMatrix(const RelativePose &pose)
    {
        return Math::skew(pose.t) * pose.R;
    }

    inline RelativePose calcReativePose(Eigen::Matrix3d &r1, Eigen::Vector3d &t1,
                                        Eigen::Matrix3d &r2, Eigen::Vector3d &t2)
    {
        Eigen::Matrix3d r = r2 * r1.transpose();
        return {r, t2 - r * t1};
    }

    inline Eigen::Matrix3d fundamentalFromEssential(
        const Eigen::Matrix3d &k1,
        const Eigen::Matrix3d &k2,
        const Eigen::Matrix3d &e)
    {
        return k2.transpose().inverse() * e * k1.inverse();
    }

    inline Eigen::Matrix3d fundamentalFromPose(
        const Eigen::Matrix3d &k1,
        const Eigen::Matrix3d &k2,
        const RelativePose &pose)
    {
        return fundamentalFromEssential(k1, k2, essentialMatrix(pose));
    }

    inline Eigen::Matrix3d essentialFromFundamental(
        const Eigen::Matrix3d &k1,
        const Eigen::Matrix3d &k2,
        const Eigen::Matrix3d &f)
    {
        return k2.transpose() * f * k1;
    }

    inline std::vector<TriangulatedPoint> triangulateCorrespondences(
        const RelativePose &pose,
        const std::vector<std::pair<Eigen::Vector2d, Eigen::Vector2d>>
            &normalized_camera_points)
    {
        if (normalized_camera_points.empty())
            throw std::invalid_argument(
                "triangulateCorrespondences: normalized points are empty");

        Eigen::Matrix<double, 3, 4> P1;
        P1 << 1, 0, 0, 0,
            0, 1, 0, 0,
            0, 0, 1, 0;

        Eigen::Matrix<double, 3, 4> P2;
        P2.block<3, 3>(0, 0) = pose.R;
        P2.block<3, 1>(0, 3) = pose.t;

        std::vector<TriangulatedPoint> points_camera1;
        points_camera1.reserve(normalized_camera_points.size());

        for (std::size_t i = 0; i < normalized_camera_points.size(); ++i)
        {
            const auto &[normalized_x1, normalized_x2] =
                normalized_camera_points[i];
            const auto X_opt =
                triangulateDLT(P1, P2, normalized_x1, normalized_x2);

            if (!X_opt)
                continue;

            const Eigen::Vector3d X_camera2 = pose.R * (*X_opt) + pose.t;
            if (X_opt->z() <= 0.0 || X_camera2.z() <= 0.0)
                continue;

            points_camera1.push_back({i, *X_opt});
        }

        return points_camera1;
    }

    // 上面是已知相机参数重建点
    // 还在慢慢看 introduce to lenear algebra 大致知道是怎么计算的 但具体细节并不清楚

    struct HartleyNormalization
    {
        // Used only to condition the eight-point design matrix.
        // This is separate from K^-1 conversion to camera coordinates.
        Eigen::Matrix3d transform;
        std::vector<Eigen::Vector2d> points;
    };

    // Applies Hartley normalization independently to one image's points.
    inline HartleyNormalization hartleyNormalizePoints(
        const std::vector<Eigen::Vector2d> &in)
    {
        if (in.empty())
            throw std::invalid_argument(
                "hartleyNormalizePoints: input points are empty");

        const double n = static_cast<double>(in.size());

        Eigen::Vector2d c(0.0, 0.0);
        for (const auto &p : in)
        {
            if (!p.allFinite())
                throw std::invalid_argument(
                    "hartleyNormalizePoints: input contains non-finite points");
            c += p;
        }
        c /= n;

        double mean_d = 0.0;
        for (const auto &p : in)
            mean_d += (p - c).norm();
        mean_d /= n;

        if (mean_d <= 1e-12)
            throw std::invalid_argument(
                "hartleyNormalizePoints: all points are coincident");

        const double s = std::sqrt(2.0) / mean_d;

        Eigen::Matrix3d transform;
        transform << s, 0.0, -s * c.x(),
            0.0, s, -s * c.y(),
            0.0, 0.0, 1.0;

        std::vector<Eigen::Vector2d> out;
        out.reserve(in.size());
        for (const auto &p : in)
        {
            out.push_back((p - c) * s);
        }

        return {transform, std::move(out)};
    }

    inline Eigen::Matrix3d fundamentalMatrix(std::vector<Correspondence> corr)
    {
        if (corr.size() < 8)
        {
            throw std::invalid_argument(
                "fundamentalMatrix: The number of point is less than eight");
        }

        std::vector<Eigen::Vector2d> image_points1, image_points2;
        image_points1.reserve(corr.size());
        image_points2.reserve(corr.size());
        for (const auto &c : corr)
        {
            image_points1.push_back(c.x1);
            image_points2.push_back(c.x2);
        }

        auto [hartley_transform1, hartley_points1] =
            hartleyNormalizePoints(image_points1);
        auto [hartley_transform2, hartley_points2] =
            hartleyNormalizePoints(image_points2);

        const int n = static_cast<int>(corr.size());
        Eigen::Matrix<double, Eigen::Dynamic, 9, Eigen::RowMajor> A(n, 9);
        for (int i = 0; i < n; i++)
        {
            const double x = hartley_points1[i].x();
            const double y = hartley_points1[i].y();
            const double u = hartley_points2[i].x();
            const double v = hartley_points2[i].y();
            A.row(i) << u * x, u * y, u, v * x, v * y, v, x, y, 1.0;
        }

        Eigen::JacobiSVD<Eigen::MatrixXd> svd(A, Eigen::ComputeFullV);
        const Eigen::VectorXd singular_values = svd.singularValues();
        if (!singular_values.allFinite() || singular_values(0) <= 0.0)
            throw std::invalid_argument(
                "fundamentalMatrix: invalid design matrix");
        if (singular_values(7) <= 1e-12 * singular_values(0))
            throw std::invalid_argument(
                "fundamentalMatrix: degenerate point configuration");

        Eigen::VectorXd f = svd.matrixV().col(8);

        Eigen::Matrix3d F;
        F << f(0), f(1), f(2),
            f(3), f(4), f(5),
            f(6), f(7), f(8);

        F = Math::project_to_rank2(F);
        return Eigen::Matrix3d(
            hartley_transform2.transpose() * F * hartley_transform1);
    }

    // Converts a pixel to normalized camera coordinates: K^-1 [u, v, 1].
    inline Eigen::Vector2d pixelToNormalizedCameraPoint(
        const Eigen::Matrix3d &k,
        const Eigen::Vector2d &pixel)
    {
        const Eigen::Vector3d x = k.inverse() * Eigen::Vector3d(pixel.x(), pixel.y(), 1.0);

        if (!x.allFinite() || std::abs(x.z()) < 1e-12)
            throw std::invalid_argument(
                "pixelToNormalizedCameraPoint: invalid intrinsic matrix "
                "or pixel");

        return x.hnormalized();
    }

    inline std::optional<RelativePose> poseFromEssentialMatrix(
        const Eigen::Matrix3d &e,
        const std::vector<std::pair<Eigen::Vector2d, Eigen::Vector2d>>
            &normalized_camera_points)
    {
        if (normalized_camera_points.empty())
            throw std::invalid_argument(
                "poseFromEssentialMatrix: normalized points are empty");

        for (const auto &[normalized_x1, normalized_x2] :
             normalized_camera_points)
        {
            if (!normalized_x1.allFinite() || !normalized_x2.allFinite())
                throw std::invalid_argument(
                    "poseFromEssentialMatrix: normalized points contain "
                    "non-finite values");
        }

        Eigen::JacobiSVD<Eigen::Matrix3d> svd(e, Eigen::ComputeFullU |
                                                     Eigen::ComputeFullV);
        const Eigen::Vector3d singular_values = svd.singularValues();
        if (!e.allFinite() || !singular_values.allFinite() ||
            singular_values(0) <= 0.0)
            throw std::invalid_argument(
                "poseFromEssentialMatrix: invalid essential matrix");
        if (singular_values(1) <= 1e-12 * singular_values(0))
            throw std::invalid_argument(
                "poseFromEssentialMatrix: essential matrix is rank deficient");

        Eigen::Matrix3d U = svd.matrixU();
        Eigen::Matrix3d V = svd.matrixV();

        if (U.determinant() < 0)
            U.col(2) *= -1.0;
        if (V.determinant() < 0)
            V.col(2) *= -1.0;

        Eigen::Matrix3d W;
        W << 0, -1, 0,
            1, 0, 0,
            0, 0, 1;

        Eigen::Matrix3d R1 = U * W * V.transpose();
        Eigen::Matrix3d R2 = U * W.transpose() * V.transpose();
        Eigen::Vector3d t = U.col(2);

        const std::array<RelativePose, 4> candidates = {{{R1, t},
                                                         {R1, -t},
                                                         {R2, t},
                                                         {R2, -t}}};

        Eigen::Matrix<double, 3, 4> P1;
        P1 << 1, 0, 0, 0,
            0, 1, 0, 0,
            0, 0, 1, 0;

        int best_idx = -1, best_count = -1;

        for (int i = 0; i < 4; i++)
        {
            Eigen::Matrix<double, 3, 4> P2;
            P2.block<3, 3>(0, 0) = candidates[i].R;
            P2.block<3, 1>(0, 3) = candidates[i].t;

            int count = 0;
            for (const auto &[normalized_x1, normalized_x2] :
                 normalized_camera_points)
            {
                auto X_opt = triangulateDLT(
                    P1, P2, normalized_x1, normalized_x2);
                if (!X_opt)
                    continue;
                const Eigen::Vector3d &X = *X_opt;
                const Eigen::Vector3d X_camera2 =
                    candidates[i].R * X + candidates[i].t;
                if (X.z() <= 0.0 || X_camera2.z() <= 0.0)
                    continue;
                ++count;
            }
            if (count > best_count)
            {
                best_count = count;
                best_idx = i;
            }
        }

        if (best_idx < 0 || best_count == 0)
            return std::nullopt;
        return candidates[best_idx];
    }

}

#endif
