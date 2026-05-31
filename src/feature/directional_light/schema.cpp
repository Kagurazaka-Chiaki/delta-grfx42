#include "scene/schema.hpp"

#include "core/reflection.hpp"
#include "scene/component/registration.hpp"

#include <array>
#include <span>

#include "feature/directional_light/component.hpp"
#include "schema/action.hpp"
#include "schema/component.hpp"
#include "schema/definition/field_builder.hpp"
#include "schema/property.hpp"

namespace delta::grfx::feature {
    namespace {

        constexpr std::array<schema::ActionSchema, 0> kNoActions{};

        constexpr std::array<schema::PropertySchema, 3> kDirectionalLightProperties{
            schema::reflectedField<bool>("scene.directional_light.enabled", "enabled")
                .ui("Light", "Enabled", 0)
                .build(),
            schema::reflectedField<schema::Color3Value>("scene.directional_light.color", "color")
                .ui("Light", "Color", 1)
                .build(),
            schema::reflectedField<core::f32>("scene.directional_light.intensity", "intensity")
                .ui("Light", "Intensity", 2)
                .build(),
        };

    } // namespace

    scene::ComponentSchema directionalLightComponentSchema() noexcept {
        return scene::ComponentSchema{
            scene::SceneComponentKind::Extension,
            schema::ComponentSchema{
                                    "scene.directional_light",
                                    "Directional Light",
                                    core::typeInfo<scene::DirectionalLightComponent>(),
                                    std::span{kDirectionalLightProperties},
                                    std::span{kNoActions},
                                    },
            true,
            true,
        };
    }

    void registerDirectionalLightSceneFeature(scene::SceneComponentRegistryBuilder &registry) {
        registry.add(scene::sceneComponentDesc<scene::DirectionalLightComponent>(directionalLightComponentSchema()));
    }

} // namespace delta::grfx::feature
