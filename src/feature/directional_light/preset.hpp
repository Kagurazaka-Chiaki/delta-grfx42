#ifndef DELTA_GRFX_FEATURE_DIRECTIONAL_LIGHT_PRESET_HPP
#define DELTA_GRFX_FEATURE_DIRECTIONAL_LIGHT_PRESET_HPP

#include "math/vector.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity_preset.hpp"

#include <string>
#include <utility>

#include "feature/directional_light/component.hpp"

namespace delta::grfx::scene {

    class DirectionalLightPresetBuilder {
      public:
        explicit DirectionalLightPresetBuilder(std::string name)
            : builder_(scene::entityPreset(std::move(name))) {
        }

        DirectionalLightPresetBuilder &transform(scene::TransformComponent transform) {
            builder_.transform(std::move(transform));
            return *this;
        }

        DirectionalLightPresetBuilder &enabled(bool enabled) {
            component_.enabled = enabled;
            return *this;
        }

        DirectionalLightPresetBuilder &color(math::Vec3 color) {
            component_.color = color;
            return *this;
        }

        DirectionalLightPresetBuilder &intensity(float intensity) {
            component_.intensity = intensity;
            return *this;
        }

        template<typename ComponentT>
        DirectionalLightPresetBuilder &with(ComponentT component) {
            builder_.with(std::move(component));
            return *this;
        }

        [[nodiscard]] scene::EntityPreset build() {
            builder_.with(std::move(component_));
            return builder_.build();
        }

      private:
        scene::EntityPresetBuilder builder_;
        DirectionalLightComponent  component_;
    };

    [[nodiscard]] inline DirectionalLightPresetBuilder directionalLightPreset(std::string name) {
        return DirectionalLightPresetBuilder{std::move(name)};
    }

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_FEATURE_DIRECTIONAL_LIGHT_PRESET_HPP
