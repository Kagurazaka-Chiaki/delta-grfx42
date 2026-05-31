#include "persist/scene/detail/asset_ref_json.hpp"

#include "core/result.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "coordinate/space.hpp"
#include "coordinate/texture.hpp"

namespace delta::grfx::persist::scene {
    namespace {

        [[nodiscard]] io::json::Value const *findField(io::json::Value const &object, std::string_view name) {
            if (!object.is_object()) {
                return nullptr;
            }
            auto const found = object.find(std::string{name});
            if (found == object.end()) {
                return nullptr;
            }
            return &*found;
        }

        [[nodiscard]] core::Status readRequiredString(
            io::json::Value const &object,
            std::string_view       name,
            std::string_view       context,
            std::string           &value
        ) {
            return io::json::JsonObjectView{object, std::string{context}}.requiredString(name, value);
        }

        [[nodiscard]] std::optional<coordinate::WorldSpaceId> parseWorldSpace(std::string_view text) {
            if (text == "default_world") {
                return coordinate::WorldSpaceId::DefaultWorld;
            }
            if (text == "obj_y_up_world") {
                return coordinate::WorldSpaceId::ObjYUpWorld;
            }
            if (text == "blender_world") {
                return coordinate::WorldSpaceId::BlenderWorld;
            }
            if (text == "unreal_world") {
                return coordinate::WorldSpaceId::UnrealWorld;
            }
            if (text == "unity_world") {
                return coordinate::WorldSpaceId::UnityWorld;
            }
            if (text == "godot_world") {
                return coordinate::WorldSpaceId::GodotWorld;
            }
            return std::nullopt;
        }

        [[nodiscard]] core::Status readAssetUri(
            io::json::Value const &value,
            std::string_view       context,
            std::string           &uri
        ) {
            if (value.is_string()) {
                uri = value.get<std::string>();
                return {};
            }
            if (!value.is_object()) {
                return core::fail(
                    core::ErrorCode::ParseError,
                    std::string{context} + " must be a URI string or object."
                );
            }
            return readRequiredString(value, "uri", context, uri);
        }

    } // namespace

    core::Status readMaterialRef(
        io::json::Value const             &value,
        std::string_view                   context,
        asset::material::MaterialAssetRef &out
    ) {
        std::string        uri;
        core::Status const status = readAssetUri(value, context, uri);
        if (!core::ok(status)) {
            return status;
        }
        out = asset::material::assetMaterialAssetRef(std::move(uri));
        return {};
    }

    core::Status readTextureRef(
        io::json::Value const           &value,
        std::string_view                 context,
        asset::texture::TextureAssetRef &out
    ) {
        std::string                uri;
        coordinate::TextureVOrigin origin = coordinate::TextureVOrigin::Top;
        core::Status               status = readAssetUri(value, context, uri);
        if (!core::ok(status)) {
            return status;
        }
        if (value.is_object()) {
            io::json::Value const *origin_json = findField(value, "v_origin");
            if (origin_json != nullptr && !origin_json->is_null()) {
                if (!origin_json->is_string()) {
                    return core::fail(core::ErrorCode::ParseError, std::string{context} + ".v_origin must be a string.");
                }
                std::optional<coordinate::TextureVOrigin> const parsed =
                    coordinate::parseTextureVOrigin(origin_json->get<std::string>());
                if (!parsed.has_value()) {
                    return core::fail(core::ErrorCode::ParseError, std::string{context} + ".v_origin is unsupported.");
                }
                origin = *parsed;
            }
        }
        out = asset::texture::assetTextureAssetRef(std::move(uri), origin);
        return {};
    }

    core::Status readStaticMeshRef(
        io::json::Value const           &value,
        std::string_view                 context,
        asset::mesh::StaticMeshAssetRef &out
    ) {
        std::string  uri;
        core::Status status = readAssetUri(value, context, uri);
        if (!core::ok(status)) {
            return status;
        }

        coordinate::WorldSpaceId source_space = coordinate::WorldSpaceId::DefaultWorld;
        coordinate::WorldSpaceId target_space = coordinate::WorldSpaceId::DefaultWorld;
        if (value.is_object()) {
            io::json::JsonObjectView view{value, std::string{context}};
            auto                     read_space = [&](std::string_view name, coordinate::WorldSpaceId &space) -> core::Status {
                io::json::Value const *field = findField(value, name);
                if (field == nullptr || field->is_null()) {
                    return {};
                }
                if (!field->is_string()) {
                    return core::fail(core::ErrorCode::ParseError, view.fieldPath(name) + " must be a string.");
                }
                std::optional<coordinate::WorldSpaceId> const parsed = parseWorldSpace(field->get<std::string>());
                if (!parsed.has_value()) {
                    return core::fail(core::ErrorCode::ParseError, view.fieldPath(name) + " is unsupported.");
                }
                space = *parsed;
                return {};
            };

            status = read_space("source_space", source_space);
            if (!core::ok(status)) {
                return status;
            }
            status = read_space("target_space", target_space);
            if (!core::ok(status)) {
                return status;
            }
        }

        out = asset::mesh::assetStaticMeshAssetRef(std::move(uri), source_space, target_space);
        return {};
    }

    io::json::Value assetUriJson(std::string const &canonical_uri) {
        return canonical_uri;
    }

    io::json::Value textureRefJson(asset::texture::TextureAssetRef const &texture) {
        io::json::Value result = io::json::Value::object();
        result["uri"]          = texture.canonical_uri;
        result["v_origin"]     = coordinate::textureVOriginName(texture.v_origin);
        return result;
    }

    io::json::Value staticMeshRefJson(asset::mesh::StaticMeshAssetRef const &mesh) {
        if (mesh.source_space == coordinate::WorldSpaceId::DefaultWorld &&
            mesh.target_space == coordinate::WorldSpaceId::DefaultWorld) {
            return assetUriJson(mesh.canonical_uri);
        }

        io::json::Value result = io::json::Value::object();
        result["uri"]          = mesh.canonical_uri;
        result["source_space"] = coordinate::worldSpaceName(mesh.source_space);
        result["target_space"] = coordinate::worldSpaceName(mesh.target_space);
        return result;
    }

} // namespace delta::grfx::persist::scene
