#ifndef DELTA_GRFX_FEATURE_POINT_LIGHT_PRESET_HPP
#define DELTA_GRFX_FEATURE_POINT_LIGHT_PRESET_HPP

#include "core/types.hpp"
#include "math/vector.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity_preset.hpp"

#include <string>
#include <utility>

#include "feature/point_light/component.hpp"

namespace delta::grfx::scene {

    class PointLightPresetBuilder {
      public:
        explicit PointLightPresetBuilder(std::string name)
            : builder_(scene::entityPreset(std::move(name))) {
        }

        PointLightPresetBuilder &transform(scene::TransformComponent transform) {
            transform_ = std::move(transform);
            builder_.transform(transform_);
            return *this;
        }

        PointLightPresetBuilder &position(math::Vec3 position) {
            transform_.translation = position;
            builder_.transform(transform_);
            return *this;
        }

        PointLightPresetBuilder &enabled(bool enabled) {
            component_.enabled = enabled;
            return *this;
        }

        PointLightPresetBuilder &color(math::Vec3 color) {
            component_.color = color;
            return *this;
        }

        PointLightPresetBuilder &intensity(core::f32 intensity) {
            component_.intensity = intensity;
            return *this;
        }

        PointLightPresetBuilder &range(core::f32 range) {
            component_.range = range;
            return *this;
        }

        template<typename ComponentT>
        PointLightPresetBuilder &with(ComponentT component) {
            builder_.with(std::move(component));
            return *this;
        }

        [[nodiscard]] scene::EntityPreset build() {
            builder_.with(std::move(component_));
            return builder_.build();
        }

      private:
        scene::EntityPresetBuilder builder_;
        TransformComponent         transform_;
        PointLightComponent        component_;
    };

    [[nodiscard]] inline PointLightPresetBuilder pointLightPreset(std::string name) {
        return PointLightPresetBuilder{std::move(name)};
    }

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_FEATURE_POINT_LIGHT_PRESET_HPP
