#ifndef DELTA_GRFX_MESH_MESH_DATA_HPP
#define DELTA_GRFX_MESH_MESH_DATA_HPP

#include "core/types.hpp"
#include "math/vector.hpp"

#include <span>
#include <vector>

namespace delta::grfx::mesh {

    // MeshData 只表达 CPU 侧几何数据；不携带 asset、scene、GPU buffer 或 material 语义。
    struct MeshVertex {
        constexpr MeshVertex() = default;

        constexpr MeshVertex(math::Vec3 position, math::Vec3 normal, math::Vec2 tex_coord) noexcept
            : position{position}, normal{normal}, tex_coord{tex_coord} {
        }

        constexpr MeshVertex(
            math::Vec3 position,
            math::Vec3 normal,
            math::Vec2 tex_coord,
            math::Vec4 tangent
        ) noexcept
            : position{position}, normal{normal}, tex_coord{tex_coord}, tangent{tangent}, has_tangent{true} {
        }

        constexpr MeshVertex(
            float px,
            float py,
            float pz,
            float nx,
            float ny,
            float nz,
            float u,
            float v
        ) noexcept
            : position{px, py, pz}, normal{nx, ny, nz}, tex_coord{u, v} {
        }

        math::Vec3 position{};
        math::Vec3 normal{};
        math::Vec2 tex_coord{};
        math::Vec4 tangent{1.0F, 0.0F, 0.0F, 1.0F};
        bool       has_tangent = false;
    };

    struct MeshDataView {
        std::span<MeshVertex const> vertices;
        std::span<core::u32 const>  indices;

        [[nodiscard]] bool isValid() const noexcept {
            return !vertices.empty() && !indices.empty() && indices.size() % 3U == 0U;
        }
    };

    struct MeshData {
        MeshData() = default;

        explicit MeshData(MeshDataView view)
            : vertices{view.vertices.begin(), view.vertices.end()}, indices{view.indices.begin(), view.indices.end()} {
        }

        std::vector<MeshVertex> vertices;
        std::vector<core::u32>  indices;

        [[nodiscard]] bool isValid() const noexcept {
            return !vertices.empty() && !indices.empty() && indices.size() % 3U == 0U;
        }
    };

} // namespace delta::grfx::mesh

#endif // DELTA_GRFX_MESH_MESH_DATA_HPP
