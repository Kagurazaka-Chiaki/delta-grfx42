#include "command/scene/component_command_binding.hpp"

namespace delta::grfx::command {
    PropertyChangeDesc sceneComponentCommandChangeDesc(
        scene::SceneComponentRegistry const              &scene_registry,
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentKind                         kind,
        std::string_view                                  label
    ) {
        scene::SceneComponentRegistryEntry const *entry = scene_registry.find(kind);
        return PropertyChangeDesc{
            .path         = {.value = entry == nullptr ? std::string{} : std::string{entry->schema.contract.id}},
            .label        = {.value = std::string{label}},
            .change_flags = sceneComponentCommandChangeFlags(bindings, kind),
        };
    }

    PropertyChangeDesc sceneComponentCommandDefaultChangeDesc(
        scene::SceneComponentRegistry const              &scene_registry,
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentKind                         kind
    ) {
        SceneComponentCommandBindingDesc const *binding = sceneComponentCommandBinding(bindings, kind);
        std::string_view const                  label =
            binding == nullptr ? std::string_view{} : binding->set_component.default_label;
        return sceneComponentCommandChangeDesc(scene_registry, bindings, kind, label);
    }

    PropertyChangeDesc sceneComponentCommandChangeDescForSchemaId(
        scene::SceneComponentRegistry const              &scene_registry,
        std::span<SceneComponentCommandBindingDesc const> bindings,
        std::string_view                                  component_id,
        std::string_view                                  label
    ) {
        return PropertyChangeDesc{
            .path         = {.value = std::string{component_id}},
            .label        = {.value = std::string{label}},
            .change_flags = sceneComponentCommandChangeFlagsForSchemaId(bindings, scene_registry, component_id),
        };
    }

    SceneComponentCommandBindingDesc const *sceneComponentCommandBinding(
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentKind                         kind
    ) noexcept {
        for (SceneComponentCommandBindingDesc const &binding: bindings) {
            if (binding.component_kind == kind) {
                return &binding;
            }
        }
        return nullptr;
    }

    SceneComponentCommandBindingDesc const *sceneComponentCommandBindingForSchemaId(
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentRegistry const              &scene_registry,
        std::string_view                                  component_id
    ) noexcept {
        for (SceneComponentCommandBindingDesc const &binding: bindings) {
            if (binding.component_id == component_id) {
                return &binding;
            }
        }

        scene::SceneComponentRegistryEntry const *entry = scene_registry.findBySchemaId(component_id);
        if (entry == nullptr) {
            return nullptr;
        }
        return sceneComponentCommandBinding(bindings, entry->schema.kind);
    }

    CommandChangeFlags sceneComponentCommandChangeFlags(
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentKind                         kind
    ) noexcept {
        SceneComponentCommandBindingDesc const *binding = sceneComponentCommandBinding(bindings, kind);
        return binding == nullptr ? CommandChangeFlags::None : binding->change_flags;
    }

    CommandChangeFlags sceneComponentCommandChangeFlagsForSchemaId(
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentRegistry const              &scene_registry,
        std::string_view                                  component_id
    ) noexcept {
        SceneComponentCommandBindingDesc const *binding =
            sceneComponentCommandBindingForSchemaId(bindings, scene_registry, component_id);
        return binding == nullptr ? CommandChangeFlags::None : binding->change_flags;
    }

    std::unique_ptr<Command> makeErasedSetSceneComponentCommand(
        scene::SceneComponentRegistry const              &scene_registry,
        std::span<SceneComponentCommandBindingDesc const> bindings,
        scene::SceneComponentKind                         kind,
        scene::EntityId                                   entity,
        void const                                       *before_value,
        void const                                       *after_value,
        PropertyChangeDesc const                         *desc
    ) {
        SceneComponentCommandBindingDesc const *binding = sceneComponentCommandBinding(bindings, kind);
        if (binding == nullptr || binding->set_component.create == nullptr) {
            return nullptr;
        }

        PropertyChangeDesc        command_desc{};
        PropertyChangeDesc const *command_desc_ptr = desc;
        if (command_desc_ptr == nullptr) {
            command_desc     = !binding->component_id.empty()
                                 ? sceneComponentCommandChangeDescForSchemaId(
                                       scene_registry,
                                       bindings,
                                       binding->component_id,
                                       binding->set_component.default_label
                                   )
                                 : sceneComponentCommandChangeDesc(
                                       scene_registry,
                                       bindings,
                                       kind,
                                       binding->set_component.default_label
                                   );
            command_desc_ptr = &command_desc;
        }

        return binding->set_component.create(
            entity,
            kind,
            binding->component_id,
            scene_registry,
            before_value,
            after_value,
            command_desc_ptr
        );
    }

    std::unique_ptr<Command> makeErasedSetSceneComponentCommandForSchemaId(
        scene::SceneComponentRegistry const              &scene_registry,
        std::span<SceneComponentCommandBindingDesc const> bindings,
        std::string_view                                  component_id,
        scene::EntityId                                   entity,
        void const                                       *before_value,
        void const                                       *after_value,
        PropertyChangeDesc const                         *desc
    ) {
        SceneComponentCommandBindingDesc const *binding =
            sceneComponentCommandBindingForSchemaId(bindings, scene_registry, component_id);
        if (binding == nullptr || binding->set_component.create == nullptr) {
            return nullptr;
        }

        PropertyChangeDesc command_desc =
            desc == nullptr
                ? sceneComponentCommandChangeDescForSchemaId(
                      scene_registry,
                      bindings,
                      component_id,
                      binding->set_component.default_label
                  )
                : *desc;
        return binding->set_component.create(
            entity,
            binding->component_kind,
            component_id,
            scene_registry,
            before_value,
            after_value,
            &command_desc
        );
    }

} // namespace delta::grfx::command
