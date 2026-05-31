#include "asset/gltf/static_mesh/scene.hpp"

#include "asset/gltf/gltf_node_transform.hpp"
#include "core/result.hpp"
#include "core/types.hpp"

#define TINYGLTF_NOEXCEPTION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include <tiny_gltf.h>

namespace delta::grfx::asset::gltf {
    namespace {

        [[nodiscard]] asset::mesh::StaticMeshImportTransform staticMeshTransformFrom(
            GltfNodeTransform const &node
        ) noexcept {
            return asset::mesh::StaticMeshImportTransform{
                .position_transform = node.position,
                .normal_transform   = node.normal,
            };
        }

        [[nodiscard]] core::Status appendNodeGeometry(
            tinygltf::Model const   &model,
            int                      node_index,
            GltfNodeTransform const &parent_transform,
            GltfStaticMeshGeometry  &geometry
        ) {
            if (node_index < 0 || static_cast<core::usize>(node_index) >= model.nodes.size()) {
                return core::fail(core::ErrorCode::ParseError, "GLB scene references an invalid node.");
            }

            tinygltf::Node const                 &node  = model.nodes[static_cast<core::usize>(node_index)];
            core::Result<GltfNodeTransform> const local = localNodeTransform(node);
            if (!core::ok(local)) {
                return core::fail(local.error());
            }

            GltfNodeTransform const world_transform = combineNodeTransforms(parent_transform, *local);
            if (node.mesh >= 0) {
                core::Status const status = appendGltfStaticMeshMeshGeometry(
                    model,
                    node.mesh,
                    staticMeshTransformFrom(world_transform),
                    geometry
                );
                if (!core::ok(status)) {
                    return status;
                }
            }

            for (int const child_index: node.children) {
                core::Status const status = appendNodeGeometry(model, child_index, world_transform, geometry);
                if (!core::ok(status)) {
                    return status;
                }
            }
            return {};
        }

    } // namespace

    core::Status appendGltfStaticMeshSceneGeometry(
        tinygltf::Model const                        &model,
        asset::mesh::StaticMeshImportTransform const &root_transform,
        GltfStaticMeshGeometry                       &geometry
    ) {
        GltfNodeTransform const root_node_transform{
            .position = root_transform.position_transform,
            .normal   = root_transform.normal_transform,
        };

        if (model.defaultScene >= 0 && static_cast<core::usize>(model.defaultScene) < model.scenes.size()) {
            tinygltf::Scene const &scene = model.scenes[static_cast<core::usize>(model.defaultScene)];
            for (int const node_index: scene.nodes) {
                core::Status const status = appendNodeGeometry(model, node_index, root_node_transform, geometry);
                if (!core::ok(status)) {
                    return status;
                }
            }
            return {};
        }

        for (core::usize mesh_index = 0; mesh_index < model.meshes.size(); ++mesh_index) {
            core::Status const status = appendGltfStaticMeshMeshGeometry(
                model,
                static_cast<int>(mesh_index),
                root_transform,
                geometry
            );
            if (!core::ok(status)) {
                return status;
            }
        }
        return {};
    }

} // namespace delta::grfx::asset::gltf
