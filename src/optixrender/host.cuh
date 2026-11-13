#ifndef HOST_H
#define HOST_H

#include <vector>
#include <cstddef>

#include "scene_data.h"

struct OptiXRender
{
    struct HostPrim
    {
        std::vector<std::byte> h_vertices;
        std::vector<std::byte> h_indices;
    };

    
};

#endif