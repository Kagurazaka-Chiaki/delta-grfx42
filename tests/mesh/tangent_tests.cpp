#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "mesh/mesh_data.hpp"
#include "mesh/tangent.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::mesh {
    namespace {

        [[nodiscard]] MeshVertex vertex(float x, float y, float u, float v) {
            return MeshVertex{
                math::Vec3{x, y, 0.0F},
                math::Vec3{0.0F, 0.0F, 1.0F},
                math::Vec2{u, v},
            };
        }

        TEST_CASE("generateMissingTangents creates positive U tangent for a quad") {
            MeshData mesh{};
            mesh.vertices = {
                vertex(0.0F, 0.0F, 0.0F, 0.0F),
                vertex(1.0F, 0.0F, 1.0F, 0.0F),
                vertex(1.0F, 1.0F, 1.0F, 1.0F),
                vertex(0.0F, 1.0F, 0.0F, 1.0F),
            };
            mesh.indices = {0U, 1U, 2U, 0U, 2U, 3U};

            generateMissingTangents(mesh);

            for (MeshVertex const &mesh_vertex: mesh.vertices) {
                CHECK(mesh_vertex.has_tangent);
                CHECK(math::isNearlyEqual(mesh_vertex.tangent.x, 1.0F));
                CHECK(math::isNearlyEqual(mesh_vertex.tangent.y, 0.0F));
                CHECK(math::isNearlyEqual(mesh_vertex.tangent.z, 0.0F));
                CHECK(math::isNearlyEqual(mesh_vertex.tangent.w, 1.0F));
            }
        }

        TEST_CASE("generateMissingTangents preserves mirrored UV handedness") {
            MeshData mesh{};
            mesh.vertices = {
                vertex(0.0F, 0.0F, 0.0F, 0.0F),
                vertex(1.0F, 0.0F, 1.0F, 0.0F),
                vertex(0.0F, 1.0F, 0.0F, -1.0F),
            };
            mesh.indices = {0U, 1U, 2U};

            generateMissingTangents(mesh);

            for (MeshVertex const &mesh_vertex: mesh.vertices) {
                CHECK(mesh_vertex.has_tangent);
                CHECK(mesh_vertex.tangent.w < 0.0F);
            }
        }

        TEST_CASE("generateMissingTangents handles degenerate UVs with a fallback tangent") {
            MeshData mesh{};
            mesh.vertices = {
                vertex(0.0F, 0.0F, 0.0F, 0.0F),
                vertex(1.0F, 0.0F, 0.0F, 0.0F),
                vertex(0.0F, 1.0F, 0.0F, 0.0F),
            };
            mesh.indices = {0U, 1U, 2U};

            generateMissingTangents(mesh);

            for (MeshVertex const &mesh_vertex: mesh.vertices) {
                CHECK(mesh_vertex.has_tangent);
                CHECK(math::isFinite(mesh_vertex.tangent));
                CHECK(math::isNearlyEqual(math::length(tangentDirection(mesh_vertex.tangent)), 1.0F));
            }
        }

    } // namespace
} // namespace delta::grfx::mesh
