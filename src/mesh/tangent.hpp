#ifndef DELTA_GRFX_MESH_TANGENT_HPP
#define DELTA_GRFX_MESH_TANGENT_HPP

#include "core/types.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "mesh/mesh_data.hpp"

#include <vector>

namespace delta::grfx::mesh {

    [[nodiscard]] inline math::Vec3 tangentDirection(math::Vec4 tangent) noexcept {
        return {tangent.x, tangent.y, tangent.z};
    }

    [[nodiscard]] inline math::Vec3 fallbackTangentForNormal(math::Vec3 normal) noexcept {
        math::Vec3 const n = math::isNearlyZero(normal) ? math::Vec3{0.0F, 0.0F, 1.0F} : math::normalized(normal);
        math::Vec3 const reference =
            math::abs(n.z) < 0.9F ? math::Vec3{0.0F, 0.0F, 1.0F} : math::Vec3{0.0F, 1.0F, 0.0F};
        math::Vec3 tangent = math::cross(reference, n);
        if (math::isNearlyZero(tangent)) {
            tangent = {1.0F, 0.0F, 0.0F};
        }
        return math::normalized(tangent);
    }

    [[nodiscard]] inline math::Vec4 orthonormalTangent(
        math::Vec3 normal,
        math::Vec3 tangent,
        float      handedness
    ) noexcept {
        math::Vec3 const n = math::isNearlyZero(normal) ? math::Vec3{0.0F, 0.0F, 1.0F} : math::normalized(normal);
        math::Vec3       t = tangent - n * math::dot(n, tangent);
        if (math::isNearlyZero(t) || !math::isFinite(t)) {
            t = fallbackTangentForNormal(n);
        } else {
            t = math::normalized(t);
        }
        return {t.x, t.y, t.z, handedness < 0.0F ? -1.0F : 1.0F};
    }

    inline void generateMissingTangents(MeshData &mesh_data) {
        if (!mesh_data.isValid()) {
            return;
        }

        bool has_missing_tangent = false;
        for (MeshVertex const &vertex: mesh_data.vertices) {
            has_missing_tangent = has_missing_tangent || !vertex.has_tangent;
        }
        if (!has_missing_tangent) {
            return;
        }

        std::vector<math::Vec3> tangent_accum(mesh_data.vertices.size());
        std::vector<math::Vec3> bitangent_accum(mesh_data.vertices.size());

        for (core::usize index = 0; index + 2U < mesh_data.indices.size(); index += 3U) {
            core::u32 const first_index  = mesh_data.indices[index];
            core::u32 const second_index = mesh_data.indices[index + 1U];
            core::u32 const third_index  = mesh_data.indices[index + 2U];
            if (first_index >= mesh_data.vertices.size() || second_index >= mesh_data.vertices.size() ||
                third_index >= mesh_data.vertices.size()) {
                continue;
            }

            MeshVertex const &first  = mesh_data.vertices[first_index];
            MeshVertex const &second = mesh_data.vertices[second_index];
            MeshVertex const &third  = mesh_data.vertices[third_index];

            math::Vec3 const edge1 = second.position - first.position;
            math::Vec3 const edge2 = third.position - first.position;
            math::Vec2 const uv1   = second.tex_coord - first.tex_coord;
            math::Vec2 const uv2   = third.tex_coord - first.tex_coord;
            float const      det   = uv1.x * uv2.y - uv2.x * uv1.y;
            if (math::isNearlyZero(det)) {
                continue;
            }

            float const      inv_det   = 1.0F / det;
            math::Vec3 const tangent   = (edge1 * uv2.y - edge2 * uv1.y) * inv_det;
            math::Vec3 const bitangent = (edge2 * uv1.x - edge1 * uv2.x) * inv_det;
            if (!math::isFinite(tangent) || !math::isFinite(bitangent)) {
                continue;
            }

            tangent_accum[first_index] += tangent;
            tangent_accum[second_index] += tangent;
            tangent_accum[third_index] += tangent;
            bitangent_accum[first_index] += bitangent;
            bitangent_accum[second_index] += bitangent;
            bitangent_accum[third_index] += bitangent;
        }

        for (core::usize vertex_index = 0; vertex_index < mesh_data.vertices.size(); ++vertex_index) {
            MeshVertex &vertex = mesh_data.vertices[vertex_index];
            if (vertex.has_tangent) {
                continue;
            }

            math::Vec3 const normal  = math::isNearlyZero(vertex.normal)
                                         ? math::Vec3{0.0F, 0.0F, 1.0F}
                                         : math::normalized(vertex.normal);
            math::Vec3       tangent = tangent_accum[vertex_index];
            if (math::isNearlyZero(tangent)) {
                tangent = fallbackTangentForNormal(normal);
            }

            float handedness = 1.0F;
            if (!math::isNearlyZero(bitangent_accum[vertex_index])) {
                handedness = math::dot(math::cross(normal, math::normalized(tangent)), bitangent_accum[vertex_index]) <
                                     0.0F
                               ? -1.0F
                               : 1.0F;
            }

            vertex.tangent     = orthonormalTangent(normal, tangent, handedness);
            vertex.has_tangent = true;
        }
    }

} // namespace delta::grfx::mesh

#endif // DELTA_GRFX_MESH_TANGENT_HPP
