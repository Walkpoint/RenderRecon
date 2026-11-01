#include <fstream>
#include <iostream>
#include <vector>

#include <Eigen/Dense>

#include "camera/camerageometry.h"
#include "random.h"
#include "sphere.h"
#include "core/image.h"
#include "io/ppm.h"

int main()
{
    constexpr int image_width = 640;
    constexpr int image_height = 480;
    constexpr float focal_length_px = 320.0f;

    const int sample_count = 50;
    const int max_depth = 50;

    // This scene uses X right, Y up, Z backward; the camera looks along -Z.
    // World axes are separate from Camera's OpenCV/COLMAP camera axes.
    const Eigen::Matrix3f R_world_to_camera =
        Camera::makeWorldToCameraLookAt(
            Eigen::Vector3f(0.0f, 0.0f, -1.0f),
            Eigen::Vector3f(0.0f, 1.0f, 0.0f));

    const Eigen::Matrix3f K = Camera::makeIntrinsicMatrix(
        focal_length_px,
        focal_length_px,
        image_width * 0.5f,
        image_height * 0.5f);

    const Camera::CameraView camera(
        K,
        R_world_to_camera,
        Eigen::Vector3f(0.0f, 0.0f, 0.0f));
    const Geo::Sphere blue_sphere{
        Eigen::Vector3f(0.0f, 0.0f, -3.0f), 1.0f, 0u};
    const Geo::Sphere red_floor{
        Eigen::Vector3f(0.0f, -1001.0f, -3.0f), 1000.0f, 1u};

    std::ofstream ppmfile("test.ppm");

    Image image;
    image.w = image_width;
    image.h = image_height;
    image.data.resize(
        static_cast<size_t>(image.w) * image.h * image.channels);

    const Geo::LambertianMaterial blue_material = {{0.15f, 0.35f, 0.95f}};
    const Geo::LambertianMaterial red_material = {{0.9f, 0.08f, 0.08f}};

#pragma omp parallel for schedule(dynamic, 4)
    for (int y = 0; y < image_height; ++y)
    {
        for (int x = 0; x < image_width; ++x)
        {
            Eigen::Vector3f pixel = Eigen::Vector3f::Zero();
            unsigned int seed =
                static_cast<unsigned int>(x) * 1973u +
                static_cast<unsigned int>(y) * 9277u + 26699u;

            for (int sample = 0; sample < sample_count; ++sample)
            {
                Ray ray = Camera::pixelToRay(
                    camera,
                    static_cast<float>(x) + random_float(seed),
                    static_cast<float>(y) + random_float(seed));
                Eigen::Vector3f throughput = Eigen::Vector3f::Ones();
                Eigen::Vector3f sample_color = Eigen::Vector3f::Zero();

                for (int depth = 0; depth < max_depth; ++depth)
                {
                    HitRecord rec;
                    bool hit = false;
                    const Geo::LambertianMaterial *material = nullptr;

                    HitRecord blue_rec;
                    if (Geo::hitSphere(
                            blue_sphere, ray, 0.0f, 1e30f, blue_rec))
                    {
                        rec = blue_rec;
                        hit = true;
                        material = &blue_material;
                    }

                    HitRecord floor_rec;
                    if (Geo::hitSphere(
                            red_floor,
                            ray,
                            0.0f,
                            hit ? rec.ray_parameter : 1e30f,
                            floor_rec))
                    {
                        rec = floor_rec;
                        hit = true;
                        material = &red_material;
                    }

                    if (hit)
                    {
                        ray = Geo::scatterLambertian(
                            ray, rec, throughput, *material, seed);
                    }
                    else
                    {
                        const float sky_blend =
                            0.5f * (ray.direction_world.y() + 1.0f);
                        const Eigen::Vector3f background =
                            (1.0f - sky_blend) *
                                Eigen::Vector3f{1.0f, 1.0f, 1.0f} +
                            sky_blend *
                                Eigen::Vector3f{0.5f, 0.7f, 1.0f};
                        sample_color =
                            throughput.cwiseProduct(background);
                        break;
                    }
                }

                pixel += sample_color;
            }

            pixel /= static_cast<float>(sample_count);
            image.at(x, y, 0) = pixel.x();
            image.at(x, y, 1) = pixel.y();
            image.at(x, y, 2) = pixel.z();
        }
    }

    io::WritePPM_P3(ppmfile, image);

    std::cout << "Wrote test.ppm\n";
}
