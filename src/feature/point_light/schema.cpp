#include "scene/schema.hpp"

#include "core/reflection.hpp"
#include "scene/component/registration.hpp"

#include <array>
#include <span>

#include "feature/point_light/component.hpp"
#include "schema/action.hpp"
#include "schema/component.hpp"
#include "schema/definition/field_builder.hpp"
#include "schema/property.hpp"

namespace delta::grfx::feature {
    namespace {

        constexpr std::array<schema::PropertySchema, 4> kPointLightProperties{
            schema::reflectedField<bool>("scene.point_light.enabled", "enabled")
                .ui("Point Light", "Enabled", 0)
                .build(),
            schema::reflectedField<schema::Color3Value>("scene.point_light.color", "color")
                .ui("Point Light", "Color", 10)
                .build(),
            schema::reflectedField<core::f32>("scene.point_light.intensity", "intensity")
                .ui("Point Light", "Intensity", 20)
                .build(),
            schema::reflectedField<core::f32>("scene.point_light.range", "range")
                .ui("Point Light", "Range", 30)
                .build(),
        };

        constexpr std::array<schema::ActionSchema, 0> kNoActions{};

        scene::ComponentSchema pointLightComponentSchema() noexcept {
            return scene::ComponentSchema{
                scene::SceneComponentKind::Extension,
                schema::ComponentSchema{
                                        "scene.point_light",
                                        "Point Light",
                                        core::typeInfo<scene::PointLightComponent>(),
                                        std::span{kPointLightProperties},
                                        std::span{kNoActions},
                                        },
                true,
                true,
            };
        }

    } // namespace

    void registerPointLightSceneFeature(scene::SceneComponentRegistryBuilder &registry) {
        registry.add(scene::sceneComponentDesc<scene::PointLightComponent>(pointLightComponentSchema()));
    }

} // namespace delta::grfx::feature
