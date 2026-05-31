#ifndef DELTA_GRFX_SCENE_REFLECTION_HPP
#define DELTA_GRFX_SCENE_REFLECTION_HPP

#include "core/reflection.hpp"
#include "math/reflection.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/component/identity/component.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"

#include <optional>
#include <string_view>

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::scene::EntityId> {
    static constexpr std::string_view kName = "delta.grfx.scene.EntityId";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::scene::EntityId::index>("index"),
        memberField<&delta::grfx::scene::EntityId::generation>("generation")
    );
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::scene::EntityGuid> {
    static constexpr std::string_view kName = "delta.grfx.scene.EntityGuid";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::scene::EntityGuid::high>("high"),
        memberField<&delta::grfx::scene::EntityGuid::low>("low")
    );
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::scene::IdentityComponent> {
    static constexpr std::string_view kName = "delta.grfx.scene.IdentityComponent";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::scene::IdentityComponent::guid>("guid"),
        memberField<&delta::grfx::scene::IdentityComponent::name>("name"),
        memberField<&delta::grfx::scene::IdentityComponent::stable_path>("stable_path")
    );
};

template<>
struct delta::grfx::core::TypeTraits<std::optional<delta::grfx::scene::EntityId>> {
    static constexpr std::string_view kName = "std.optional.delta.grfx.scene.EntityId";
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::scene::HierarchyComponent> {
    static constexpr std::string_view kName = "delta.grfx.scene.HierarchyComponent";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::scene::HierarchyComponent::parent>("parent")
    );
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::scene::TransformComponent> {
    static constexpr std::string_view kName = "delta.grfx.scene.TransformComponent";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::scene::TransformComponent::translation>("translation"),
        memberField<&delta::grfx::scene::TransformComponent::rotation>("rotation"),
        memberField<&delta::grfx::scene::TransformComponent::scale>("scale")
    );
};

#endif // DELTA_GRFX_SCENE_REFLECTION_HPP
