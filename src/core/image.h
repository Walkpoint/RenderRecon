#ifndef IMAGE_H
#define IMAGE_H

#include <vector>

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

#endif