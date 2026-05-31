#include "asset/builtin/provider.hpp"

#include "asset/builtin/catalog.hpp"

#include <string_view>
#include <utility>

namespace delta::grfx::asset::builtin {
    namespace {

        [[nodiscard]] bool matches(AssetUri const &uri, std::string_view canonical_uri) noexcept {
            return std::string_view{uri.canonical_uri} == canonical_uri;
        }

        [[nodiscard]] core::Error unknownBuiltinAssetError(AssetUri const &uri) {
            return core::Error{
                .code    = core::ErrorCode::FileNotFound,
                .message = "Unknown builtin asset URI: " + uri.canonical_uri,
            };
        }

        [[nodiscard]] std::string primitiveVertexShaderSource() {
            return R"(#version 450 core

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_tex_coord;

layout(location = 0) out vec2 tex_coord;

layout(row_major, std140, binding = 0) uniform ViewUniformBlock {
    mat4 view;
    mat4 projection;
    mat4 view_projection;
};

layout(row_major, std140, binding = 1) uniform PrimitiveUniformBlock {
    mat4 local_to_world;
    vec4 material_base_color;
    int material_has_base_color_texture;
    float material_metallic_factor;
    float material_roughness_factor;
};

void main() {
    tex_coord = in_tex_coord;
    gl_Position = view_projection * local_to_world * vec4(in_position, 1.0);
}
)";
        }

        [[nodiscard]] std::string primitiveFragmentShaderSource() {
            return R"(#version 450 core

layout(location = 0) in vec2 tex_coord;

layout(location = 0) out vec4 out_color;

layout(row_major, std140, binding = 1) uniform PrimitiveUniformBlock {
    mat4 local_to_world;
    vec4 material_base_color;
    int material_has_base_color_texture;
    float material_metallic_factor;
    float material_roughness_factor;
};

layout(binding = 0) uniform sampler2D base_color_texture;

void main() {
    vec4 texture_color = material_has_base_color_texture != 0
        ? texture(base_color_texture, tex_coord)
        : vec4(1.0, 1.0, 1.0, 1.0);
    out_color = material_base_color * texture_color;
}
)";
        }

    } // namespace

    bool BuiltinAssetProvider::owns(AssetUri const &uri) const noexcept {
        return uri.scheme == "builtin";
    }

    BuiltinTextAssetLoadResult BuiltinAssetProvider::loadTextAsset(AssetUri uri) const {
        if (!owns(uri)) {
            return core::fail(core::ErrorCode::InvalidArgument, "Asset URI is not a builtin asset.");
        }

        if (matches(uri, kPrimitiveVertexShaderUri)) {
            return BuiltinTextAsset{
                .uri  = std::move(uri),
                .text = primitiveVertexShaderSource(),
            };
        }

        if (matches(uri, kPrimitiveFragmentShaderUri)) {
            return BuiltinTextAsset{
                .uri  = std::move(uri),
                .text = primitiveFragmentShaderSource(),
            };
        }

        return core::fail(unknownBuiltinAssetError(uri));
    }

    BuiltinStaticMeshLoadResult BuiltinAssetProvider::loadStaticMeshAsset(AssetUri const &uri) const {
        if (!owns(uri)) {
            return core::fail(core::ErrorCode::InvalidArgument, "Asset URI is not a builtin asset.");
        }

        if (matches(uri, kCubeMeshUri)) {
            return mesh::makeBuiltinStaticMeshAsset(mesh::BuiltinStaticMeshAssetKind::Cube);
        }

        return core::fail(unknownBuiltinAssetError(uri));
    }

    BuiltinMaterialAssetResult BuiltinAssetProvider::loadMaterialAsset(AssetUri const &uri) const {
        if (!owns(uri)) {
            return core::fail(core::ErrorCode::InvalidArgument, "Asset URI is not a builtin asset.");
        }

        if (matches(uri, kDefaultMaterialUri)) {
            return material::makeBuiltinMaterialAsset(material::BuiltinMaterialAssetKind::Default);
        }

        return core::fail(unknownBuiltinAssetError(uri));
    }

} // namespace delta::grfx::asset::builtin
