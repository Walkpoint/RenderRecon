#ifndef DEVICE_H
#define DEVICE_H

#include <cuda/buffer>
#include <cstddef>

#include <vector>
#include <stdexcept>
#include <iostream>

namespace OptiXRender
{
    struct DevicePrim
    {
        cuda::device_buffer<std::byte> d_vertices_;
        cuda::device_buffer<std::byte> d_indices_;
    };

    bool hostBufferToDeviceBuffer(
        cuda::device_buffer<std::byte> &d_buffer,
        const std::vector<std::byte> &h_buffer,
        cuda::stream_ref stream)
    {
        if (h_buffer.empty())
        {
            std::cerr << "hostBufferToDeviceBuffer: Unable to create DeviceBuffer" << std::endl;
            return false;
        }

        auto pool = cuda::device_default_memory_pool(cuda::devices[0]);

        d_buffer = cuda::make_buffer<std::byte>(
            stream, pool, h_buffer.begin(), h_buffer.end());

        return true;
    }
}

#endif