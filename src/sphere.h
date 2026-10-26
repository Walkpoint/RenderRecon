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
        Eigen::Vector3f center;
        float radius;
        unsigned int materialID;
    };

    inline bool hitSphere(const Sphere &s, const Ray &r, float tMin, float tMax, HitRecord &rec)
    {
        Eigen::Vector3f oc = r.orig - s.center;
        const float a = r.dir.dot(r.dir);
        const float half_b = oc.dot(r.dir);
        const float c = oc.dot(oc) - s.radius * s.radius;
        const float d = half_b * half_b - a * c;

        if (d < 0.0f)
            return false;

        const float sqrtD = sqrtf(d);
        float t = (-half_b - sqrtD) / a;

        if (t < tMin || t > tMax)
        {
            t = (-half_b + sqrtD) / a;
            if (t < tMin || t > tMax)
                return false;
        }

        rec.t = t;
        rec.p = r.orig + r.dir * t;
        rec.n = (rec.p - s.center) / s.radius;
        rec.materialID = s.materialID;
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

    Ray ScatterLambertian(
        const Ray &rayIn,
        const HitRecord &rec,
        Eigen::Vector3f &atten,
        const LambertianMaterial &material,
        unsigned int &seed)
    {
        Eigen::Vector3f normal = rec.n;
        if (normal.dot(rayIn.dir) > 0.0f)
            normal = -normal;

        atten = atten.cwiseProduct(material.albedo);
        Eigen::Vector3f scatter_dir = normal + random_unit_vector(seed);
        if (scatter_dir.squaredNorm() <= 1e-12f)
            scatter_dir = normal;

        scatter_dir.normalize();
        return Ray{rec.p + normal * 0.001f, scatter_dir};
    }
}

#endif
