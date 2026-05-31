#ifndef DELTA_GRFX_FEATURE_MODEL_COMPONENT_HPP
#define DELTA_GRFX_FEATURE_MODEL_COMPONENT_HPP

#include "asset/model/model_asset.hpp"
#include "asset/reflection.hpp" // IWYU pragma: keep
#include "core/reflection.hpp"
#include "core/types.hpp"

#include <string_view>

namespace delta::grfx::scene {

    // ModelComponent 是 World 中 compact model instance；GLB node hierarchy 仍属于 asset/model 层。
    struct ModelComponent {
        bool                        enabled = true;
        asset::model::ModelAssetRef model;
        core::u32                   scene = 0;

        [[nodiscard]] bool operator==(ModelComponent const &) const = default;
    };

} // namespace delta::grfx::scene

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::scene::ModelComponent> {
    static constexpr std::string_view kName = "delta.grfx.scene.ModelComponent";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::scene::ModelComponent::enabled>("enabled"),
        memberField<&delta::grfx::scene::ModelComponent::model>("model"),
        memberField<&delta::grfx::scene::ModelComponent::scene>("scene")
    );
};

#endif // DELTA_GRFX_FEATURE_MODEL_COMPONENT_HPP
