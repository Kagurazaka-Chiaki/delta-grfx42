#ifndef DELTA_GRFX_FEATURE_STATIC_MESH_COMPONENT_HPP
#define DELTA_GRFX_FEATURE_STATIC_MESH_COMPONENT_HPP

#include "asset/material/material_asset.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/reflection.hpp" // IWYU pragma: keep
#include "core/reflection.hpp"

#include <cstddef>
#include <string_view>
#include <vector>

namespace delta::grfx::scene {

    struct StaticMeshMaterialOverride {
        std::size_t                       slot_index = 0;
        asset::material::MaterialAssetRef material   = asset::material::builtinDefaultMaterialAssetRef();

        [[nodiscard]] bool operator==(StaticMeshMaterialOverride const &) const = default;
    };

    // StaticMeshComponent 只保存场景实例上的资产引用和开关；不内嵌 mesh 数据，也不拥有 GPU 资源。
    struct StaticMeshComponent {
        bool                                    enabled            = true;
        asset::mesh::StaticMeshAssetRef         mesh               = asset::mesh::builtinCubeStaticMeshAssetRef();
        asset::material::MaterialAssetRef       material           = asset::material::builtinDefaultMaterialAssetRef();
        std::vector<StaticMeshMaterialOverride> material_overrides = {};

        [[nodiscard]] bool operator==(StaticMeshComponent const &) const = default;
    };

} // namespace delta::grfx::scene

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::scene::StaticMeshMaterialOverride> {
    static constexpr std::string_view kName = "delta.grfx.scene.StaticMeshMaterialOverride";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::scene::StaticMeshMaterialOverride::slot_index>("slot_index"),
        memberField<&delta::grfx::scene::StaticMeshMaterialOverride::material>("material")
    );
};

template<>
struct delta::grfx::core::TypeTraits<std::vector<delta::grfx::scene::StaticMeshMaterialOverride>> {
    static constexpr std::string_view kName =
        "std.vector.delta.grfx.scene.StaticMeshMaterialOverride";
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::scene::StaticMeshComponent> {
    static constexpr std::string_view kName = "delta.grfx.scene.StaticMeshComponent";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::scene::StaticMeshComponent::enabled>("enabled"),
        memberField<&delta::grfx::scene::StaticMeshComponent::mesh>("mesh"),
        memberField<&delta::grfx::scene::StaticMeshComponent::material>("material"),
        memberField<&delta::grfx::scene::StaticMeshComponent::material_overrides>(
            "material_overrides"
        )
    );
};

#endif // DELTA_GRFX_FEATURE_STATIC_MESH_COMPONENT_HPP
