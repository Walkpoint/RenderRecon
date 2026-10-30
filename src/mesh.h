#ifndef MESH_H
#define MESH_H

#include <vector>
#include <Eigen/Dense>
#include <Eigen/StdVector>
#include <cstdint>

struct MeshPrimitive
{
    std::vector<Eigen::Vector3f> positions;
    std::vector<std::uint32_t> indices;
};

#endif