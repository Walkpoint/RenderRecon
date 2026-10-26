#ifndef PPM_H
#define PPM_H

#include <fstream>
#include "core/image.h"

namespace io
{
    void WritePPM_P3(std::ofstream &output, Image &image)
    {
        if (!output)
        {
            throw std::runtime_error("Write PPM:Could not open image file");
        }

        output << "P3\n"
               << image.w << ' ' << image.h << "\n255\n";

        const auto to_byte = [](float value)
        {
            value = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
            return static_cast<int>(value * 255.0f + 0.5f);
        };

        for (int y = 0; y < image.h; y++)
        {
            for (int x = 0; x < image.w; x++)
            {
                output << to_byte(image.at(x, y, 0)) << ' '
                       << to_byte(image.at(x, y, 1)) << ' '
                       << to_byte(image.at(x, y, 2)) << '\n';
            }
        }
    }
}

#endif
