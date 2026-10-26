#ifndef RENDER_H
#define REMDER_H

#include "ray.h"
#include "camera.h"
#include "Eigen/stdVector"
#include "Eigen/Dense"

namespace Render
{
    struct renderMatrix
    {
        Eigen::Matrix4f view;
        Eigen::Matrix4f proj;
    };

    

}
#endif