#ifndef IMAGE_H
#define IMAGE_H

#include <cstddef>
#include <vector>

#include <Eigen/Dense>

struct Image
{
    int w = 0, h = 0, channels = 3;
    std::vector<float> data;

    float *dataPtr() { return data.data(); }
    const float *dataPtr() const { return data.data(); }
    size_t size() const { return data.size(); }

    float *rowPtr(int y) { return data.data() + size_t(y) * w * channels; }
    const float *rowPtr(int y) const { return data.data() + size_t(y) * w * channels; }

    float &at(int x, int y, int c = 0) { return data[(size_t(y) * w + x) * channels + c]; }
    const float &at(int x, int y, int c = 0) const { return data[(size_t(y) * w + x) * channels + c]; }
};

inline Image makeImage(
    int width,
    int height,
    const Eigen::Vector3f &background)
{
    Image image;
    image.w = width;
    image.h = height;
    image.channels = 3;
    image.data.resize(
        static_cast<std::size_t>(width) * height * image.channels);

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            image.at(x, y, 0) = background.x();
            image.at(x, y, 1) = background.y();
            image.at(x, y, 2) = background.z();
        }
    }
    return image;
}

#endif
