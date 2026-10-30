#include <Eigen/StdVector>
#include <Eigen/Dense>
#include "parallax/epipolar.h"
#include "parallax/triangulation.h"
#include "camera.h"
#include "core/image.h"
#include "io/ppm.h"
#include "random.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace
{
    struct RenderCamera
    {
        Eigen::Matrix3d K;
        Eigen::Matrix3d R_world_to_camera;
        Eigen::Vector3d t_world_to_camera;
    };

    Image makeImage(int width, int height, const Eigen::Vector3f &background)
    {
        Image image;
        image.w = width;
        image.h = height;
        image.channels = 3;
        image.data.resize(
            static_cast<std::size_t>(width) * height * image.channels);

        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                image.at(x, y, 0) = background.x();
                image.at(x, y, 1) = background.y();
                image.at(x, y, 2) = background.z();
            }
        }
        return image;
    }

    void drawSplat(
        Image &image,
        int center_x,
        int center_y,
        int radius,
        const Eigen::Vector3f &color)
    {
        const int radius_squared = radius * radius;
        for (int dy = -radius; dy <= radius; ++dy)
        {
            for (int dx = -radius; dx <= radius; ++dx)
            {
                if (dx * dx + dy * dy > radius_squared)
                    continue;

                const int x = center_x + dx;
                const int y = center_y + dy;
                if (x < 0 || x >= image.w || y < 0 || y >= image.h)
                    continue;

                image.at(x, y, 0) = color.x();
                image.at(x, y, 1) = color.y();
                image.at(x, y, 2) = color.z();
            }
        }
    }

    void renderPointCloudPpm(
        const std::filesystem::path &output_path,
        const RenderCamera &camera,
        const std::vector<Parallax::TriangulatedPoint> &points_camera1,
        const std::vector<Eigen::Vector3f> &point_colors)
    {
        constexpr int image_width = 1280;
        constexpr int image_height = 720;
        constexpr int point_radius_px = 4;
        const Eigen::Vector3f background{0.94f, 0.90f, 0.78f};

        Image image = makeImage(image_width, image_height, background);

        int visible_count = 0;
        for (const auto &point : points_camera1)
        {
            const auto pixel = Camera::projectPoint(
                camera.K,
                camera.R_world_to_camera,
                camera.t_world_to_camera,
                point.point_camera1);
            if (!pixel)
                continue;

            const int center_x =
                static_cast<int>(std::floor(pixel->x()));
            const int center_y =
                static_cast<int>(std::floor(pixel->y()));
            if (center_x + point_radius_px < 0 ||
                center_x - point_radius_px >= image_width ||
                center_y + point_radius_px < 0 ||
                center_y - point_radius_px >= image_height)
            {
                continue;
            }

            drawSplat(
                image,
                center_x,
                center_y,
                point_radius_px,
                point_colors[point.correspondence_index]);
            ++visible_count;
        }

        std::ofstream output(output_path);
        io::WritePPM_P3(output, image);

        std::cout << "Wrote " << output_path.string()
                  << " with " << visible_count << " visible points\n";
    }
}

std::vector<Parallax::Correspondence> readPoints(std::ifstream &point_file, int n)
{
    if (!point_file)
        throw std::runtime_error("readPoints: input file is not open");

    std::vector<Parallax::Correspondence> uv_points;

    uv_points.reserve(n);

    for (int i = 0; i < n; i++)
    {
        Eigen::Vector2d x1;
        Eigen::Vector2d x2;
        if (!(point_file >> x1.x() >> x1.y() >> x2.x() >> x2.y()))
            throw std::runtime_error(
                "readPoints: failed to read correspondence " +
                std::to_string(i));

        uv_points.push_back({x1, x2});
    }
    return uv_points;
}

int main()
{
    std::ifstream points_file("points.txt");
    std::vector<Parallax::Correspondence> points =
        readPoints(points_file, 24);

    Eigen::Matrix3d f = Parallax::fundamentalMatrix(points);

    Eigen::Matrix3d k1;
    k1 << 320, 0, 320,
        0, 320, 240,
        0, 0, 1;

    Eigen::Matrix3d k2;
    k2 << 320, 0, 320,
        0, 320, 240,
        0, 0, 1;

    Eigen::Matrix3d e = Parallax::essentialFromFundamental(k1, k2, f);

    std::vector<std::pair<Eigen::Vector2d, Eigen::Vector2d>>
        normalized_camera_points;
    normalized_camera_points.reserve(points.size());
    for (const auto &point : points)
    {
        normalized_camera_points.push_back({Parallax::pixelToNormalizedCameraPoint(k1, point.x1),
                                            Parallax::pixelToNormalizedCameraPoint(k2, point.x2)});
    }

    const auto relative_pose_opt =
        Parallax::poseFromEssentialMatrix(e, normalized_camera_points);
    if (!relative_pose_opt)
    {
        std::cerr << "Could not recover a relative pose\n";
        return 1;
    }

    std::cout << "R:\n"
              << relative_pose_opt->R
              << "\nt:\n"
              << relative_pose_opt->t.transpose()
              << '\n';

    const Parallax::RelativePose &relative_pose = *relative_pose_opt;
    const std::vector<Parallax::TriangulatedPoint> points_camera1 =
        Parallax::triangulateCorrespondences(
            relative_pose,
            normalized_camera_points);

    double sum_error1 = 0.0;
    double sum_error2 = 0.0;
    double max_error1 = 0.0;
    double max_error2 = 0.0;
    std::size_t valid_count = 0;

    for (const auto &triangulated : points_camera1)
    {
        const Eigen::Vector2d &original_x1 =
            points[triangulated.correspondence_index].x1;
        const Eigen::Vector2d &original_x2 =
            points[triangulated.correspondence_index].x2;

        const auto reprojected_x1 = Camera::projectPoint(
            k1,
            Eigen::Matrix3d::Identity(),
            Eigen::Vector3d::Zero(),
            triangulated.point_camera1);
        const auto reprojected_x2 = Camera::projectPoint(
            k2,
            relative_pose.R,
            relative_pose.t,
            triangulated.point_camera1);

        if (!reprojected_x1 || !reprojected_x2)
            continue;

        const double error1 = (*reprojected_x1 - original_x1).norm();
        const double error2 = (*reprojected_x2 - original_x2).norm();

        sum_error1 += error1;
        sum_error2 += error2;
        max_error1 = std::max(max_error1, error1);
        max_error2 = std::max(max_error2, error2);
        ++valid_count;

        std::cout << triangulated.correspondence_index << ": "
                  << error1 << " " << error2 << " px\n";
    }

    if (valid_count > 0)
    {
        const double count =
            static_cast<double>(valid_count);
        std::cout << "mean reprojection error: "
                  << sum_error1 / count << " "
                  << sum_error2 / count << " px\n"
                  << "max reprojection error: "
                  << max_error1 << " "
                  << max_error2 << " px\n";
    }

    constexpr double kMaxExpectedErrorPx = 0.1;
    if (valid_count != points.size() ||
        max_error1 > kMaxExpectedErrorPx ||
        max_error2 > kMaxExpectedErrorPx)
    {
        std::cerr << "Reprojection validation failed\n";
        return 1;
    }

    std::cout << "Reprojection validation passed\n";

    constexpr int output_width = 1280;
    constexpr int output_height = 720;
    constexpr double output_focal_length_px = 480.0;
    Eigen::Matrix3d output_k;
    output_k << output_focal_length_px, 0.0, output_width * 0.5,
        0.0, output_focal_length_px, output_height * 0.5,
        0.0, 0.0, 1.0;

    std::vector<Eigen::Vector3f> point_colors(points.size());
    for (std::size_t i = 0; i < point_colors.size(); ++i)
    {
        unsigned int seed =
            0x9e3779b9u ^ static_cast<unsigned int>(i * 747796405u);
        point_colors[i] = Eigen::Vector3f{
            0.15f + 0.80f * random_float(seed),
            0.15f + 0.80f * random_float(seed),
            0.15f + 0.80f * random_float(seed)};
    }

    Eigen::Vector3d cloud_centroid = Eigen::Vector3d::Zero();
    for (const auto &point : points_camera1)
        cloud_centroid += point.point_camera1;
    cloud_centroid /= static_cast<double>(points_camera1.size());

    double cloud_radius = 0.0;
    for (const auto &point : points_camera1)
    {
        cloud_radius = std::max(
            cloud_radius,
            (point.point_camera1 - cloud_centroid).norm());
    }
    if (cloud_radius <= 1e-12)
        throw std::runtime_error(
            "main: point cloud has zero spatial extent");

    const Eigen::Vector3d view_offset_direction =
        Eigen::Vector3d(1.0, -0.65, -1.2).normalized();
    const Eigen::Vector3d view_center =
        cloud_centroid + view_offset_direction * cloud_radius * 3.0;
    const Eigen::Vector3d view_up{0.0, -1.0, 0.0};

    const Eigen::Matrix3f view_rotation_float =
        Camera::makeWorldToCameraLookAt(
            (cloud_centroid - view_center).cast<float>(),
            view_up.cast<float>());

    const RenderCamera camera1{
        output_k,
        Eigen::Matrix3d::Identity(),
        Eigen::Vector3d::Zero()};
    const RenderCamera camera2{
        output_k,
        relative_pose.R,
        relative_pose.t};
    const RenderCamera camera3{
        output_k,
        view_rotation_float.cast<double>(),
        -view_rotation_float.cast<double>() * view_center};

    const std::filesystem::path output_directory =
        std::filesystem::path("out") / "render";
    std::filesystem::create_directories(output_directory);

    std::cout << "Output directory: "
              << std::filesystem::absolute(output_directory).string()
              << '\n';

    renderPointCloudPpm(
        output_directory / "points_camera1.ppm",
        camera1,
        points_camera1,
        point_colors);
    renderPointCloudPpm(
        output_directory / "points_camera2.ppm",
        camera2,
        points_camera1,
        point_colors);
    renderPointCloudPpm(
        output_directory / "points_oblique.ppm",
        camera3,
        points_camera1,
        point_colors);
}
