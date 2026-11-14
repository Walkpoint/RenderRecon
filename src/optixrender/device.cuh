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

    cuda::device_buffer<std::byte> hostBufferToDeviceBuffer(
        const std::vector<std::byte> &h_buffer)
    {
        const cuda::stream_ref stream{cudaStream_t{}};
        auto pool = cuda::device_default_memory_pool(cuda::devices[0]);

        return cuda::make_buffer<std::byte>(
            stream, pool, h_buffer.begin(), h_buffer.end());
    }
}

#endif
