#include "asset/gltf/static_mesh/geometry.hpp"

#include "asset/gltf/gltf_accessor_reader.hpp"
#include "asset/gltf/static_mesh/material.hpp"
#include "core/result.hpp"
#include "core/types.hpp"
#include "math/matrix.hpp"
#include "math/vector.hpp"
#include "mesh/tangent.hpp"

#include <algorithm>
#include <limits>
#include <optional>
#include <string>

#define TINYGLTF_NOEXCEPTION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include <tiny_gltf.h>

namespace delta::grfx::asset::gltf {
    namespace {

        [[nodiscard]] math::Vec3 transformPosition(
            math::Vec3                                    position,
            asset::mesh::StaticMeshImportTransform const &transform
        ) noexcept {
            math::Vec4 const transformed =
                transform.position_transform * math::Vec4{position.x, position.y, position.z, 1.0F};
            if (math::isNearlyZero(transformed.w) || transformed.w == 1.0F) {
                return {transformed.x, transformed.y, transformed.z};
            }

            return {transformed.x / transformed.w, transformed.y / transformed.w, transformed.z / transformed.w};
        }

        [[nodiscard]] math::Vec3 transformNormal(
            math::Vec3                                    normal,
            asset::mesh::StaticMeshImportTransform const &transform
        ) noexcept {
            return math::normalized(transform.normal_transform * normal);
        }

        [[nodiscard]] math::Vec4 transformTangent(
            math::Vec4                                    tangent,
            math::Vec3                                    normal,
            asset::mesh::StaticMeshImportTransform const &transform
        ) noexcept {
            math::Vec3 const transformed = transform.normal_transform * math::Vec3{tangent.x, tangent.y, tangent.z};
            float            handedness  = tangent.w < 0.0F ? -1.0F : 1.0F;
            if (math::determinant(transform.normal_transform) < 0.0F) {
                handedness = -handedness;
            }
            return delta::grfx::mesh::orthonormalTangent(normal, transformed, handedness);
        }

        void includeInBounds(asset::mesh::StaticMeshBounds &bounds, math::Vec3 position) noexcept {
            bounds.minimum.x = std::min(bounds.minimum.x, position.x);
            bounds.minimum.y = std::min(bounds.minimum.y, position.y);
            bounds.minimum.z = std::min(bounds.minimum.z, position.z);
            bounds.maximum.x = std::max(bounds.maximum.x, position.x);
            bounds.maximum.y = std::max(bounds.maximum.y, position.y);
            bounds.maximum.z = std::max(bounds.maximum.z, position.z);
        }

        [[nodiscard]] core::Result<GltfAccessorView> checkedAccessorView(
            tinygltf::Model const &model,
            int                    accessor_index,
            int                    expected_type,
            int                    expected_component_type,
            std::string const     &semantic_name
        ) {
            if (accessor_index < 0 || static_cast<core::usize>(accessor_index) >= model.accessors.size()) {
                return core::fail(core::ErrorCode::ParseError, "GLB static mesh contains an invalid " + semantic_name + " accessor index.");
            }

            tinygltf::Accessor const &accessor = model.accessors[static_cast<core::usize>(accessor_index)];
            if (accessor.sparse.isSparse) {
                return core::fail(core::ErrorCode::UnsupportedFormat, "GLB sparse accessors are not supported by the static mesh importer.");
            }
            if (accessor.type != expected_type || accessor.componentType != expected_component_type) {
                return core::fail(core::ErrorCode::ParseError, "GLB " + semantic_name + " accessor has an unsupported type.");
            }
            if (accessor.count == 0) {
                return core::fail(core::ErrorCode::ParseError, "GLB " + semantic_name + " accessor is empty.");
            }

            core::Result<GltfAccessorView> view = makeAccessorView(model, accessor_index);
            if (!core::ok(view)) {
                return core::fail(view.error());
            }
            return *view;
        }

        [[nodiscard]] core::Result<GltfAccessorView> indexAccessorView(
            tinygltf::Model const &model,
            int                    accessor_index
        ) {
            if (accessor_index < 0 || static_cast<core::usize>(accessor_index) >= model.accessors.size()) {
                return core::fail(core::ErrorCode::ParseError, "GLB static mesh contains an invalid index accessor.");
            }

            tinygltf::Accessor const &accessor = model.accessors[static_cast<core::usize>(accessor_index)];
            if (accessor.type != TINYGLTF_TYPE_SCALAR) {
                return core::fail(core::ErrorCode::ParseError, "GLB index accessor must be scalar.");
            }
            if (accessor.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE &&
                accessor.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT &&
                accessor.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT) {
                return core::fail(core::ErrorCode::ParseError, "GLB index accessor has an unsupported component type.");
            }

            return checkedAccessorView(model, accessor_index, TINYGLTF_TYPE_SCALAR, accessor.componentType, "index");
        }

        void appendPrimitive(
            std::vector<asset::mesh::StaticMeshPrimitive> &primitives,
            core::usize                                    index_start,
            core::usize                                    index_count,
            core::usize                                    material_slot_index
        ) {
            if (index_count == 0U) {
                return;
            }

            if (!primitives.empty()) {
                asset::mesh::StaticMeshPrimitive &last_primitive = primitives.back();
                if (last_primitive.index_start + last_primitive.index_count == index_start &&
                    last_primitive.material_slot_index == material_slot_index) {
                    last_primitive.index_count += index_count;
                    return;
                }
            }

            primitives.push_back(asset::mesh::StaticMeshPrimitive{
                .index_start         = index_start,
                .index_count         = index_count,
                .material_slot_index = material_slot_index,
            });
        }

        [[nodiscard]] auto findAttribute(
            tinygltf::Primitive const &primitive,
            char const                *name
        ) {
            return primitive.attributes.find(name);
        }

    } // namespace

    void generateGltfStaticMeshMissingNormals(GltfStaticMeshGeometry &geometry) {
        for (core::usize index = 0; index + 2U < geometry.mesh_data.indices.size(); index += 3U) {
            core::u32 const first_index  = geometry.mesh_data.indices[index];
            core::u32 const second_index = geometry.mesh_data.indices[index + 1U];
            core::u32 const third_index  = geometry.mesh_data.indices[index + 2U];

            delta::grfx::mesh::MeshVertex const &first  = geometry.mesh_data.vertices[first_index];
            delta::grfx::mesh::MeshVertex const &second = geometry.mesh_data.vertices[second_index];
            delta::grfx::mesh::MeshVertex const &third  = geometry.mesh_data.vertices[third_index];
            math::Vec3 const                     face_normal =
                math::normalized(math::cross(second.position - first.position, third.position - first.position));

            if (geometry.missing_normals[first_index]) {
                geometry.mesh_data.vertices[first_index].normal += face_normal;
            }
            if (geometry.missing_normals[second_index]) {
                geometry.mesh_data.vertices[second_index].normal += face_normal;
            }
            if (geometry.missing_normals[third_index]) {
                geometry.mesh_data.vertices[third_index].normal += face_normal;
            }
        }

        for (delta::grfx::mesh::MeshVertex &vertex: geometry.mesh_data.vertices) {
            vertex.normal = math::normalized(vertex.normal);
        }
    }

    core::Status appendGltfStaticMeshPrimitiveGeometry(
        tinygltf::Model const                        &model,
        tinygltf::Primitive const                    &primitive,
        asset::mesh::StaticMeshImportTransform const &transform,
        GltfStaticMeshGeometry                       &geometry
    ) {
        if (primitive.mode != TINYGLTF_MODE_TRIANGLES) {
            return core::fail(core::ErrorCode::ParseError, "GLB static mesh contains a non-triangle primitive.");
        }

        auto const position_attribute = findAttribute(primitive, "POSITION");
        if (position_attribute == primitive.attributes.end()) {
            return core::fail(core::ErrorCode::ParseError, "GLB static mesh primitive is missing POSITION.");
        }

        core::Result<GltfAccessorView> const positions = checkedAccessorView(
            model,
            position_attribute->second,
            TINYGLTF_TYPE_VEC3,
            TINYGLTF_COMPONENT_TYPE_FLOAT,
            "POSITION"
        );
        if (!core::ok(positions)) {
            return core::fail(positions.error());
        }

        std::optional<GltfAccessorView> normals;
        auto const                      normal_attribute = findAttribute(primitive, "NORMAL");
        if (normal_attribute != primitive.attributes.end()) {
            core::Result<GltfAccessorView> const normal_view = checkedAccessorView(
                model,
                normal_attribute->second,
                TINYGLTF_TYPE_VEC3,
                TINYGLTF_COMPONENT_TYPE_FLOAT,
                "NORMAL"
            );
            if (!core::ok(normal_view)) {
                return core::fail(normal_view.error());
            }
            if (normal_view->count != positions->count) {
                return core::fail(core::ErrorCode::ParseError, "GLB NORMAL count does not match POSITION count.");
            }
            normals = *normal_view;
        }

        std::optional<GltfAccessorView> tex_coords;
        auto const                      tex_coord_attribute = findAttribute(primitive, "TEXCOORD_0");
        if (tex_coord_attribute != primitive.attributes.end()) {
            core::Result<GltfAccessorView> const tex_coord_view = checkedAccessorView(
                model,
                tex_coord_attribute->second,
                TINYGLTF_TYPE_VEC2,
                TINYGLTF_COMPONENT_TYPE_FLOAT,
                "TEXCOORD_0"
            );
            if (!core::ok(tex_coord_view)) {
                return core::fail(tex_coord_view.error());
            }
            if (tex_coord_view->count != positions->count) {
                return core::fail(core::ErrorCode::ParseError, "GLB TEXCOORD_0 count does not match POSITION count.");
            }
            tex_coords = *tex_coord_view;
        }

        std::optional<GltfAccessorView> tangents;
        auto const                      tangent_attribute = findAttribute(primitive, "TANGENT");
        if (tangent_attribute != primitive.attributes.end()) {
            core::Result<GltfAccessorView> const tangent_view = checkedAccessorView(
                model,
                tangent_attribute->second,
                TINYGLTF_TYPE_VEC4,
                TINYGLTF_COMPONENT_TYPE_FLOAT,
                "TANGENT"
            );
            if (!core::ok(tangent_view)) {
                return core::fail(tangent_view.error());
            }
            if (tangent_view->count != positions->count) {
                return core::fail(core::ErrorCode::ParseError, "GLB TANGENT count does not match POSITION count.");
            }
            tangents = *tangent_view;
        }

        if (positions->count > static_cast<core::usize>(std::numeric_limits<core::u32>::max()) ||
            geometry.mesh_data.vertices.size() >
                static_cast<core::usize>(std::numeric_limits<core::u32>::max()) - positions->count) {
            return core::fail(core::ErrorCode::ParseError, "GLB static mesh has too many vertices for 32-bit indices.");
        }

        core::Result<core::usize> const material_slot_index = resolveGltfStaticMeshMaterialSlotIndex(
            primitive.material,
            model.materials.size(),
            geometry.material_slots,
            geometry.default_slot_index
        );
        if (!core::ok(material_slot_index)) {
            return core::fail(material_slot_index.error());
        }

        core::usize const vertex_offset         = geometry.mesh_data.vertices.size();
        core::usize const primitive_index_start = geometry.mesh_data.indices.size();
        bool const        has_normals           = normals.has_value();
        bool const        has_tangents          = tangents.has_value();

        for (core::usize vertex_index = 0; vertex_index < positions->count; ++vertex_index) {
            core::Result<math::Vec3> const source_position = readAccessorVec3(*positions, vertex_index);
            if (!core::ok(source_position)) {
                return core::fail(source_position.error());
            }
            math::Vec3 const position = transformPosition(*source_position, transform);

            math::Vec3 normal{};
            if (has_normals) {
                core::Result<math::Vec3> const source_normal = readAccessorVec3(*normals, vertex_index);
                if (!core::ok(source_normal)) {
                    return core::fail(source_normal.error());
                }
                normal = transformNormal(*source_normal, transform);
            }

            math::Vec2 tex_coord{};
            if (tex_coords.has_value()) {
                core::Result<math::Vec2> const source_tex_coord = readAccessorVec2(*tex_coords, vertex_index);
                if (!core::ok(source_tex_coord)) {
                    return core::fail(source_tex_coord.error());
                }
                tex_coord = *source_tex_coord;
            }

            delta::grfx::mesh::MeshVertex vertex{position, normal, tex_coord};
            if (has_tangents) {
                core::Result<math::Vec4> const source_tangent = readAccessorVec4(*tangents, vertex_index);
                if (!core::ok(source_tangent)) {
                    return core::fail(source_tangent.error());
                }
                vertex.tangent     = transformTangent(*source_tangent, normal, transform);
                vertex.has_tangent = true;
            }

            geometry.mesh_data.vertices.push_back(vertex);
            geometry.missing_normals.push_back(!has_normals);

            if (!geometry.has_bounds) {
                geometry.bounds     = asset::mesh::StaticMeshBounds{.minimum = position, .maximum = position};
                geometry.has_bounds = true;
            } else {
                includeInBounds(geometry.bounds, position);
            }
        }

        if (primitive.indices >= 0) {
            core::Result<GltfAccessorView> const indices = indexAccessorView(model, primitive.indices);
            if (!core::ok(indices)) {
                return core::fail(indices.error());
            }
            if (indices->count == 0U || indices->count % 3U != 0U) {
                return core::fail(core::ErrorCode::ParseError, "GLB index count must be a non-zero multiple of 3.");
            }

            for (core::usize index = 0; index < indices->count; ++index) {
                core::Result<core::u32> const local_index = readAccessorIndex(*indices, index);
                if (!core::ok(local_index)) {
                    return core::fail(local_index.error());
                }
                if (*local_index >= positions->count) {
                    return core::fail(core::ErrorCode::ParseError, "GLB index references a vertex outside POSITION.");
                }
                geometry.mesh_data.indices.push_back(static_cast<core::u32>(vertex_offset + *local_index));
            }
            appendPrimitive(geometry.primitives, primitive_index_start, indices->count, *material_slot_index);
            return {};
        }

        if (positions->count % 3U != 0U) {
            return core::fail(core::ErrorCode::ParseError, "GLB non-indexed triangle vertex count must be a multiple of 3.");
        }
        for (core::usize index = 0; index < positions->count; ++index) {
            geometry.mesh_data.indices.push_back(static_cast<core::u32>(vertex_offset + index));
        }
        appendPrimitive(geometry.primitives, primitive_index_start, positions->count, *material_slot_index);
        return {};
    }

    core::Status appendGltfStaticMeshMeshGeometry(
        tinygltf::Model const                        &model,
        int                                           mesh_index,
        asset::mesh::StaticMeshImportTransform const &transform,
        GltfStaticMeshGeometry                       &geometry
    ) {
        if (mesh_index < 0 || static_cast<core::usize>(mesh_index) >= model.meshes.size()) {
            return core::fail(core::ErrorCode::ParseError, "GLB scene node references an invalid mesh.");
        }

        tinygltf::Mesh const &source_mesh = model.meshes[static_cast<core::usize>(mesh_index)];
        for (tinygltf::Primitive const &primitive: source_mesh.primitives) {
            core::Status const status = appendGltfStaticMeshPrimitiveGeometry(model, primitive, transform, geometry);
            if (!core::ok(status)) {
                return status;
            }
        }
        return {};
    }

} // namespace delta::grfx::asset::gltf
