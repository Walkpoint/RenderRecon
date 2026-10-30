#ifndef POINT_SPLAT
#define POINT_SPLAT

#include <algorithm>
#include <cmath>

#include <Eigen/StdVector>
#include <Eigen/Dense>

#include "core/image.h"
#include "io/ppm.h"

namespace PointSplat
{
    struct ScreenPoint
    {
        Eigen::Vector2d pixel;
        Eigen::Vector3f color;
        float radius_px;
    };

    inline void drawSplat(
        Image &image,
        ScreenPoint point)
    {
        const int radius_px = std::max(
            0, static_cast<int>(std::ceil(point.radius_px)));
        const int radius_squared = radius_px * radius_px;
        const int center_x =
            static_cast<int>(std::floor(point.pixel.x()));
        const int center_y =
            static_cast<int>(std::floor(point.pixel.y()));

        for (int dy = -radius_px; dy <= radius_px; ++dy)
        {
            for (int dx = -radius_px; dx <= radius_px; ++dx)
            {
                if (dx * dx + dy * dy > radius_squared)
                    continue;

                const int x = center_x + dx;
                const int y = center_y + dy;
                if (x < 0 || x >= image.w || y < 0 || y >= image.h)
                    continue;

                image.at(x, y, 0) = point.color.x();
                image.at(x, y, 1) = point.color.y();
                image.at(x, y, 2) = point.color.z();
            }
        }
    }
}

#endif
