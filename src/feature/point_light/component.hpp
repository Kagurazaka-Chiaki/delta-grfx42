#ifndef DELTA_GRFX_FEATURE_POINT_LIGHT_COMPONENT_HPP
#define DELTA_GRFX_FEATURE_POINT_LIGHT_COMPONENT_HPP

#include "core/reflection.hpp"
#include "core/types.hpp"
#include "math/reflection.hpp" // IWYU pragma: keep
#include "math/vector.hpp"

#include <string_view>

namespace delta::grfx::scene {

    // PointLightComponent 只保存场景中的点光源语义；光照计算和 GPU 资源属于 render/RHI。
    struct PointLightComponent {
        bool       enabled   = true;
        math::Vec3 color     = {1.0F, 1.0F, 1.0F};
        core::f32  intensity = 1.0F;
        core::f32  range     = 10.0F;

        [[nodiscard]] bool operator==(PointLightComponent const &) const noexcept = default;
    };

} // namespace delta::grfx::scene

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::scene::PointLightComponent> {
    static constexpr std::string_view kName = "delta.grfx.scene.PointLightComponent";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::scene::PointLightComponent::enabled>("enabled"),
        memberField<&delta::grfx::scene::PointLightComponent::color>("color"),
        memberField<&delta::grfx::scene::PointLightComponent::intensity>("intensity"),
        memberField<&delta::grfx::scene::PointLightComponent::range>("range")
    );
};

#endif // DELTA_GRFX_FEATURE_POINT_LIGHT_COMPONENT_HPP
