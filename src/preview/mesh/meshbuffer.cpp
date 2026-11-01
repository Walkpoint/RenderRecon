#include "preview/mesh/meshbuffer.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

#include "scene_data.h"

namespace Preview
{
    namespace
    {
        Eigen::Vector4f makeNodeColor(std::uint32_t node_idx)
        {
            const float hue = std::fmod(
                0.13f + static_cast<float>(node_idx) * 0.61803399f,
                1.0f);
            const float saturation = 0.72f;
            const float value = 0.92f;

            const float sector = hue * 6.0f;
            const int sector_index =
                static_cast<int>(std::floor(sector));
            const float fraction = sector -
                                   static_cast<float>(sector_index);
            const float p = value * (1.0f - saturation);
            const float q = value *
                            (1.0f - saturation * fraction);
            const float t = value *
                            (1.0f - saturation * (1.0f - fraction));

            switch (sector_index)
            {
            case 0:
                return {value, t, p, 1.0f};
            case 1:
                return {q, value, p, 1.0f};
            case 2:
                return {p, value, t, 1.0f};
            case 3:
                return {p, q, value, 1.0f};
            case 4:
                return {t, p, value, 1.0f};
            default:
                return {value, p, q, 1.0f};
            }
        }
    }

    std::vector<MeshInstanceBatchData>
    buildMeshInstanceBatchesFromSceneData(
        const SceneData &scene_data)
    {
        std::vector<MeshInstanceBatchData> result;
        result.resize(scene_data.mesh.size());

        for (std::uint32_t mesh_idx = 0;
             mesh_idx < result.size();
             ++mesh_idx)
        {
            result[mesh_idx].mesh_idx = mesh_idx;
        }

        for (std::uint32_t node_idx = 0;
             node_idx < scene_data.nodes.size();
             ++node_idx)
        {
            const SceneNode &node = scene_data.nodes[node_idx];

            for (const std::uint32_t mesh_idx : node.mesh_idx)
            {
                if (mesh_idx >= result.size())
                {
                    throw std::out_of_range(
                        "buildMeshInstanceBatchesFromSceneData: "
                        "mesh index out of range");
                }

                MeshInstanceData instance;
                instance.local_to_world =
                    node.local_to_world.matrix();
                instance.color = makeNodeColor(node_idx);
                instance.node_idx = node_idx;
                result[mesh_idx].instances.push_back(instance);
            }
        }

        return result;
    }

    GpuInstancedMesh::GpuInstancedMesh(
        const MeshPrimitive &mesh,
        const std::vector<MeshInstanceData> &instances)
    {
        glGenVertexArrays(1, &vao_);
        glGenBuffers(1, &vertex_buffer_);
        glGenBuffers(1, &index_buffer_);
        glGenBuffers(1, &instance_buffer_);

        // 顶点属性
        glBindVertexArray(vao_);

        glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(mesh.positions.size() * sizeof(Eigen::Vector3f)),
                     mesh.positions.data(),
                     GL_STATIC_DRAW);
        glVertexAttribPointer(
            0,
            3,
            GL_FLOAT,
            GL_FALSE,
            sizeof(Eigen::Vector3f),
            reinterpret_cast<const void *>(0));
        glEnableVertexAttribArray(0);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer_);
        glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(
                mesh.indices.size() * sizeof(std::uint32_t)),
            mesh.indices.data(),
            GL_STATIC_DRAW);

        index_count_ = static_cast<GLsizei>(mesh.indices.size());

        glBindBuffer(GL_ARRAY_BUFFER, instance_buffer_);
        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(
                instances.size() * sizeof(MeshInstanceData)),
            instances.data(),
            GL_DYNAMIC_DRAW);
        constexpr GLsizei instance_stride =
            sizeof(MeshInstanceData);

        constexpr auto matrix_offset =
            offsetof(MeshInstanceData, local_to_world);

        glVertexAttribPointer(
            2, 4, GL_FLOAT, GL_FALSE, instance_stride,
            reinterpret_cast<const void *>(matrix_offset + 0));

        glVertexAttribPointer(
            3, 4, GL_FLOAT, GL_FALSE, instance_stride,
            reinterpret_cast<const void *>(matrix_offset + 16));

        glVertexAttribPointer(
            4, 4, GL_FLOAT, GL_FALSE, instance_stride,
            reinterpret_cast<const void *>(matrix_offset + 32));

        glVertexAttribPointer(
            5, 4, GL_FLOAT, GL_FALSE, instance_stride,
            reinterpret_cast<const void *>(matrix_offset + 48));

        constexpr auto color_offset =
            offsetof(MeshInstanceData, color);

        glVertexAttribPointer(
            6, 4, GL_FLOAT, GL_FALSE, instance_stride,
            reinterpret_cast<const void *>(color_offset));

        instance_count_ = static_cast<GLsizei>(instances.size());

        for (GLuint location = 2; location <= 6; ++location)
        {
            glEnableVertexAttribArray(location);
            glVertexAttribDivisor(location, 1);
        }
    }

    // write by codex
    GpuInstancedMesh::~GpuInstancedMesh()
    {
        if (vertex_buffer_ != 0)
            glDeleteBuffers(1, &vertex_buffer_);
        if (index_buffer_ != 0)
            glDeleteBuffers(1, &index_buffer_);
        if (instance_buffer_ != 0)
            glDeleteBuffers(1, &instance_buffer_);
        if (vao_ != 0)
            glDeleteVertexArrays(1, &vao_);
    }

    // write by codex
    GpuInstancedMesh::GpuInstancedMesh(
        GpuInstancedMesh &&other) noexcept
        : vao_(std::exchange(other.vao_, 0)),
          vertex_buffer_(std::exchange(other.vertex_buffer_, 0)),
          index_buffer_(std::exchange(other.index_buffer_, 0)),
          index_count_(std::exchange(other.index_count_, 0)),
          instance_buffer_(std::exchange(other.instance_buffer_, 0)),
          instance_count_(std::exchange(other.instance_count_, 0))
    {
    }

    // write by codex
    GpuInstancedMesh &GpuInstancedMesh::operator=(
        GpuInstancedMesh &&other) noexcept
    {
        if (this == &other)
            return *this;

        if (vertex_buffer_ != 0)
            glDeleteBuffers(1, &vertex_buffer_);
        if (index_buffer_ != 0)
            glDeleteBuffers(1, &index_buffer_);
        if (instance_buffer_ != 0)
            glDeleteBuffers(1, &instance_buffer_);
        if (vao_ != 0)
            glDeleteVertexArrays(1, &vao_);

        vao_ = std::exchange(other.vao_, 0);
        vertex_buffer_ = std::exchange(other.vertex_buffer_, 0);
        index_buffer_ = std::exchange(other.index_buffer_, 0);
        instance_buffer_ = std::exchange(other.instance_buffer_, 0);
        index_count_ = std::exchange(other.index_count_, 0);
        instance_count_ = std::exchange(other.instance_count_, 0);
        return *this;
    }

    void GpuInstancedMesh::draw() const
    {
        if (instance_count_ == 0 || index_count_ == 0)
            return;
        glBindVertexArray(vao_);
        glDrawElementsInstanced(
            GL_TRIANGLES,
            index_count_,
            GL_UNSIGNED_INT,
            nullptr,
            instance_count_);
    }
}
