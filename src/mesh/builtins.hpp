#ifndef DELTA_GRFX_MESH_BUILTINS_HPP
#define DELTA_GRFX_MESH_BUILTINS_HPP

#include "core/types.hpp"
#include "mesh/mesh_data.hpp"

#include <array>

namespace delta::grfx::mesh {

    enum class BuiltinMeshKind {
        Cube,
        Tetrahedron,
    };

    // clang-format off
    inline constexpr std::array<MeshVertex, 24> kCubeVertices = {
            // -Z
            MeshVertex{-0.5F, -0.5F, -0.5F,  0.0F,  0.0F, -1.0F, 0.0F, 0.0F},
            MeshVertex{ 0.5F, -0.5F, -0.5F,  0.0F,  0.0F, -1.0F, 1.0F, 0.0F},
            MeshVertex{ 0.5F,  0.5F, -0.5F,  0.0F,  0.0F, -1.0F, 1.0F, 1.0F},
            MeshVertex{-0.5F,  0.5F, -0.5F,  0.0F,  0.0F, -1.0F, 0.0F, 1.0F},
            // +Z
            MeshVertex{-0.5F, -0.5F,  0.5F,  0.0F,  0.0F,  1.0F, 0.0F, 0.0F},
            MeshVertex{ 0.5F, -0.5F,  0.5F,  0.0F,  0.0F,  1.0F, 1.0F, 0.0F},
            MeshVertex{ 0.5F,  0.5F,  0.5F,  0.0F,  0.0F,  1.0F, 1.0F, 1.0F},
            MeshVertex{-0.5F,  0.5F,  0.5F,  0.0F,  0.0F,  1.0F, 0.0F, 1.0F},
            // -X
            MeshVertex{-0.5F, -0.5F, -0.5F, -1.0F,  0.0F,  0.0F, 0.0F, 0.0F},
            MeshVertex{-0.5F, -0.5F,  0.5F, -1.0F,  0.0F,  0.0F, 1.0F, 0.0F},
            MeshVertex{-0.5F,  0.5F,  0.5F, -1.0F,  0.0F,  0.0F, 1.0F, 1.0F},
            MeshVertex{-0.5F,  0.5F, -0.5F, -1.0F,  0.0F,  0.0F, 0.0F, 1.0F},
            // +X
            MeshVertex{ 0.5F, -0.5F, -0.5F,  1.0F,  0.0F,  0.0F, 0.0F, 0.0F},
            MeshVertex{ 0.5F, -0.5F,  0.5F,  1.0F,  0.0F,  0.0F, 1.0F, 0.0F},
            MeshVertex{ 0.5F,  0.5F,  0.5F,  1.0F,  0.0F,  0.0F, 1.0F, 1.0F},
            MeshVertex{ 0.5F,  0.5F, -0.5F,  1.0F,  0.0F,  0.0F, 0.0F, 1.0F},
            // +Y
            MeshVertex{-0.5F,  0.5F, -0.5F,  0.0F,  1.0F,  0.0F, 0.0F, 0.0F},
            MeshVertex{ 0.5F,  0.5F, -0.5F,  0.0F,  1.0F,  0.0F, 1.0F, 0.0F},
            MeshVertex{ 0.5F,  0.5F,  0.5F,  0.0F,  1.0F,  0.0F, 1.0F, 1.0F},
            MeshVertex{-0.5F,  0.5F,  0.5F,  0.0F,  1.0F,  0.0F, 0.0F, 1.0F},
            // -Y
            MeshVertex{-0.5F, -0.5F, -0.5F,  0.0F, -1.0F,  0.0F, 0.0F, 0.0F},
            MeshVertex{ 0.5F, -0.5F, -0.5F,  0.0F, -1.0F,  0.0F, 1.0F, 0.0F},
            MeshVertex{ 0.5F, -0.5F,  0.5F,  0.0F, -1.0F,  0.0F, 1.0F, 1.0F},
            MeshVertex{-0.5F, -0.5F,  0.5F,  0.0F, -1.0F,  0.0F, 0.0F, 1.0F},
    };

    inline constexpr std::array<core::u32, 36> kCubeIndices = {
             0,  1,  2,  2,  3,  0,
             4,  5,  6,  6,  7,  4,
             8,  9, 10, 10, 11,  8,
            12, 13, 14, 14, 15, 12,
            16, 17, 18, 18, 19, 16,
            20, 21, 22, 22, 23, 20,
    };

    inline constexpr float kTetrahedronNormalScale = 0.57735026919F;

    inline constexpr std::array<MeshVertex, 12> kTetrahedronVertices = {
            // ABC, opposite D
            MeshVertex{ 0.5F,  0.5F,  0.5F, -kTetrahedronNormalScale,  kTetrahedronNormalScale,  kTetrahedronNormalScale, 0.5F, 1.0F},
            MeshVertex{-0.5F,  0.5F, -0.5F, -kTetrahedronNormalScale,  kTetrahedronNormalScale,  kTetrahedronNormalScale, 0.0F, 0.0F},
            MeshVertex{-0.5F, -0.5F,  0.5F, -kTetrahedronNormalScale,  kTetrahedronNormalScale,  kTetrahedronNormalScale, 1.0F, 0.0F},
            // ABD, opposite C
            MeshVertex{ 0.5F,  0.5F,  0.5F,  kTetrahedronNormalScale, -kTetrahedronNormalScale,  kTetrahedronNormalScale, 0.5F, 1.0F},
            MeshVertex{-0.5F, -0.5F,  0.5F,  kTetrahedronNormalScale, -kTetrahedronNormalScale,  kTetrahedronNormalScale, 0.0F, 0.0F},
            MeshVertex{ 0.5F, -0.5F, -0.5F,  kTetrahedronNormalScale, -kTetrahedronNormalScale,  kTetrahedronNormalScale, 1.0F, 0.0F},
            // ACD, opposite B
            MeshVertex{ 0.5F,  0.5F,  0.5F,  kTetrahedronNormalScale,  kTetrahedronNormalScale, -kTetrahedronNormalScale, 0.5F, 1.0F},
            MeshVertex{ 0.5F, -0.5F, -0.5F,  kTetrahedronNormalScale,  kTetrahedronNormalScale, -kTetrahedronNormalScale, 0.0F, 0.0F},
            MeshVertex{-0.5F,  0.5F, -0.5F,  kTetrahedronNormalScale,  kTetrahedronNormalScale, -kTetrahedronNormalScale, 1.0F, 0.0F},
            // BCD, opposite A
            MeshVertex{-0.5F, -0.5F,  0.5F, -kTetrahedronNormalScale, -kTetrahedronNormalScale, -kTetrahedronNormalScale, 0.5F, 1.0F},
            MeshVertex{-0.5F,  0.5F, -0.5F, -kTetrahedronNormalScale, -kTetrahedronNormalScale, -kTetrahedronNormalScale, 0.0F, 0.0F},
            MeshVertex{ 0.5F, -0.5F, -0.5F, -kTetrahedronNormalScale, -kTetrahedronNormalScale, -kTetrahedronNormalScale, 1.0F, 0.0F},
    };

    inline constexpr std::array<core::u32, 12> kTetrahedronIndices = {
             0,  1,  2,
             3,  4,  5,
             6,  7,  8,
             9, 10, 11,
    };
    // clang-format on

    [[nodiscard]] constexpr MeshDataView builtinMeshData(BuiltinMeshKind kind) noexcept {
        switch (kind) {
            case BuiltinMeshKind::Cube:
                return MeshDataView{
                    .vertices = kCubeVertices,
                    .indices  = kCubeIndices,
                };
            case BuiltinMeshKind::Tetrahedron:
                return MeshDataView{
                    .vertices = kTetrahedronVertices,
                    .indices  = kTetrahedronIndices,
                };
        }

        return {};
    }

} // namespace delta::grfx::mesh

#endif // DELTA_GRFX_MESH_BUILTINS_HPP
