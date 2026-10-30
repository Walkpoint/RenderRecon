#include "io/gltfloader.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>

namespace io
{
    namespace
    {
        struct AssimpLoadedModel
        {
            std::unique_ptr<Assimp::Importer> importer;
            const aiScene *scene = nullptr;

            AssimpLoadedModel() = default;

            AssimpLoadedModel(AssimpLoadedModel &&other) noexcept
                : importer(std::move(other.importer)),
                  scene(other.scene)
            {
                other.scene = nullptr;
            }

            AssimpLoadedModel &operator=(
                AssimpLoadedModel &&other) noexcept
            {
                if (this != &other)
                {
                    importer = std::move(other.importer);
                    scene = other.scene;
                    other.scene = nullptr;
                }
                return *this;
            }

            AssimpLoadedModel(const AssimpLoadedModel &) = delete;
            AssimpLoadedModel &operator=(
                const AssimpLoadedModel &) = delete;

            ~AssimpLoadedModel() = default;
        };

        Eigen::Vector3f aiVectorToEigen(const aiVector3D &v)
        {
            return Eigen::Vector3f(v.x, v.y, v.z);
        }

        Eigen::Affine3f aiMatrix4ToEigen(const aiMatrix4x4 &matrix)
        {
            Eigen::Affine3f transform = Eigen::Affine3f::Identity();

            for (int row = 0; row < 4; ++row)
            {
                for (int col = 0; col < 4; ++col)
                    transform.matrix()(row, col) = matrix[row][col];
            }
            return transform;
        }

        AssimpLoadedModel readAssimpScene(const std::string &file_path)
        {
            AssimpLoadedModel loaded;
            loaded.importer = std::make_unique<Assimp::Importer>();

            constexpr unsigned int flags =
                aiProcess_Triangulate |
                aiProcess_SortByPType |
                aiProcess_ValidateDataStructure;

            loaded.scene = loaded.importer->ReadFile(file_path, flags);

            if (!loaded.scene ||
                (loaded.scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) ||
                !loaded.scene->mRootNode)
            {
                const std::string error =
                    loaded.importer->GetErrorString();
                throw std::runtime_error(
                    "readGLTF: failed to read '" + file_path + "': " +
                    error);
            }
            return loaded;
        }

        MeshPrimitive aiMeshToMeshPrimitive(const aiMesh &ai_mesh)
        {
            MeshPrimitive mesh_primitive;

            mesh_primitive.positions.reserve(ai_mesh.mNumVertices);
            for (unsigned int i = 0; i < ai_mesh.mNumVertices; ++i)
            {
                mesh_primitive.positions.push_back(
                    aiVectorToEigen(ai_mesh.mVertices[i]));
            }

            mesh_primitive.indices.reserve(
                static_cast<std::size_t>(ai_mesh.mNumFaces) * 3);

            for (unsigned int face_index = 0;
                 face_index < ai_mesh.mNumFaces;
                 ++face_index)
            {
                const aiFace &face = ai_mesh.mFaces[face_index];

                if (face.mNumIndices != 3)
                {
                    throw std::invalid_argument(
                        "aiMeshToMeshPrimitive: expected triangulated faces");
                }

                for (unsigned int i = 0; i < face.mNumIndices; ++i)
                {
                    const std::uint32_t vertex_index = face.mIndices[i];

                    if (vertex_index >= mesh_primitive.positions.size())
                    {
                        throw std::invalid_argument(
                            "aiMeshToMeshPrimitive: index out of range");
                    }

                    mesh_primitive.indices.push_back(vertex_index);
                }
            }

            return mesh_primitive;
        }

        std::uint32_t processNode(
            const aiNode &ai_node,
            SceneData &scene_data,
            Eigen::Affine3f parent_to_world)
        {
            const std::uint32_t node_idx =
                static_cast<std::uint32_t>(scene_data.scene_nodes.size());
            scene_data.scene_nodes.emplace_back();

            SceneNode &node = scene_data.scene_nodes[node_idx];
            node.local_to_parent =
                aiMatrix4ToEigen(ai_node.mTransformation);
            node.local_to_world =
                parent_to_world * node.local_to_parent;

            for (unsigned int i = 0; i < ai_node.mNumMeshes; ++i)
            {
                const std::uint32_t mesh_idx = ai_node.mMeshes[i];
                if (mesh_idx >= scene_data.mesh.size())
                {
                    throw std::invalid_argument(
                        "processNode: mesh index out of range");
                }
                node.mesh_idx.push_back(mesh_idx);
            }

            const Eigen::Affine3f node_to_world = node.local_to_world;
            for (unsigned int i = 0; i < ai_node.mNumChildren; ++i)
            {
                const std::uint32_t child_idx = processNode(
                    *ai_node.mChildren[i],
                    scene_data,
                    node_to_world);

                // Recursion may reallocate scene_nodes.
                scene_data.scene_nodes[node_idx].child_idx.push_back(
                    child_idx);
            }

            return node_idx;
        }

        SceneData convertAssimpScene(const AssimpLoadedModel &loaded)
        {
            if (!loaded.scene || !loaded.scene->mRootNode)
            {
                throw std::invalid_argument(
                    "convertAssimpScene: model scene is null");
            }

            SceneData scene_data;
            scene_data.mesh.reserve(loaded.scene->mNumMeshes);

            for (unsigned int i = 0;
                 i < loaded.scene->mNumMeshes;
                 ++i)
            {
                scene_data.mesh.push_back(
                    aiMeshToMeshPrimitive(
                        *loaded.scene->mMeshes[i]));
            }

            scene_data.root_idx = processNode(
                *loaded.scene->mRootNode,
                scene_data,
                Eigen::Affine3f::Identity());
            return scene_data;
        }
    }

    SceneData readGLTF(const std::string &file_path)
    {
        const AssimpLoadedModel loaded = readAssimpScene(file_path);
        return convertAssimpScene(loaded);
    }
}
