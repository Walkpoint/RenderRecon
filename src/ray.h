#ifndef RAY_H
#define RAY_H

#include <Eigen/StdVector>

struct HitRecord
{
    float t;           // 射线参数
    Eigen::Vector3f p; // 交点
    Eigen::Vector3f n; // 法线
    int materialID;
};

struct Ray
{
    Eigen::Vector3<float> orig;
    Eigen::Vector3<float> dir;
};

#endif