#include "asset/material/material_asset.hpp"
#include "asset/mesh/import_result.hpp"
#include "asset/mesh/import_transform.hpp"
#include "asset/mesh/obj_importer.hpp"
#include "core/result.hpp"
#include "math/matrix.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"
#include "mesh/mesh_data.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <utility>

#include "coordinate/space.hpp"
#include "coordinate/texture.hpp"

namespace delta::grfx::asset::mesh {
    namespace {

        [[nodiscard]] std::filesystem::path testRoot() {
            return std::filesystem::temp_directory_path() / "delta_grfx_obj_importer_tests";
        }

        [[nodiscard]] std::filesystem::path writeObj(std::string name, std::string text) {
            std::filesystem::path const root = testRoot();
            std::filesystem::create_directories(root);
            std::filesystem::path const path = root / std::move(name);
            std::ofstream               output{path, std::ios::out | std::ios::binary};
            output << text;
            return path;
        }

        [[nodiscard]] std::filesystem::path writeFile(std::string name, std::string text) {
            return writeObj(std::move(name), std::move(text));
        }

        [[nodiscard]] std::string triangleObjWithNormal() {
            return R"(v 1 2 3
v 2 2 3
v 1 3 3
vt 0 0
vt 1 0
vt 0 1
vn 0 1 0
f 1/1/1 2/2/1 3/3/1
)";
        }

        [[nodiscard]] std::string triangleObjWithoutNormal() {
            return R"(v 0 0 0
v 1 0 0
v 0 1 0
f 1 2 3
)";
        }

        TEST_CASE("OBJ static mesh importer preserves positions with identity transform") {
            std::filesystem::path const path = writeObj("identity.obj", triangleObjWithNormal());

            StaticMeshImportResult const result = importObjStaticMesh(
                path,
                ObjStaticMeshImportOptions{
                    .transform = staticMeshImportTransform(
                        coordinate::WorldSpaceId::DefaultWorld,
                        coordinate::WorldSpaceId::DefaultWorld
                    ),
                }
            );

            CHECK(core::ok(result));
            if (core::ok(result)) {
                CHECK(result->bounds.minimum == math::Vec3{1.0F, 2.0F, 3.0F});
                CHECK(result->bounds.maximum == math::Vec3{2.0F, 3.0F, 3.0F});
                CHECK(result->lods.front().mesh.vertices.front().position == math::Vec3{1.0F, 2.0F, 3.0F});
                CHECK(math::isNearlyEqual(result->lods.front().mesh.vertices.front().normal, math::Vec3{0.0F, 1.0F, 0.0F}));
                CHECK(result->material_slots.size() == 1U);
                CHECK(result->lods.front().primitives.size() == 1U);
                CHECK(result->lods.front().primitives.front().index_start == 0U);
                CHECK(result->lods.front().primitives.front().index_count == result->lods.front().mesh.indices.size());
                CHECK(result->lods.front().primitives.front().material_slot_index == 0U);
            }

            std::filesystem::remove_all(testRoot());
        }

        TEST_CASE("OBJ static mesh importer imports raw coordinates by default") {
            std::filesystem::path const path = writeObj("default_identity.obj", triangleObjWithNormal());

            StaticMeshImportResult const result = importObjStaticMesh(path);

            CHECK(core::ok(result));
            if (core::ok(result)) {
                CHECK(result->bounds.minimum == math::Vec3{1.0F, 2.0F, 3.0F});
                CHECK(result->bounds.maximum == math::Vec3{2.0F, 3.0F, 3.0F});
                CHECK(result->lods.front().mesh.vertices.front().position == math::Vec3{1.0F, 2.0F, 3.0F});
                CHECK(math::isNearlyEqual(result->lods.front().mesh.vertices.front().normal, math::Vec3{0.0F, 1.0F, 0.0F}));
            }

            std::filesystem::remove_all(testRoot());
        }

        TEST_CASE("OBJ static mesh importer explicitly converts OBJ Y-up assets to default world") {
            std::filesystem::path const path = writeObj("y_up_to_z_up.obj", triangleObjWithNormal());

            StaticMeshImportResult const result = importObjStaticMesh(
                path,
                ObjStaticMeshImportOptions{
                    .transform = staticMeshImportTransform(
                        coordinate::WorldSpaceId::ObjYUpWorld,
                        coordinate::WorldSpaceId::DefaultWorld
                    ),
                }
            );

            CHECK(core::ok(result));
            if (core::ok(result)) {
                CHECK(result->bounds.minimum == math::Vec3{1.0F, -3.0F, 2.0F});
                CHECK(result->bounds.maximum == math::Vec3{2.0F, -3.0F, 3.0F});
                CHECK(result->lods.front().mesh.vertices.front().position == math::Vec3{1.0F, -3.0F, 2.0F});
                CHECK(math::isNearlyEqual(result->lods.front().mesh.vertices.front().normal, math::Vec3{0.0F, 0.0F, 1.0F}));
            }

            std::filesystem::remove_all(testRoot());
        }

        TEST_CASE("OBJ static mesh importer applies custom position and normal transforms") {
            std::filesystem::path const     path = writeObj("custom_transform.obj", triangleObjWithNormal());
            StaticMeshImportTransform const transform{
                .position_transform =
                    math::Mat4x4{
                                 {2.0F, 0.0F, 0.0F, 10.0F},
                                 {0.0F, 3.0F, 0.0F, 20.0F},
                                 {0.0F, 0.0F, 4.0F, 30.0F},
                                 {0.0F, 0.0F, 0.0F, 1.0F},
                                 },
                .normal_transform =
                    math::Mat3x3{
                                 {0.0F, 1.0F, 0.0F},
                                 {1.0F, 0.0F, 0.0F},
                                 {0.0F, 0.0F, 1.0F},
                                 },
            };

            StaticMeshImportResult const result =
                importObjStaticMesh(path, ObjStaticMeshImportOptions{.transform = transform});

            CHECK(core::ok(result));
            if (core::ok(result)) {
                CHECK(result->lods.front().mesh.vertices.front().position == math::Vec3{12.0F, 26.0F, 42.0F});
                CHECK(math::isNearlyEqual(result->lods.front().mesh.vertices.front().normal, math::Vec3{1.0F, 0.0F, 0.0F}));
            }

            std::filesystem::remove_all(testRoot());
        }

        TEST_CASE("OBJ static mesh importer generates normals in target space") {
            std::filesystem::path const path = writeObj("missing_normals.obj", triangleObjWithoutNormal());

            StaticMeshImportResult const result = importObjStaticMesh(path);

            CHECK(core::ok(result));
            if (core::ok(result)) {
                for (delta::grfx::mesh::MeshVertex const &vertex: result->lods.front().mesh.vertices) {
                    CHECK(math::isNearlyEqual(vertex.normal, math::Vec3{0.0F, 0.0F, 1.0F}));
                }
            }

            std::filesystem::remove_all(testRoot());
        }

        TEST_CASE("OBJ static mesh importer maps MTL materials to slots and primitives") {
            (void) writeFile(
                "multi.mtl",
                R"(newmtl Red
Kd 1.0 0.0 0.0
d 0.5
map_Kd textures/red.png

newmtl Blue
Kd 0.0 0.0 1.0
d 1.0
)"
            );
            std::filesystem::path const path = writeObj(
                "multi.obj",
                R"(mtllib multi.mtl
v 0 0 0
v 1 0 0
v 0 1 0
v 1 1 0
usemtl Red
f 1 2 3
usemtl Blue
f 2 4 3
)"
            );

            StaticMeshImportResult const result = importObjStaticMesh(
                path,
                ObjStaticMeshImportOptions{
                    .transform = staticMeshImportTransform(
                        coordinate::WorldSpaceId::DefaultWorld,
                        coordinate::WorldSpaceId::DefaultWorld
                    ),
                    .source_canonical_uri = "content://models/multi.obj",
                }
            );

            CHECK(core::ok(result));
            if (!core::ok(result)) {
                std::filesystem::remove_all(testRoot());
                return;
            }

            CHECK(result->material_slots.size() == 2U);
            CHECK(result->material_slots[0].name == "Red");
            CHECK(result->material_slots[0].default_material.base_color == math::Vec4{1.0F, 0.0F, 0.0F, 0.5F});
            CHECK(result->material_slots[0].default_material.alpha_mode == asset::material::MaterialAlphaMode::Blend);
            CHECK(result->material_slots[0].default_material.base_color_texture.has_value());
            if (result->material_slots[0].default_material.base_color_texture.has_value()) {
                CHECK(
                    result->material_slots[0].default_material.base_color_texture->canonical_uri ==
                    "content://models/textures/red.png"
                );
                CHECK(
                    result->material_slots[0].default_material.base_color_texture->v_origin ==
                    coordinate::TextureVOrigin::Bottom
                );
            }
            CHECK(result->material_slots[1].name == "Blue");
            CHECK(result->material_slots[1].default_material.base_color == math::Vec4{0.0F, 0.0F, 1.0F, 1.0F});
            CHECK(result->material_slots[1].default_material.alpha_mode == asset::material::MaterialAlphaMode::Opaque);

            CHECK(result->lods.front().primitives.size() == 2U);
            CHECK(result->lods.front().primitives[0].index_start == 0U);
            CHECK(result->lods.front().primitives[0].index_count == 3U);
            CHECK(result->lods.front().primitives[0].material_slot_index == 0U);
            CHECK(result->lods.front().primitives[1].index_start == 3U);
            CHECK(result->lods.front().primitives[1].index_count == 3U);
            CHECK(result->lods.front().primitives[1].material_slot_index == 1U);

            std::filesystem::remove_all(testRoot());
        }

    } // namespace
} // namespace delta::grfx::asset::mesh
