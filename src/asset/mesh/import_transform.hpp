#ifndef DELTA_GRFX_ASSET_MESH_IMPORT_TRANSFORM_HPP
#define DELTA_GRFX_ASSET_MESH_IMPORT_TRANSFORM_HPP

#include "math/matrix.hpp"

#include "coordinate/space.hpp"
#include "coordinate/transform.hpp"

namespace delta::grfx::asset::mesh {

    struct StaticMeshImportTransform {
        math::Mat4x4 position_transform = math::Mat4x4::identity();
        math::Mat3x3 normal_transform   = math::Mat3x3::identity();
    };

    [[nodiscard]] inline StaticMeshImportTransform staticMeshImportTransform(
        coordinate::WorldSpaceId source_space,
        coordinate::WorldSpaceId target_space
    ) {
        return {
            .position_transform = coordinate::homogeneousTransform3(source_space, target_space),
            .normal_transform   = coordinate::basisTransform3(source_space, target_space),
        };
    }

} // namespace delta::grfx::asset::mesh

#endif // DELTA_GRFX_ASSET_MESH_IMPORT_TRANSFORM_HPP
