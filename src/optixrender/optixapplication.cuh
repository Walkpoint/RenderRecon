#ifndef OPTIX_APPLICATION
#define OPTIX_APPLICATION

#include <iostream>
#include <cstdint>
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

        SceneData scene_data = io::readGLTF("Suzanne.glb");

        static_assert(sizeof(Eigen::Vector3f) == sizeof(float3));

        std::vector<OptixTraversableHandle> gas_handles;
        gas_handles.reserve(scene_data.mesh.size());

        std::vector<HostPrim> host_prims;

        for (MeshPrimitive &mesh : scene_data.mesh)
        {
            HostPrim host_prim;
            host_prim.h_vertices = createHostBuffer(mesh.positions);
            host_prim.h_indices = createHostBuffer(mesh.indices);
            host_prims.push_back(host_prim);
        }

        std::vector<DevicePrim> device_prims;
        for (HostPrim &host_prim : host_prims)
        {
            device_prims.push_back(DevicePrim{
                hostBufferToDeviceBuffer(host_prim.h_vertices),
                hostBufferToDeviceBuffer(host_prim.h_indices)});
        }

        for (MeshPrimitive &mesh : scene_data.mesh)
        {
            float3 *d_mesh_potitions;
            CUDA_CHECK(cudaMalloc(
                &d_mesh_potitions,
                mesh.positions.size() * sizeof(Eigen::Vector3f)));
            CUDA_CHECK(cudaMemcpy(
                d_mesh_potitions,
                mesh.positions.data()->data(),
                mesh.positions.size() * sizeof(Eigen::Vector3f),
                cudaMemcpyHostToDevice));

            std::uint32_t *d_mesh_indices;
            CUDA_CHECK(cudaMalloc(
                &d_mesh_indices,
                mesh.indices.size() * sizeof(std::uint32_t)));
            CUDA_CHECK(cudaMemcpy(
                d_mesh_indices,
                mesh.indices.data(),
                mesh.indices.size() * sizeof(std::uint32_t),
                cudaMemcpyHostToDevice));

            OptixBuildInput mesh_input = {};
            mesh_input.type = OPTIX_BUILD_INPUT_TYPE_TRIANGLES;

            CUdeviceptr d_vertex_buffer =
                reinterpret_cast<CUdeviceptr>(d_mesh_potitions);
            unsigned int triangle_flags[1] = {
                OPTIX_GEOMETRY_FLAG_NONE};

            mesh_input.triangleArray.vertexBuffers =
                &d_vertex_buffer;
            mesh_input.triangleArray.numVertices =
                mesh.positions.size();
            mesh_input.triangleArray.vertexFormat =
                OPTIX_VERTEX_FORMAT_FLOAT3;
            mesh_input.triangleArray.indexBuffer =
                reinterpret_cast<CUdeviceptr>(d_mesh_indices);
            mesh_input.triangleArray.numIndexTriplets =
                mesh.indices.size() / 3;
            mesh_input.triangleArray.indexStrideInBytes =
                sizeof(std::uint32_t) * 3;
            mesh_input.triangleArray.indexFormat =
                OPTIX_INDICES_FORMAT_UNSIGNED_INT3;
            mesh_input.triangleArray.flags = triangle_flags;
            mesh_input.triangleArray.numSbtRecords = 1;

            OptixAccelBuildOptions gas_option = {};
            gas_option.buildFlags = OPTIX_BUILD_FLAG_NONE;
            gas_option.operation = OPTIX_BUILD_OPERATION_BUILD;

            OptixAccelBufferSizes gas_buffer_size;
            OPTIX_CHECK(optixAccelComputeMemoryUsage(
                context,
                &gas_option,
                &mesh_input,
                1,
                &gas_buffer_size));

            CUdeviceptr d_gas_temp;
            CUdeviceptr d_gas_output;
            CUDA_CHECK(cudaMalloc(
                (void **)&d_gas_temp,
                gas_buffer_size.tempSizeInBytes));
            CUDA_CHECK(cudaMalloc(
                (void **)&d_gas_output,
                gas_buffer_size.outputSizeInBytes));

            OptixTraversableHandle gas_handle = 0;
            OPTIX_CHECK(optixAccelBuild(
                context,
                0,
                &gas_option,
                &mesh_input,
                1,
                d_gas_temp,
                gas_buffer_size.tempSizeInBytes,
                d_gas_output,
                gas_buffer_size.outputSizeInBytes,
                &gas_handle,
                nullptr,
                0));

            CUDA_CHECK(cudaStreamSynchronize(0));
            CUDA_CHECK(cudaFree(
                reinterpret_cast<void *>(d_gas_temp)));
            gas_handles.push_back(gas_handle);
        }

        std::vector<OptixInstance> instances;

        int instance_id = 0;
        for (SceneNode &node : scene_data.nodes)
        {
            for (std::uint32_t mesh_idx : node.mesh_idx)
            {
                OptixInstance instance = {};
                instance.instanceId = instance_id++;
                instance.sbtOffset = 0;
                instance.visibilityMask = 255;
                instance.flags = OPTIX_INSTANCE_FLAG_NONE;
                instance.traversableHandle =
                    gas_handles[mesh_idx];

                const Eigen::Matrix4f local_to_world =
                    node.local_to_world.matrix();

                for (int row = 0; row < 3; ++row)
                {
                    for (int column = 0; column < 4; ++column)
                    {
                        instance.transform[row * 4 + column] =
                            local_to_world(row, column);
                    }
                }

                instances.push_back(instance);
            }
        }

        CUdeviceptr d_instances;
        size_t instances_size =
            sizeof(OptixInstance) * instances.size();
        CUDA_CHECK(cudaMalloc(
            (void **)&d_instances,
            instances_size));
        CUDA_CHECK(cudaMemcpy(
            (void *)d_instances,
            instances.data(),
            instances_size,
            cudaMemcpyHostToDevice));

        OptixBuildInput ias_input = {};
        ias_input.type = OPTIX_BUILD_INPUT_TYPE_INSTANCES;
        ias_input.instanceArray.instances = d_instances;
        ias_input.instanceArray.numInstances =
            instances.size();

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

        CUdeviceptr d_ias_temp;
        CUdeviceptr d_ias_output;
        CUDA_CHECK(cudaMalloc(
            (void **)&d_ias_temp,
            ias_buffer_size.tempSizeInBytes));
        CUDA_CHECK(cudaMalloc(
            (void **)&d_ias_output,
            ias_buffer_size.outputSizeInBytes));

        OptixTraversableHandle ias_handle = 0;
        OPTIX_CHECK(optixAccelBuild(
            context,
            0,
            &ias_option,
            &ias_input,
            1,
            d_ias_temp,
            ias_buffer_size.tempSizeInBytes,
            d_ias_output,
            ias_buffer_size.outputSizeInBytes,
            &ias_handle,
            nullptr,
            0));

        CUDA_CHECK(cudaStreamSynchronize(0));
    }
}

#endif
