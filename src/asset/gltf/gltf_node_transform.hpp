#ifndef DELTA_GRFX_ASSET_GLTF_GLTF_NODE_TRANSFORM_HPP
#define DELTA_GRFX_ASSET_GLTF_GLTF_NODE_TRANSFORM_HPP

#include "core/result.hpp"
#include "math/matrix.hpp"

namespace tinygltf {
    class Node;
}

namespace delta::grfx::asset::gltf {

    struct GltfNodeTransform {
        math::Mat4x4 position    = math::Mat4x4::identity();
        math::Mat3x3 normal      = math::Mat3x3::identity();
        bool         uses_matrix = false;
    };

    [[nodiscard]] math::Mat4x4                    localNodeMatrix(tinygltf::Node const &node) noexcept;
    [[nodiscard]] core::Result<GltfNodeTransform> localNodeTransform(tinygltf::Node const &node);
    [[nodiscard]] GltfNodeTransform               combineNodeTransforms(
        GltfNodeTransform const &parent,
        GltfNodeTransform const &child
    ) noexcept;

} // namespace delta::grfx::asset::gltf

#endif // DELTA_GRFX_ASSET_GLTF_GLTF_NODE_TRANSFORM_HPP
