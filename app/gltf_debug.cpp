#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

#include <Eigen/StdVector>
#include <Eigen/Dense>

#include "io/gltfloader.h"
#include "scene_data.h"
#include "io/ppm.h"
#include "core/image.h"
#include "point_splat.h"
#include "camera/camerageometry.h"
#include "random.h"

int main()
{
    std::ofstream output_file("renderfile.ppm");

    const SceneData scene = io::readGLTF("suzanne.glb");

    std::vector<Eigen::Vector3f> positions;
    for (const SceneNode &node : scene.nodes)
    {
        for (const std::uint32_t mesh_idx : node.mesh_idx)
        {
            const MeshPrimitive &mesh =
                scene.mesh.at(mesh_idx);

            for (const Eigen::Vector3f &position_local :
                 mesh.positions)
            {
                const Eigen::Vector3f position_world =
                    node.local_to_world * position_local;

                positions.push_back(position_world);
            }
        }
    }

    if (positions.empty())
        throw std::runtime_error("main: loaded scene has no vertices");

    Eigen::Vector3f bounds_min =
        Eigen::Vector3f::Constant(std::numeric_limits<float>::max());
    Eigen::Vector3f bounds_max =
        Eigen::Vector3f::Constant(std::numeric_limits<float>::lowest());

    for (const Eigen::Vector3f &position : positions)
    {
        bounds_min = bounds_min.cwiseMin(position);
        bounds_max = bounds_max.cwiseMax(position);
    }

    const Eigen::Vector3f cloud_center =
        (bounds_min + bounds_max) * 0.5f;
    float cloud_radius = 0.0f;
    for (const Eigen::Vector3f &position : positions)
    {
        cloud_radius = std::max(
            cloud_radius,
            (position - cloud_center).norm());
    }
    if (cloud_radius <= 1e-6f)
        throw std::runtime_error("main: loaded scene has zero extent");

    constexpr int image_width = 640;
    constexpr int image_height = 480;
    constexpr float focal_length_px = 320.0f;

    const Eigen::Matrix3f K = Camera::makeIntrinsicMatrix(
        focal_length_px,
        focal_length_px,
        image_width * 0.5f,
        image_height * 0.5f);

    const float half_vertical_fov_radians =
        std::atan((image_height * 0.5f) / focal_length_px);
    const float view_distance =
        cloud_radius / std::sin(half_vertical_fov_radians) * 1.25f;
    const Eigen::Vector3f view_offset_direction =
        Eigen::Vector3f{0.15f, 0.12f, 1.0f}.normalized();
    const Eigen::Vector3f camera_center =
        cloud_center + view_offset_direction * view_distance;
    const Eigen::Vector3f up_world{0.0f, 1.0f, 0.0f};
    const Eigen::Matrix3f R_world_to_camera =
        Camera::makeWorldToCameraLookAt(
            cloud_center - camera_center,
            up_world);
    const Eigen::Vector3f t_world_to_camera =
        -R_world_to_camera * camera_center;

    const Camera::CameraView camera(
        K,
        R_world_to_camera,
        t_world_to_camera);

    const Eigen::Matrix3d K64 = camera.K.cast<double>();
    const Eigen::Matrix3d R64 =
        camera.R_world_to_camera.cast<double>();
    const Eigen::Vector3d t64 =
        camera.t_world_to_camera.cast<double>();

    std::cout << "World bounds min: "
              << bounds_min.transpose() << '\n'
              << "World bounds max: "
              << bounds_max.transpose() << '\n'
              << "Cloud center: "
              << cloud_center.transpose() << '\n'
              << "Cloud radius: " << cloud_radius << '\n'
              << "Camera center: "
              << camera_center.transpose() << "\n"
              << "K:\n" << camera.K << "\n"
              << "R:\n" << camera.R_world_to_camera << "\n"
              << "t: " << camera.t_world_to_camera.transpose()
              << '\n';

    std::vector<PointSplat::ScreenPoint> screen;
    screen.reserve(positions.size());

    for (std::size_t i = 0; i < positions.size(); ++i)
    {
        const auto point_uv_optional = Camera::projectPoint(
            K64,
            R64,
            t64,
            positions[i].cast<double>());

        if (!point_uv_optional)
            continue;

        unsigned int seed =
            0x9e3779b9u ^ static_cast<unsigned int>(i * 747796405u);
        const Eigen::Vector3f color =
            {0.15f + 0.80f * random_float(seed),
             0.15f + 0.80f * random_float(seed),
             0.15f + 0.80f * random_float(seed)};
        screen.push_back({*point_uv_optional, color, 2.0f});
    }

    const Eigen::Vector3f background_color = {0.94f, 0.90f, 0.78f};

    Image image = makeImage(
        image_width,
        image_height,
        background_color);

    for (const PointSplat::ScreenPoint &point : screen)
        PointSplat::drawSplat(image, point);

    io::WritePPM_P3(output_file, image);

    std::cout << "Projected vertices: "
              << screen.size() << " / " << positions.size()
              << "\nWrote renderfile.ppm\n";
}
