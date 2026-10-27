#ifndef RAY_H
#define RAY_H

#include <Eigen/StdVector>

struct HitRecord
{
    float ray_parameter;
    Eigen::Vector3f point_world;
    Eigen::Vector3f normal_world;
    int material_id;
};

struct Ray
{
    Eigen::Vector3f origin_world;
    
    Eigen::Vector3f direction_world;
};

#endif
