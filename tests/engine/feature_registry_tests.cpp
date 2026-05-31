#include "command/core/command.hpp"
#include "command/scene/component_command_binding.hpp"
#include "scene/component/registration.hpp"
#include "scene/schema.hpp"

#include <doctest/doctest.h>

#include <array>
#include <ostream>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include "feature/builtin.hpp"

namespace delta::grfx {
    namespace {
        [[nodiscard]] scene::SceneComponentRegistryEntry const *findSceneComponent(
            std::span<scene::SceneComponentRegistryEntry const> entries,
            std::string_view                                    schema_id
        ) {
            for (scene::SceneComponentRegistryEntry const &entry: entries) {
                if (entry.schema.contract.id == schema_id) {
                    return &entry;
                }
            }
            return nullptr;
        }

        [[nodiscard]] command::SceneComponentCommandBindingDesc const *findCommandBinding(
            std::span<command::SceneComponentCommandBindingDesc const> bindings,
            std::string_view                                           schema_id
        ) {
            for (command::SceneComponentCommandBindingDesc const &binding: bindings) {
                if (binding.component_id == schema_id) {
                    return &binding;
                }
            }
            return nullptr;
        }

        TEST_CASE("engine builtin features register scene and command bindings in matching order") {
            scene::SceneComponentRegistryBuilder                 scene_registry;
            command::SceneComponentCommandBindingRegistryBuilder command_registry;
            persist::scene::SceneComponentCodecRegistry          scene_persist_registry;
            feature::FeatureRegistrationTargets                  targets{
                .scene         = scene_registry,
                .command       = command_registry,
                .scene_persist = scene_persist_registry,
            };

            CHECK(core::ok(feature::registerBuiltinFeatures(targets)));

            scene::SceneComponentRegistry const                       scene_component_registry = std::move(scene_registry).build();
            std::span<scene::SceneComponentRegistryEntry const> const scene_entries =
                scene_component_registry.entries();
            std::vector<command::SceneComponentCommandBindingDesc> const component_command_bindings =
                std::move(command_registry).takeBindings();

            CHECK(scene_entries.size() == 9U);
            CHECK(component_command_bindings.size() == 9U);
            CHECK(scene_persist_registry.codecs().size() == 8U);
            if (scene_entries.size() != 9U || component_command_bindings.size() != 9U ||
                scene_persist_registry.codecs().size() != 8U) {
                return;
            }

            for (std::size_t index = 0; index < scene_entries.size(); ++index) {
                CHECK(component_command_bindings[index].component_kind == scene_entries[index].schema.kind);
            }

            scene::SceneComponentRegistryEntry const        *skybox_scene   = findSceneComponent(scene_entries, "scene.skybox");
            command::SceneComponentCommandBindingDesc const *skybox_binding = findCommandBinding(component_command_bindings, "scene.skybox");
            CHECK(skybox_scene != nullptr);
            CHECK(skybox_binding != nullptr);
            if (skybox_scene != nullptr && skybox_binding != nullptr) {
                CHECK(skybox_scene->schema.kind == scene::SceneComponentKind::Extension);
                CHECK(skybox_binding->change_flags == command::CommandChangeFlags::Skybox);
                CHECK(skybox_binding->set_component.default_label == "Edit Skybox");
            }

            scene::SceneComponentRegistryEntry const        *static_mesh_scene   = findSceneComponent(scene_entries, "scene.static_mesh");
            command::SceneComponentCommandBindingDesc const *static_mesh_binding = findCommandBinding(component_command_bindings, "scene.static_mesh");
            CHECK(static_mesh_scene != nullptr);
            CHECK(static_mesh_binding != nullptr);
            if (static_mesh_scene != nullptr && static_mesh_binding != nullptr) {
                CHECK(static_mesh_scene->schema.kind == scene::SceneComponentKind::Extension);
                CHECK(static_mesh_binding->change_flags == command::CommandChangeFlags::StaticMesh);
                CHECK(static_mesh_binding->set_component.default_label == "Edit Static Mesh");
            }

            CHECK(scene_persist_registry.find("scene.transform") != nullptr);
            CHECK(scene_persist_registry.find("scene.static_mesh") != nullptr);
            CHECK(scene_persist_registry.find("scene.model") != nullptr);
            CHECK(scene_persist_registry.find("scene.camera") != nullptr);
            CHECK(scene_persist_registry.find("scene.directional_light") != nullptr);
            CHECK(scene_persist_registry.find("scene.point_light") != nullptr);
            CHECK(scene_persist_registry.find("scene.skybox") != nullptr);
            CHECK(scene_persist_registry.find("scene.hierarchy") != nullptr);
        }

        TEST_CASE("builtin feature catalog owns builtin scene and command registries") {
            feature::BuiltinFeatureCatalog catalog;
            CHECK(core::ok(catalog.registrationStatus()));

            std::span<scene::SceneComponentRegistryEntry const> const scene_entries =
                catalog.sceneComponentRegistry().entries();
            std::span<command::SceneComponentCommandBindingDesc const> const component_command_bindings =
                catalog.componentCommandBindings();
            persist::scene::SceneComponentCodecRegistry const &scene_component_codecs = catalog.sceneComponentCodecs();

            CHECK(scene_entries.size() == 9U);
            CHECK(component_command_bindings.size() == 9U);
            CHECK(scene_component_codecs.codecs().size() == 8U);
            if (scene_entries.size() != 9U || component_command_bindings.size() != 9U ||
                scene_component_codecs.codecs().size() != 8U) {
                return;
            }

            for (std::size_t index = 0; index < scene_entries.size(); ++index) {
                CHECK(scene_entries[index].schema.kind == component_command_bindings[index].component_kind);
            }

            CHECK(findSceneComponent(scene_entries, "scene.skybox") != nullptr);
            CHECK(findCommandBinding(component_command_bindings, "scene.skybox") != nullptr);
            CHECK(findSceneComponent(scene_entries, "scene.static_mesh") != nullptr);
            CHECK(findCommandBinding(component_command_bindings, "scene.static_mesh") != nullptr);
            CHECK(findSceneComponent(scene_entries, "scene.model") != nullptr);
            CHECK(findCommandBinding(component_command_bindings, "scene.model") != nullptr);
            CHECK(scene_component_codecs.find("scene.skybox") != nullptr);
            CHECK(scene_component_codecs.find("scene.static_mesh") != nullptr);
            CHECK(scene_component_codecs.find("scene.model") != nullptr);
        }

        TEST_CASE("builtin feature catalog returns stable registry spans") {
            feature::BuiltinFeatureCatalog const &first_catalog  = feature::builtinFeatureCatalog();
            feature::BuiltinFeatureCatalog const &second_catalog = feature::builtinFeatureCatalog();

            CHECK(&first_catalog == &second_catalog);
            CHECK(core::ok(first_catalog.registrationStatus()));
            CHECK(
                first_catalog.sceneComponentRegistry().entries().data() ==
                second_catalog.sceneComponentRegistry().entries().data()
            );
            CHECK(first_catalog.componentCommandBindings().data() == second_catalog.componentCommandBindings().data());
            CHECK(first_catalog.sceneComponentCodecs().codecs().data() == second_catalog.sceneComponentCodecs().codecs().data());
        }

        TEST_CASE("builtin feature catalog exposes scene and command tables explicitly") {
            feature::BuiltinFeatureCatalog const &catalog = feature::builtinFeatureCatalog();
            CHECK(core::ok(catalog.registrationStatus()));
            std::span<scene::SceneComponentRegistryEntry const> const scene_entries =
                catalog.sceneComponentRegistry().entries();
            std::span<command::SceneComponentCommandBindingDesc const> const component_command_bindings =
                catalog.componentCommandBindings();
            persist::scene::SceneComponentCodecRegistry const &scene_component_codecs = catalog.sceneComponentCodecs();

            CHECK(scene_entries.size() == 9U);
            CHECK(component_command_bindings.size() == 9U);
            CHECK(scene_component_codecs.codecs().size() == 8U);
            if (scene_entries.size() != 9U || component_command_bindings.size() != 9U ||
                scene_component_codecs.codecs().size() != 8U) {
                return;
            }

            for (std::size_t index = 0; index < scene_entries.size(); ++index) {
                CHECK(scene_entries[index].schema.kind == component_command_bindings[index].component_kind);
            }
            CHECK(findSceneComponent(scene_entries, "scene.skybox") != nullptr);
            CHECK(findCommandBinding(component_command_bindings, "scene.skybox") != nullptr);
            CHECK(findSceneComponent(scene_entries, "scene.static_mesh") != nullptr);
            CHECK(findCommandBinding(component_command_bindings, "scene.static_mesh") != nullptr);
            CHECK(findSceneComponent(scene_entries, "scene.model") != nullptr);
            CHECK(findCommandBinding(component_command_bindings, "scene.model") != nullptr);
            CHECK(scene_component_codecs.find("scene.skybox") != nullptr);
            CHECK(scene_component_codecs.find("scene.static_mesh") != nullptr);
            CHECK(scene_component_codecs.find("scene.model") != nullptr);
        }

    } // namespace
} // namespace delta::grfx
