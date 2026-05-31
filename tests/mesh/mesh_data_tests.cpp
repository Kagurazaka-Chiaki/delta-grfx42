#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"
#include "mesh/builtins.hpp"
#include "mesh/mesh_data.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::mesh {
    namespace {

        TEST_CASE("MeshVertex stores vector constructor values") {
            MeshVertex const vertex{
                math::Vec3{1.0F, 2.0F, 3.0F},
                math::Vec3{0.0F, 1.0F, 0.0F},
                math::Vec2{0.25F, 0.75F},
            };

            CHECK(vertex.position == math::Vec3{1.0F, 2.0F, 3.0F});
            CHECK(vertex.normal == math::Vec3{0.0F, 1.0F, 0.0F});
            CHECK(vertex.tex_coord == math::Vec2{0.25F, 0.75F});
            CHECK(vertex.tangent == math::Vec4{1.0F, 0.0F, 0.0F, 1.0F});
            CHECK_FALSE(vertex.has_tangent);
        }

        TEST_CASE("MeshVertex stores scalar constructor values") {
            MeshVertex const vertex{1.0F, 2.0F, 3.0F, 0.0F, 1.0F, 0.0F, 0.25F, 0.75F};

            CHECK(vertex.position == math::Vec3{1.0F, 2.0F, 3.0F});
            CHECK(vertex.normal == math::Vec3{0.0F, 1.0F, 0.0F});
            CHECK(vertex.tex_coord == math::Vec2{0.25F, 0.75F});
            CHECK(vertex.tangent == math::Vec4{1.0F, 0.0F, 0.0F, 1.0F});
            CHECK_FALSE(vertex.has_tangent);
        }

        TEST_CASE("MeshVertex stores authored tangent values") {
            MeshVertex const vertex{
                math::Vec3{1.0F, 2.0F, 3.0F},
                math::Vec3{0.0F, 1.0F, 0.0F},
                math::Vec2{0.25F, 0.75F},
                math::Vec4{0.0F, 0.0F, 1.0F, -1.0F},
            };

            CHECK(vertex.tangent == math::Vec4{0.0F, 0.0F, 1.0F, -1.0F});
            CHECK(vertex.has_tangent);
        }

        TEST_CASE("builtin cube mesh data view is valid") {
            MeshDataView const view = builtinMeshData(BuiltinMeshKind::Cube);

            CHECK(view.isValid());
            CHECK(view.vertices.size() == 24U);
            CHECK(view.indices.size() == 36U);
            CHECK(view.indices.size() % 3U == 0U);
        }

        TEST_CASE("builtin tetrahedron mesh data view is valid") {
            MeshDataView const view = builtinMeshData(BuiltinMeshKind::Tetrahedron);

            CHECK(view.isValid());
            CHECK(view.vertices.size() == 12U);
            CHECK(view.indices.size() == 12U);
            CHECK(view.indices.size() % 3U == 0U);
        }

        TEST_CASE("MeshData can own copied builtin mesh data") {
            MeshDataView const view = builtinMeshData(BuiltinMeshKind::Cube);
            MeshData const     mesh{view};

            CHECK(mesh.isValid());
            CHECK(mesh.vertices.size() == view.vertices.size());
            CHECK(mesh.indices.size() == view.indices.size());
        }

        TEST_CASE("builtin mesh data carries unit normals and uv coordinates") {
            BuiltinMeshKind const builtin_meshes[] = {
                BuiltinMeshKind::Cube,
                BuiltinMeshKind::Tetrahedron,
            };

            for (BuiltinMeshKind const builtin_mesh: builtin_meshes) {
                MeshDataView const view = builtinMeshData(builtin_mesh);
                for (MeshVertex const &vertex: view.vertices) {
                    CHECK(math::isNearlyEqual(math::length(vertex.normal), math::Scalar{1}));
                    CHECK(vertex.tex_coord.x >= 0.0F);
                    CHECK(vertex.tex_coord.x <= 1.0F);
                    CHECK(vertex.tex_coord.y >= 0.0F);
                    CHECK(vertex.tex_coord.y <= 1.0F);
                }
            }
        }

    } // namespace
} // namespace delta::grfx::mesh
