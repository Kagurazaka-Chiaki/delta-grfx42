#include "asset/mesh/obj_importer.hpp"

#include "asset/mesh/import_result.hpp"
#include "asset/mesh/import_transform.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/texture/texture_asset.hpp"
#include "core/result.hpp"
#include "core/types.hpp"
#include "math/vector.hpp"
#include "mesh/mesh_data.hpp"

#include <filesystem>

#include "coordinate/texture.hpp"

#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wunused-function"
#endif
#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>
#if defined(__clang__)
    #pragma clang diagnostic pop
#endif

#include <algorithm>
#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace delta::grfx::asset::mesh {
    namespace {

        [[nodiscard]] math::Vec3 transformPosition(
            math::Vec3                       position,
            StaticMeshImportTransform const &transform
        ) noexcept {
            math::Vec4 const transformed =
                transform.position_transform * math::Vec4{position.x, position.y, position.z, 1.0F};
            if (math::isNearlyZero(transformed.w) || transformed.w == 1.0F) {
                return {transformed.x, transformed.y, transformed.z};
            }

            return {transformed.x / transformed.w, transformed.y / transformed.w, transformed.z / transformed.w};
        }

        [[nodiscard]] math::Vec3 transformNormal(
            math::Vec3                       normal,
            StaticMeshImportTransform const &transform
        ) noexcept {
            return math::normalized(transform.normal_transform * normal);
        }

        [[nodiscard]] bool readObjPosition(
            tinyobj::attrib_t const         &attrib,
            int                              vertex_index,
            StaticMeshImportTransform const &transform,
            math::Vec3                      &out_position
        ) noexcept {
            if (vertex_index < 0) {
                return false;
            }

            std::size_t const offset = static_cast<std::size_t>(vertex_index) * 3U;
            if (offset + 2U >= attrib.vertices.size()) {
                return false;
            }

            out_position = transformPosition(
                math::Vec3{
                    attrib.vertices[offset],
                    attrib.vertices[offset + 1U],
                    attrib.vertices[offset + 2U],
                },
                transform
            );
            return true;
        }

        [[nodiscard]] bool readObjNormal(
            tinyobj::attrib_t const         &attrib,
            int                              normal_index,
            StaticMeshImportTransform const &transform,
            math::Vec3                      &out_normal
        ) noexcept {
            if (normal_index < 0) {
                return false;
            }

            std::size_t const offset = static_cast<std::size_t>(normal_index) * 3U;
            if (offset + 2U >= attrib.normals.size()) {
                return false;
            }

            out_normal = transformNormal(
                math::Vec3{
                    attrib.normals[offset],
                    attrib.normals[offset + 1U],
                    attrib.normals[offset + 2U],
                },
                transform
            );
            return true;
        }

        [[nodiscard]] math::Vec2 readObjTexCoord(tinyobj::attrib_t const &attrib, int texcoord_index) noexcept {
            if (texcoord_index < 0) {
                return {};
            }

            std::size_t const offset = static_cast<std::size_t>(texcoord_index) * 2U;
            if (offset + 1U >= attrib.texcoords.size()) {
                return {};
            }

            return {
                attrib.texcoords[offset],
                attrib.texcoords[offset + 1U],
            };
        }

        void includeInBounds(StaticMeshBounds &bounds, math::Vec3 position) noexcept {
            bounds.minimum.x = std::min(bounds.minimum.x, position.x);
            bounds.minimum.y = std::min(bounds.minimum.y, position.y);
            bounds.minimum.z = std::min(bounds.minimum.z, position.z);
            bounds.maximum.x = std::max(bounds.maximum.x, position.x);
            bounds.maximum.y = std::max(bounds.maximum.y, position.y);
            bounds.maximum.z = std::max(bounds.maximum.z, position.z);
        }

        void generateMissingObjNormals(
            delta::grfx::mesh::MeshData &mesh_data,
            std::vector<bool> const     &missing_normals
        ) {
            for (std::size_t index = 0; index + 2U < mesh_data.indices.size(); index += 3U) {
                core::u32 const first_index  = mesh_data.indices[index];
                core::u32 const second_index = mesh_data.indices[index + 1U];
                core::u32 const third_index  = mesh_data.indices[index + 2U];

                delta::grfx::mesh::MeshVertex const &first  = mesh_data.vertices[first_index];
                delta::grfx::mesh::MeshVertex const &second = mesh_data.vertices[second_index];
                delta::grfx::mesh::MeshVertex const &third  = mesh_data.vertices[third_index];
                math::Vec3 const                     face_normal =
                    math::normalized(math::cross(second.position - first.position, third.position - first.position));

                if (missing_normals[first_index]) {
                    mesh_data.vertices[first_index].normal += face_normal;
                }
                if (missing_normals[second_index]) {
                    mesh_data.vertices[second_index].normal += face_normal;
                }
                if (missing_normals[third_index]) {
                    mesh_data.vertices[third_index].normal += face_normal;
                }
            }

            for (delta::grfx::mesh::MeshVertex &vertex: mesh_data.vertices) {
                vertex.normal = math::normalized(vertex.normal);
            }
        }

        [[nodiscard]] asset::material::MaterialAsset defaultMaterialAsset(std::string name = "Default") {
            asset::material::MaterialAsset material =
                asset::material::makeBuiltinMaterialAsset(asset::material::BuiltinMaterialAssetKind::Default);
            material.name = std::move(name);
            return material;
        }

        [[nodiscard]] std::optional<std::string> textureUriFromObjTextureName(
            std::string_view source_canonical_uri,
            std::string_view texture_name
        ) {
            if (texture_name.empty()) {
                return std::nullopt;
            }

            std::string normalized_texture_name{texture_name};
            std::ranges::replace(normalized_texture_name, '\\', '/');
            bool const has_parent_segment = normalized_texture_name == ".." ||
                                            normalized_texture_name.starts_with("../") ||
                                            normalized_texture_name.find("/../") != std::string::npos ||
                                            normalized_texture_name.ends_with("/..");
            if (normalized_texture_name.find("://") != std::string::npos) {
                return normalized_texture_name;
            }
            if (normalized_texture_name.starts_with('/') || normalized_texture_name.find(':') != std::string::npos ||
                has_parent_segment) {
                return std::nullopt;
            }

            std::string       source_uri{source_canonical_uri};
            std::size_t const fragment_pos = source_uri.find('#');
            if (fragment_pos != std::string::npos) {
                source_uri.erase(fragment_pos);
            }

            std::size_t const scheme_pos = source_uri.find("://");
            if (scheme_pos == std::string::npos) {
                return std::nullopt;
            }

            std::size_t const directory_pos = source_uri.find_last_of('/');
            if (directory_pos == std::string::npos || directory_pos <= scheme_pos + 2U) {
                return std::nullopt;
            }

            return source_uri.substr(0, directory_pos + 1U) + normalized_texture_name;
        }

        [[nodiscard]] StaticMeshMaterialSlot materialSlotFrom(
            tinyobj::material_t const &source_material,
            std::string_view           source_canonical_uri
        ) {
            asset::material::MaterialAsset material = defaultMaterialAsset(source_material.name.empty() ? "Material" : source_material.name);
            float const                    alpha    = static_cast<float>(source_material.dissolve);
            material.base_color                     = math::Vec4{
                static_cast<float>(source_material.diffuse[0]),
                static_cast<float>(source_material.diffuse[1]),
                static_cast<float>(source_material.diffuse[2]),
                alpha,
            };
            material.alpha_mode = alpha < 1.0F ? asset::material::MaterialAlphaMode::Blend
                                               : asset::material::MaterialAlphaMode::Opaque;

            std::optional<std::string> const texture_uri = textureUriFromObjTextureName(
                source_canonical_uri,
                source_material.diffuse_texname
            );
            if (texture_uri.has_value()) {
                material.base_color_texture = asset::texture::assetTextureAssetRef(
                    *texture_uri,
                    coordinate::TextureVOrigin::Bottom
                );
            }

            return StaticMeshMaterialSlot{
                .name             = material.name,
                .default_material = std::move(material),
            };
        }

        [[nodiscard]] std::vector<StaticMeshMaterialSlot> materialSlotsFrom(
            std::vector<tinyobj::material_t> const &materials,
            std::string_view                        source_canonical_uri
        ) {
            std::vector<StaticMeshMaterialSlot> slots;
            slots.reserve(materials.size());
            for (tinyobj::material_t const &material: materials) {
                slots.push_back(materialSlotFrom(material, source_canonical_uri));
            }
            return slots;
        }

        [[nodiscard]] core::usize materialSlotIndexForFace(
            int                                  material_id,
            std::vector<StaticMeshMaterialSlot> &slots,
            std::optional<core::usize>          &default_slot_index
        ) {
            if (material_id >= 0 && static_cast<std::size_t>(material_id) < slots.size()) {
                return static_cast<core::usize>(material_id);
            }

            if (!default_slot_index.has_value()) {
                default_slot_index = slots.size();
                slots.push_back(StaticMeshMaterialSlot{
                    .name             = "Default",
                    .default_material = defaultMaterialAsset(),
                });
            }
            return *default_slot_index;
        }

        void appendPrimitive(
            std::vector<StaticMeshPrimitive> &primitives,
            core::usize                       index_start,
            core::usize                       index_count,
            core::usize                       material_slot_index
        ) {
            if (index_count == 0) {
                return;
            }

            if (!primitives.empty()) {
                StaticMeshPrimitive &last_primitive = primitives.back();
                if (last_primitive.index_start + last_primitive.index_count == index_start &&
                    last_primitive.material_slot_index == material_slot_index) {
                    last_primitive.index_count += index_count;
                    return;
                }
            }

            primitives.push_back(StaticMeshPrimitive{
                .index_start         = index_start,
                .index_count         = index_count,
                .material_slot_index = material_slot_index,
            });
        }

    } // namespace

    StaticMeshImportResult importObjStaticMesh(
        std::filesystem::path const &path,
        ObjStaticMeshImportOptions   options
    ) {
        tinyobj::attrib_t                attrib;
        std::vector<tinyobj::shape_t>    shapes;
        std::vector<tinyobj::material_t> materials;
        std::string                      warning;
        std::string                      error;
        std::string const                obj_path          = path.string();
        std::string const                material_base_dir = path.parent_path().generic_string() + "/";

        bool const loaded = tinyobj::LoadObj(
            &attrib,
            &shapes,
            &materials,
            &warning,
            &error,
            obj_path.c_str(),
            material_base_dir.c_str(),
            true
        );
        if (!loaded) {
            std::string message = error.empty() ? "Failed to load OBJ static mesh asset." : error;
            if (!warning.empty()) {
                message += " Warning: " + warning;
            }
            return core::fail(core::ErrorCode::IoError, std::move(message));
        }

        delta::grfx::mesh::MeshData         mesh_data;
        std::vector<bool>                   missing_normals;
        std::vector<StaticMeshPrimitive>    primitives;
        std::vector<StaticMeshMaterialSlot> material_slots = materialSlotsFrom(
            materials,
            options.source_canonical_uri
        );
        std::optional<core::usize> default_slot_index;
        StaticMeshBounds           bounds{};
        bool                       has_bounds = false;

        for (tinyobj::shape_t const &shape: shapes) {
            std::size_t index_offset = 0;
            for (std::size_t face_index = 0; face_index < shape.mesh.num_face_vertices.size(); ++face_index) {
                int const vertex_count = shape.mesh.num_face_vertices[face_index];
                if (vertex_count != 3) {
                    return core::fail(core::ErrorCode::ParseError, "OBJ static mesh contains a non-triangle face.");
                }

                core::usize const primitive_index_start = mesh_data.indices.size();
                int const         material_id           = face_index < shape.mesh.material_ids.size() ? shape.mesh.material_ids[face_index] : -1;
                core::usize const material_slot_index =
                    materialSlotIndexForFace(material_id, material_slots, default_slot_index);

                for (int vertex_index = 0; vertex_index < vertex_count; ++vertex_index) {
                    tinyobj::index_t const &index = shape.mesh.indices[index_offset + static_cast<std::size_t>(vertex_index)];
                    if (mesh_data.vertices.size() >= std::numeric_limits<core::u32>::max()) {
                        return core::fail(
                            core::ErrorCode::ParseError,
                            "OBJ static mesh has too many vertices for 32-bit indices."
                        );
                    }

                    math::Vec3 position{};
                    if (!readObjPosition(attrib, index.vertex_index, options.transform, position)) {
                        return core::fail(
                            core::ErrorCode::ParseError,
                            "OBJ static mesh contains an invalid position index."
                        );
                    }

                    math::Vec3 normal{};
                    bool const has_normal = readObjNormal(attrib, index.normal_index, options.transform, normal);

                    mesh_data.vertices.push_back(delta::grfx::mesh::MeshVertex{
                        position,
                        normal,
                        readObjTexCoord(attrib, index.texcoord_index),
                    });
                    missing_normals.push_back(!has_normal);
                    mesh_data.indices.push_back(static_cast<core::u32>(mesh_data.vertices.size() - 1U));

                    if (!has_bounds) {
                        bounds     = StaticMeshBounds{.minimum = position, .maximum = position};
                        has_bounds = true;
                    } else {
                        includeInBounds(bounds, position);
                    }
                }

                appendPrimitive(primitives, primitive_index_start, 3U, material_slot_index);
                index_offset += static_cast<std::size_t>(vertex_count);
            }
        }

        if (!mesh_data.isValid() || !has_bounds) {
            return core::fail(core::ErrorCode::ParseError, "OBJ static mesh contains no valid triangle geometry.");
        }

        generateMissingObjNormals(mesh_data, missing_normals);

        StaticMeshAsset asset{};
        asset.material_slots = std::move(material_slots);
        asset.lods.push_back(StaticMeshAssetLod{.mesh = std::move(mesh_data), .primitives = std::move(primitives)});
        asset.bounds = bounds;

        return asset;
    }

} // namespace delta::grfx::asset::mesh
