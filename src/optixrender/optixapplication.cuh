#ifndef OPTIX_APPLICATION
#define OPTIX_APPLICATION

#include <iostream>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

#include <optix_function_table_definition.h>
#include <optix_stubs.h>

#include <optix.h>
#include <cuda_runtime.h>
#include <cuda.h>
#include <cuda/buffer>
#include <cuda/stream>

#include <Eigen/StdVector>
#include <Eigen/Dense>

#include "scene_data.h"
#include "io/gltfloader.h"
#include "cudacheck.cuh"
#include "optixrender/vectormath.cuh"

#include "optixrender/device.cuh"
#include "optixrender/host.cuh"

namespace OptiXRender
{
    struct LaughPrams
    {
        OptixTraversableHandle d_ias_handle;
    };

    void run()
    {
        CUDA_CHECK(cudaFree(0));
        OPTIX_CHECK(optixInit());

        OptixDeviceContext context;
        OptixDeviceContextOptions context_option = {};
        OPTIX_CHECK(optixDeviceContextCreate(
            0,
            &context_option,
            &context));

        cuda::stream upload_stream{cuda::device_ref{0}};
        cuda::device_memory_pool_ref upload_pool =
            cuda::device_default_memory_pool(cuda::devices[0]);

        std::optional<cuda::device_buffer<OptixInstance>>
            d_instances;
        std::optional<cuda::device_buffer<std::byte>>
            d_ias_temp;
        std::optional<cuda::device_buffer<std::byte>>
            d_ias_output;
        OptixTraversableHandle ias_handle = 0;

        SceneData scene_data = io::readGLTF("Suzanne.glb");

        static_assert(sizeof(Eigen::Vector3f) == sizeof(float3));

        std::vector<HostMesh> host_meshes;
        for (Mesh &mesh : scene_data.meshes)
        {
            HostMesh host_mesh;
            for (Primitive &prim : mesh.primitives)
            {
                HostPrim host_prim;
                host_prim.h_vertices = createHostBuffer(prim.positions);
                host_prim.h_indices = createHostBuffer(prim.indices);
                host_mesh.prims.push_back(host_prim);
            }
            host_meshes.push_back(host_mesh);
        }

        std::vector<DeviceMesh> device_meshes;
        for (HostMesh &host_mesh : host_meshes)
        {
            DeviceMesh device_mesh;
            for (HostPrim &host_prim : host_mesh.prims)
            {
                device_mesh.prims.push_back(DevicePrim{
                    hostBufferToDeviceBuffer(
                        host_prim.h_vertices,
                        upload_stream,
                        upload_pool),
                    hostBufferToDeviceBuffer(
                        host_prim.h_indices,
                        upload_stream,
                        upload_pool)});
            }
            device_meshes.push_back(std::move(device_mesh));
        }

        CUDA_CHECK(cudaStreamSynchronize(upload_stream.get()));

        for (DeviceMesh &device_mesh : device_meshes)
        {
            const std::size_t primitive_count =
                device_mesh.prims.size();
            if (primitive_count == 0)
                continue;

            // vertexBuffers points into this vector. Do not resize it
            // after the build inputs have captured its element addresses.
            std::vector<CUdeviceptr> vertex_buffers(primitive_count);
            std::vector<OptixBuildInput> build_inputs(primitive_count);

            const unsigned int triangle_flag =
                OPTIX_GEOMETRY_FLAG_NONE;

            for (std::size_t i = 0; i < primitive_count; ++i)
            {
                DevicePrim &prim = device_mesh.prims[i];
                OptixBuildInput &prim_input = build_inputs[i];

                vertex_buffers[i] =
                    reinterpret_cast<CUdeviceptr>(
                        prim.d_vertices_.data());

                prim_input.type = OPTIX_BUILD_INPUT_TYPE_TRIANGLES;
                prim_input.triangleArray.vertexBuffers =
                    &vertex_buffers[i];
                // device_buffer::size() is measured in bytes.
                prim_input.triangleArray.numVertices =
                    static_cast<unsigned int>(
                        prim.d_vertices_.size() / sizeof(float3));
                prim_input.triangleArray.vertexFormat =
                    OPTIX_VERTEX_FORMAT_FLOAT3;
                prim_input.triangleArray.indexBuffer =
                    reinterpret_cast<CUdeviceptr>(prim.d_indices_.data());
                prim_input.triangleArray.numIndexTriplets =
                    static_cast<unsigned int>(
                        prim.d_indices_.size() /
                        (sizeof(std::uint32_t) * 3));
                prim_input.triangleArray.indexStrideInBytes =
                    sizeof(std::uint32_t) * 3;
                prim_input.triangleArray.indexFormat =
                    OPTIX_INDICES_FORMAT_UNSIGNED_INT3;
                prim_input.triangleArray.flags = &triangle_flag;
                prim_input.triangleArray.numSbtRecords = 1;
            }

            OptixAccelBuildOptions gas_option = {};
            gas_option.buildFlags = OPTIX_BUILD_FLAG_NONE;
            gas_option.operation = OPTIX_BUILD_OPERATION_BUILD;

            OptixAccelBufferSizes gas_buffer_size;
            // The build-input backing arrays must remain alive until the
            // asynchronous build has completed on upload_stream.
            OPTIX_CHECK(optixAccelComputeMemoryUsage(
                context,
                &gas_option,
                build_inputs.data(),
                static_cast<unsigned int>(build_inputs.size()),
                &gas_buffer_size));

            CUdeviceptr d_gas_temp = 0;
            CUDA_CHECK(cudaMalloc(
                reinterpret_cast<void **>(&d_gas_temp),
                gas_buffer_size.tempSizeInBytes));
            CUDA_CHECK(cudaMalloc(
                reinterpret_cast<void **>(&device_mesh.d_gas),
                gas_buffer_size.outputSizeInBytes));

            OPTIX_CHECK(optixAccelBuild(
                context,
                upload_stream.get(),
                &gas_option,
                build_inputs.data(),
                static_cast<unsigned int>(build_inputs.size()),
                d_gas_temp,
                gas_buffer_size.tempSizeInBytes,
                device_mesh.d_gas,
                gas_buffer_size.outputSizeInBytes,
                &device_mesh.gas_handle,
                nullptr,
                0));

            CUDA_CHECK(cudaStreamSynchronize(upload_stream.get()));
            CUDA_CHECK(cudaFree(
                reinterpret_cast<void *>(d_gas_temp)));
        }

        std::vector<OptixInstance> optix_instances;

        int count_instance_id = 0;
        unsigned int sbt_offset = 0;
        for (SceneNode &node : scene_data.nodes)
        {
            for (std::uint32_t mesh_idx : node.mesh_idx)
            {
                OptixInstance optix_instance = {};
                memset(&optix_instance, 0, sizeof(OptixInstance));

                optix_instance.flags = OPTIX_INSTANCE_FLAG_NONE;
                optix_instance.instanceId = static_cast<unsigned int>(count_instance_id++);
                optix_instance.sbtOffset = sbt_offset;
                optix_instance.visibilityMask = 255;
                optix_instance.traversableHandle =
                    device_meshes[mesh_idx].gas_handle;

                const Eigen::Matrix4f local_to_world =
                    node.local_to_world.matrix();

                for (int row = 0; row < 3; ++row)
                {
                    for (int column = 0; column < 4; ++column)
                    {
                        optix_instance.transform[row * 4 + column] =
                            local_to_world(row, column);
                    }
                }

                // 理论上这后面还要乘上一个 RAY_TYPE_NUM
                // 但是射线我还没写
                sbt_offset += static_cast<unsigned int>(device_meshes[mesh_idx].prims.size());
                optix_instances.push_back(optix_instance);
            }
        }

        d_instances.emplace(
            cuda::make_buffer<OptixInstance>(
                upload_stream,
                upload_pool,
                optix_instances.begin(),
                optix_instances.end()));

        OptixBuildInput ias_input = {};
        ias_input.type = OPTIX_BUILD_INPUT_TYPE_INSTANCES;
        ias_input.instanceArray.instances =
            reinterpret_cast<CUdeviceptr>(
                d_instances->data());
        ias_input.instanceArray.numInstances =
            static_cast<unsigned int>(
                d_instances->size());

        OptixAccelBuildOptions ias_option = {};
        ias_option.buildFlags = OPTIX_BUILD_FLAG_NONE;
        ias_option.operation = OPTIX_BUILD_OPERATION_BUILD;

        OptixAccelBufferSizes ias_buffer_size;
        OPTIX_CHECK(optixAccelComputeMemoryUsage(
            context,
            &ias_option,
            &ias_input,
            1,
            &ias_buffer_size));

        d_ias_temp.emplace(
            cuda::make_buffer<std::byte>(
                upload_stream,
                upload_pool,
                ias_buffer_size.tempSizeInBytes,
                cuda::no_init));
        d_ias_output.emplace(
            cuda::make_buffer<std::byte>(
                upload_stream,
                upload_pool,
                ias_buffer_size.outputSizeInBytes,
                cuda::no_init));

        OPTIX_CHECK(optixAccelBuild(
            context,
            upload_stream.get(),
            &ias_option,
            &ias_input,
            1,
            reinterpret_cast<CUdeviceptr>(
                d_ias_temp->data()),
            d_ias_temp->size(),
            reinterpret_cast<CUdeviceptr>(
                d_ias_output->data()),
            d_ias_output->size(),
            &ias_handle,
            nullptr,
            0));

        CUDA_CHECK(cudaStreamSynchronize(upload_stream.get()));
        d_ias_temp.reset();
    }
}

#endif
