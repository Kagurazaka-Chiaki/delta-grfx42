#ifndef DELTA_GRFX_FEATURE_STATIC_MESH_PRESET_HPP
#define DELTA_GRFX_FEATURE_STATIC_MESH_PRESET_HPP

#include "asset/material/material_asset.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity_preset.hpp"

#include <cstddef>
#include <string>
#include <utility>

#include "coordinate/space.hpp"
#include "feature/static_mesh/component.hpp"

namespace delta::grfx::scene {

    class StaticMeshPresetBuilder {
      public:
        explicit StaticMeshPresetBuilder(std::string name)
            : builder_(scene::entityPreset(std::move(name))) {
        }

        StaticMeshPresetBuilder &transform(scene::TransformComponent transform) {
            builder_.transform(std::move(transform));
            return *this;
        }

        StaticMeshPresetBuilder &staticMesh(
            std::string              canonical_uri,
            coordinate::WorldSpaceId source_space = coordinate::WorldSpaceId::DefaultWorld,
            coordinate::WorldSpaceId target_space = coordinate::WorldSpaceId::DefaultWorld
        ) {
            component_.mesh = asset::mesh::assetStaticMeshAssetRef(
                std::move(canonical_uri),
                source_space,
                target_space
            );
            return *this;
        }

        StaticMeshPresetBuilder &staticMesh(asset::mesh::StaticMeshAssetRef source) {
            component_.mesh = std::move(source);
            return *this;
        }

        StaticMeshPresetBuilder &material(std::string canonical_uri) {
            component_.material = asset::material::assetMaterialAssetRef(std::move(canonical_uri));
            return *this;
        }

        StaticMeshPresetBuilder &material(asset::material::MaterialAssetRef material) {
            component_.material = std::move(material);
            return *this;
        }

        StaticMeshPresetBuilder &materialOverride(std::size_t slot_index, asset::material::MaterialAssetRef material) {
            component_.material_overrides.push_back(StaticMeshMaterialOverride{
                .slot_index = slot_index,
                .material   = std::move(material),
            });
            return *this;
        }

        template<typename ComponentT>
        StaticMeshPresetBuilder &with(ComponentT component) {
            builder_.with(std::move(component));
            return *this;
        }

        [[nodiscard]] scene::EntityPreset build() {
            builder_.with(std::move(component_));
            return builder_.build();
        }

      private:
        scene::EntityPresetBuilder builder_;
        StaticMeshComponent        component_;
    };

    [[nodiscard]] inline StaticMeshPresetBuilder staticMeshPreset(std::string name) {
        return StaticMeshPresetBuilder{std::move(name)};
    }

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_FEATURE_STATIC_MESH_PRESET_HPP
