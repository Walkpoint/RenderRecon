#ifndef SPHERE_H
#define SPHERE_H

#include "Eigen/StdVector"
#include "ray.h"
#include "random.h"
#include "math.h"

namespace Geo
{
    struct Sphere
    {
        Eigen::Vector3f center_world;
        float radius;
        unsigned int material_id;
    };

    inline bool hitSphere(
        const Sphere &sphere,
        const Ray &ray,
        float ray_parameter_min,
        float ray_parameter_max,
        HitRecord &hit_record)
    {
        const Eigen::Vector3f origin_to_center_world =
            ray.origin_world - sphere.center_world;
        const float a =
            ray.direction_world.dot(ray.direction_world);
        const float half_b =
            origin_to_center_world.dot(ray.direction_world);
        const float c =
            origin_to_center_world.dot(origin_to_center_world) -
            sphere.radius * sphere.radius;
        const float d = half_b * half_b - a * c;

        if (d < 0.0f)
            return false;

        const float sqrtD = sqrtf(d);
        float ray_parameter = (-half_b - sqrtD) / a;

        if (ray_parameter < ray_parameter_min ||
            ray_parameter > ray_parameter_max)
        {
            ray_parameter = (-half_b + sqrtD) / a;
            if (ray_parameter < ray_parameter_min ||
                ray_parameter > ray_parameter_max)
                return false;
        }

        hit_record.ray_parameter = ray_parameter;
        hit_record.point_world =
            ray.origin_world + ray.direction_world * ray_parameter;
        hit_record.normal_world =
            (hit_record.point_world - sphere.center_world) /
            sphere.radius;
        hit_record.material_id = sphere.material_id;
        return true;
    }

    Eigen::Vector3f reflect(const Eigen::Vector3f v, const Eigen::Vector3f n)
    {
        return v - 2 * v.dot(n) * n;
    }

    struct LambertianMaterial
    {
        Eigen::Vector3f albedo;
    };

    Ray scatterLambertian(
        const Ray &ray_in,
        const HitRecord &hit_record,
        Eigen::Vector3f &throughput,
        const LambertianMaterial &material,
        unsigned int &seed)
    {
        Eigen::Vector3f facing_normal_world =
            hit_record.normal_world;
        if (facing_normal_world.dot(ray_in.direction_world) > 0.0f)
            facing_normal_world = -facing_normal_world;

        throughput = throughput.cwiseProduct(material.albedo);
        Eigen::Vector3f scatter_dir =
            facing_normal_world + random_unit_vector(seed);
        if (scatter_dir.squaredNorm() <= 1e-12f)
            scatter_dir = facing_normal_world;

        scatter_dir.normalize();
        return Ray{
            hit_record.point_world + facing_normal_world * 0.001f,
            scatter_dir};
    }
}

#endif
