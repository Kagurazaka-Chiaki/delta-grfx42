#ifndef DELTA_GRFX_TESTS_ENGINE_COMMAND_PROPERTY_COMMAND_TEST_HELPERS_HPP
#define DELTA_GRFX_TESTS_ENGINE_COMMAND_PROPERTY_COMMAND_TEST_HELPERS_HPP

#include "command/core/command.hpp"
#include "command/property/property.hpp"
#include "command/scene/component_command_binding.hpp"
#include "scene/entity.hpp"
#include "scene/schema.hpp"

#include <memory>
#include <span>
#include <string_view>

#include "feature/builtin.hpp"

namespace delta::grfx::command::test {

    [[nodiscard]] inline scene::SceneComponentRegistry const &sceneRegistry() noexcept {
        return feature::builtinFeatureCatalog().sceneComponentRegistry();
    }

    [[nodiscard]] inline std::span<SceneComponentCommandBindingDesc const> componentCommandBindings() noexcept {
        return feature::builtinFeatureCatalog().componentCommandBindings();
    }

    template<typename ComponentT>
    [[nodiscard]] std::unique_ptr<Command> makeErasedSetComponentCommandForTest(
        scene::SceneComponentKind kind,
        scene::EntityId           entity,
        ComponentT const         &before_value,
        ComponentT const         &after_value,
        PropertyChangeDesc const *desc = nullptr
    ) {
        return makeErasedSetSceneComponentCommand(
            sceneRegistry(),
            componentCommandBindings(),
            kind,
            entity,
            &before_value,
            &after_value,
            desc
        );
    }

    template<typename ComponentT>
    [[nodiscard]] std::unique_ptr<Command> makeErasedSetComponentCommandForSchemaTest(
        std::string_view          component_id,
        scene::EntityId           entity,
        ComponentT const         &before_value,
        ComponentT const         &after_value,
        PropertyChangeDesc const *desc = nullptr
    ) {
        return makeErasedSetSceneComponentCommandForSchemaId(
            sceneRegistry(),
            componentCommandBindings(),
            component_id,
            entity,
            &before_value,
            &after_value,
            desc
        );
    }

} // namespace delta::grfx::command::test

#endif // DELTA_GRFX_TESTS_ENGINE_COMMAND_PROPERTY_COMMAND_TEST_HELPERS_HPP
