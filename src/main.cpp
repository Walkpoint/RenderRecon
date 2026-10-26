#include <fstream>
#include <iostream>
#include <vector>

#include <Eigen/Dense>

#include "camera.h"
#include "sphere.h"
#include "core/image.h"
#include "io/ppm.h"

int main()
{
    constexpr int image_width = 640;
    constexpr int image_height = 480;
    constexpr float focal_length = 320.0f;

    const Eigen::Matrix3f rotation = Camera::cameraRotationMatrix(
        Eigen::Vector3f(0.0f, 0.0f, -1.0f),
        Eigen::Vector3f(0.0f, 1.0f, 0.0f));

    Eigen::Matrix3f intrinsics;
    intrinsics << focal_length, 0.0f, image_width * 0.5f,
        0.0f, focal_length, image_height * 0.5f,
        0.0f, 0.0f, 1.0f;

    const Camera::MVGCameraData camera(
        intrinsics,
        rotation,
        Eigen::Vector3f(0.0f, 0.0f, 0.0f));
    const Geo::Sphere sphere{
        Eigen::Vector3f(0.0f, 0.0f, -3.0f), 1.0f, 0u};

    std::ofstream ppmfile("test.ppm");

    Image image;
    image.w = image_width;
    image.h = image_height;
    image.data.resize(
        static_cast<size_t>(image.w) * image.h * image.channels);

    const Eigen::Vector3f white(0.9f, 0.9f, 0.9f);

    for (int y = 0; y < image_height; ++y)
    {
        for (int x = 0; x < image_width; ++x)
        {
            const Ray ray = Camera::pixelToRay(
                camera,
                static_cast<float>(x) + 0.5f,
                static_cast<float>(y) + 0.5f);

            HitRecord hit_record;
            const bool hit =
                Geo::hitSphere(sphere, ray, 0.0f, 1e30f, hit_record);
            image.at(x, y, 0) = hit_record.n.x(), image.at(x, y, 1) = hit_record.n.y(), image.at(x, y, 2) = hit_record.n.z();
        }
    }

    io::WritePPM_P3(ppmfile, image);

    std::cout << "Wrote test.ppm\n";
}
