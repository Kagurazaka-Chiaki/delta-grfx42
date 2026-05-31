#ifndef DELTA_GRFX_FEATURE_DIRECTIONAL_LIGHT_COMPONENT_HPP
#define DELTA_GRFX_FEATURE_DIRECTIONAL_LIGHT_COMPONENT_HPP

#include "core/reflection.hpp"
#include "math/vector.hpp"

namespace delta::grfx::scene {

    // DirectionalLightComponent 只保存场景中的方向光语义；方向由实体 TransformComponent 推导。
    struct DirectionalLightComponent {
        bool       enabled   = true;
        math::Vec3 color     = {1.0F, 1.0F, 1.0F};
        float      intensity = 1.0F;

        [[nodiscard]] bool operator==(DirectionalLightComponent const &) const noexcept = default;
    };

} // namespace delta::grfx::scene

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::scene::DirectionalLightComponent> {
    static constexpr std::string_view kName   = "delta.grfx.scene.DirectionalLightComponent";
    static inline auto const          kFields = fieldList(
        memberField<&delta::grfx::scene::DirectionalLightComponent::enabled>("enabled"),
        memberField<&delta::grfx::scene::DirectionalLightComponent::color>("color"),
        memberField<&delta::grfx::scene::DirectionalLightComponent::intensity>("intensity")
    );
};

#endif // DELTA_GRFX_FEATURE_DIRECTIONAL_LIGHT_COMPONENT_HPP
