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

        for (int y = 0; y < image.h; y++)
        {
            for (int x = 0; x < image.w; x++)
            {
                output << image.at(x, y, 0) * 255.0f << ' '
                       << image.at(x, y, 1) * 255.0f << ' '
                       << image.at(x, y, 2) * 255.0f << '\n';
            }
        }
    }
}

#endif
