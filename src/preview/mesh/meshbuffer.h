#ifndef PREVIEW_MESHBUFFER_H
#define PREVIEW_MESHBUFFER_H

#include <cstdint>
#include <vector>

#include <Eigen/Dense>
#include <Eigen/StdVector>

#include <glad/glad.h>

#include "scene_data.h"

namespace Preview
{
    struct MeshInstanceData
    {
        Eigen::Matrix4f local_to_world =
            Eigen::Matrix4f::Identity();
        Eigen::Vector4f color = Eigen::Vector4f::Ones();
        std::uint32_t node_idx;
    };

    struct MeshInstanceBatchData
    {
        std::uint32_t mesh_idx;
        std::vector<MeshInstanceData> instances;
    };

    class GpuInstancedMesh
    {
    public:
        GpuInstancedMesh(
            const MeshPrimitive &mesh,
            const std::vector<MeshInstanceData> &instances);

        ~GpuInstancedMesh();

        GpuInstancedMesh(const GpuInstancedMesh &) = delete;
        GpuInstancedMesh &operator=(const GpuInstancedMesh &) = delete;

        GpuInstancedMesh(GpuInstancedMesh &&other) noexcept;
        GpuInstancedMesh &operator=(GpuInstancedMesh &&other) noexcept;

        void updateInstances(
            const std::vector<MeshInstanceData> &instances);

        void draw() const;

    private:
        GLuint vao_ = 0;
        GLuint vertex_buffer_ = 0;
        GLuint index_buffer_ = 0;
        GLuint index_count_ = 0;
        GLuint instance_buffer_ = 0;
        GLsizei instance_count_ = 0;
    };

    std::vector<MeshInstanceBatchData>
    buildMeshInstanceBatchesFromSceneData(
        const SceneData &scene_data);
}

#endif
