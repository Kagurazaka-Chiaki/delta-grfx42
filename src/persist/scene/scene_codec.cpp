#include "persist/scene/scene_codec.hpp"

#include "core/result.hpp"
#include "scene/world_settings.hpp"

#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "coordinate/space.hpp"
#include "io/json.hpp"
#include "persist/scene/detail/entity_guid_json.hpp"

namespace delta::grfx::persist::scene {
    namespace {

        namespace json_io = delta::grfx::io::json;
        using Json        = json_io::Value;

        constexpr std::string_view kSceneFormat  = "delta-grfx.scene";
        constexpr int              kSceneVersion = 1;

        [[nodiscard]] Json const *findField(Json const &object, std::string_view name) {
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
            Json const      &object,
            std::string_view name,
            std::string_view context,
            std::string     &value
        ) {
            return json_io::JsonObjectView{object, std::string{context}}.requiredString(name, value);
        }

        [[nodiscard]] core::Status readOptionalString(
            Json const      &object,
            std::string_view name,
            std::string_view context,
            std::string     &value
        ) {
            return json_io::JsonObjectView{object, std::string{context}}.optionalString(name, value);
        }

        [[nodiscard]] core::Status validateAsset(Json const &asset) {
            std::string  format;
            core::Status status = readRequiredString(asset, "format", "scene", format);
            if (!core::ok(status)) {
                return status;
            }
            if (format != kSceneFormat) {
                return core::fail(core::ErrorCode::UnsupportedFormat, "Unsupported scene format: " + format);
            }

            Json const *version = findField(asset, "version");
            if (version == nullptr) {
                return core::fail(core::ErrorCode::ParseError, "scene.version is required.");
            }
            int                parsed_version = 0;
            core::Status const version_status = json_io::readInt(*version, "scene.version", parsed_version);
            if (!core::ok(version_status)) {
                return version_status;
            }
            if (parsed_version != kSceneVersion) {
                return core::fail(core::ErrorCode::UnsupportedFormat, "Unsupported scene version.");
            }
            return {};
        }

        [[nodiscard]] core::Result<grfx::scene::WorldSettings> parseSettings(Json const &asset) {
            Json const *settings_json = findField(asset, "settings");
            if (settings_json == nullptr || settings_json->is_null()) {
                return grfx::scene::WorldSettings{};
            }
            if (!settings_json->is_object()) {
                return core::fail(core::ErrorCode::ParseError, "scene.settings must be an object.");
            }

            std::string        world_name = coordinate::worldSpaceName(coordinate::WorldSpaceId::DefaultWorld);
            core::Status const status =
                json_io::JsonObjectView{*settings_json, "scene.settings"}.optionalString("world", world_name);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }

            std::optional<coordinate::WorldSpaceId> const world = coordinate::parseWorldSpaceId(world_name);
            if (!world.has_value()) {
                return core::fail(core::ErrorCode::UnsupportedFormat, "scene.settings.world is unsupported: " + world_name);
            }
            return grfx::scene::worldSettingsForSpace(*world);
        }

        [[nodiscard]] core::Result<std::vector<SceneEntityAsset>> parseEntities(Json const &asset) {
            Json const *entities_json = findField(asset, "entities");
            if (entities_json == nullptr || !entities_json->is_array()) {
                return core::fail(core::ErrorCode::ParseError, "Scene JSON entities must be an array.");
            }

            std::vector<SceneEntityAsset>                                            entities;
            std::unordered_map<grfx::scene::EntityGuid, std::size_t, EntityGuidHash> guid_to_index;
            entities.reserve(entities_json->size());

            for (std::size_t index = 0; index < entities_json->size(); ++index) {
                Json const &entity_json = (*entities_json)[index];
                if (!entity_json.is_object()) {
                    return core::fail(core::ErrorCode::ParseError, "Scene entity must be an object.");
                }

                SceneEntityAsset entity;
                core::Status     status;
                if (Json const *guid_json = findField(entity_json, "guid"); guid_json != nullptr) {
                    status = readEntityGuid(*guid_json, "entity.guid", entity.guid);
                } else {
                    return core::fail(core::ErrorCode::ParseError, "Scene entity is missing guid.");
                }
                if (!core::ok(status)) {
                    return core::fail(status.error());
                }
                if (guid_to_index.contains(entity.guid)) {
                    return core::fail(core::ErrorCode::ParseError, "Scene entity guid is duplicated.");
                }

                status = readOptionalString(entity_json, "name", "entity", entity.name);
                if (!core::ok(status)) {
                    return core::fail(status.error());
                }
                status = readOptionalString(entity_json, "stable_path", "entity", entity.stable_path);
                if (!core::ok(status)) {
                    return core::fail(status.error());
                }

                Json const *components_json = findField(entity_json, "components");
                if (components_json != nullptr && !components_json->is_null()) {
                    if (!components_json->is_object()) {
                        return core::fail(core::ErrorCode::ParseError, "entity.components must be an object.");
                    }
                    for (auto const &item: components_json->items()) {
                        entity.components.push_back(SceneComponentAsset{
                            .component_id = item.key(),
                            .data         = item.value(),
                        });
                    }
                }

                guid_to_index[entity.guid] = entities.size();
                entities.push_back(std::move(entity));
            }

            return entities;
        }

        [[nodiscard]] Json settingsJson(grfx::scene::WorldSettings const &settings) {
            Json result     = Json::object();
            result["world"] = coordinate::worldSpaceName(settings.world);
            return result;
        }

        [[nodiscard]] core::Result<Json> entityAssetJson(SceneEntityAsset const &entity) {
            if (!entity.guid.isValid()) {
                return core::fail(core::ErrorCode::InvalidArgument, "Scene entity guid is invalid.");
            }

            Json result    = Json::object();
            result["guid"] = grfx::scene::entityGuidString(entity.guid);
            if (!entity.name.empty()) {
                result["name"] = entity.name;
            }
            if (!entity.stable_path.empty()) {
                result["stable_path"] = entity.stable_path;
            }

            Json components = Json::object();
            for (SceneComponentAsset const &component: entity.components) {
                if (component.component_id.empty()) {
                    return core::fail(core::ErrorCode::InvalidArgument, "Scene component id is empty.");
                }
                components[component.component_id] = component.data;
            }
            if (!components.empty()) {
                result["components"] = std::move(components);
            }
            return result;
        }

        [[nodiscard]] core::Result<Json> entityAssetsJson(std::vector<SceneEntityAsset> const &entities) {
            Json                                                              result = Json::array();
            std::unordered_map<grfx::scene::EntityGuid, bool, EntityGuidHash> seen_guids;
            for (SceneEntityAsset const &entity: entities) {
                if (seen_guids.contains(entity.guid)) {
                    return core::fail(core::ErrorCode::InvalidArgument, "Scene entity guid is duplicated.");
                }
                seen_guids[entity.guid] = true;

                core::Result<Json> const serialized = entityAssetJson(entity);
                if (!core::ok(serialized)) {
                    return core::fail(serialized.error());
                }
                result.push_back(*serialized);
            }
            return result;
        }

    } // namespace

    core::Result<SceneAsset> sceneAssetFromJson(io::json::Value const &value) {
        core::Status status = validateAsset(value);
        if (!core::ok(status)) {
            return core::fail(status.error());
        }

        core::Result<grfx::scene::WorldSettings> const settings = parseSettings(value);
        if (!core::ok(settings)) {
            return core::fail(settings.error());
        }

        core::Result<std::vector<SceneEntityAsset>> const entities = parseEntities(value);
        if (!core::ok(entities)) {
            return core::fail(entities.error());
        }

        return SceneAsset{.settings = *settings, .entities = *entities};
    }

    core::Result<io::json::Value> sceneAssetToJson(SceneAsset const &asset) {
        json_io::JsonWriter writer = json_io::JsonWriter::object();
        writer.setString("format", kSceneFormat);
        writer.setInt("version", kSceneVersion);
        writer.set("settings", settingsJson(asset.settings));

        core::Result<Json> const entities = entityAssetsJson(asset.entities);
        if (!core::ok(entities)) {
            return core::fail(entities.error());
        }
        writer.set("entities", *entities);
        return writer.value();
    }

} // namespace delta::grfx::persist::scene
