#ifndef DELTA_GRFX_FEATURE_SKYBOX_COMPONENT_HPP
#define DELTA_GRFX_FEATURE_SKYBOX_COMPONENT_HPP

#include "asset/reflection.hpp" // IWYU pragma: keep
#include "asset/texture/texture_asset.hpp"
#include "core/reflection.hpp"
#include "math/reflection.hpp" // IWYU pragma: keep
#include "math/vector.hpp"

#include <string_view>

#include "coordinate/texture.hpp"

namespace delta::grfx::scene {

    struct SkyboxFaceSet {
        asset::texture::TextureAssetRef right;
        asset::texture::TextureAssetRef left;
        asset::texture::TextureAssetRef top;
        asset::texture::TextureAssetRef bottom;
        asset::texture::TextureAssetRef front;
        asset::texture::TextureAssetRef back;

        [[nodiscard]] bool operator==(SkyboxFaceSet const &) const = default;
    };

    [[nodiscard]] inline SkyboxFaceSet defaultSkyboxFaceSet() {
        using asset::texture::assetTextureAssetRef;
        using coordinate::TextureVOrigin;
        return {
            .right  = assetTextureAssetRef("content://skybox/sky_right.jpg", TextureVOrigin::Top),
            .left   = assetTextureAssetRef("content://skybox/sky_left.jpg", TextureVOrigin::Top),
            .top    = assetTextureAssetRef("content://skybox/sky_top.jpg", TextureVOrigin::Top),
            .bottom = assetTextureAssetRef("content://skybox/sky_bottom.jpg", TextureVOrigin::Top),
            .front  = assetTextureAssetRef("content://skybox/sky_front.jpg", TextureVOrigin::Top),
            .back   = assetTextureAssetRef("content://skybox/sky_back.jpg", TextureVOrigin::Top),
        };
    }

    // SkyboxComponent 声明场景中的天空盒资源和环境光参数；GPU cubemap 生命周期属于 render/RHI。
    struct SkyboxComponent {
        bool                            enabled = true;
        SkyboxFaceSet                   faces   = defaultSkyboxFaceSet();
        asset::texture::TextureAssetRef environment_map;
        math::Vec3                      sky_color          = {};
        math::Vec3                      ground_color       = {};
        float                           diffuse_intensity  = 1.0F;
        float                           specular_intensity = 1.0F;

        [[nodiscard]] bool operator==(SkyboxComponent const &) const = default;
    };

} // namespace delta::grfx::scene

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::scene::SkyboxFaceSet> {
    static constexpr std::string_view kName = "delta.grfx.scene.SkyboxFaceSet";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::scene::SkyboxFaceSet::right>("right"),
        memberField<&delta::grfx::scene::SkyboxFaceSet::left>("left"),
        memberField<&delta::grfx::scene::SkyboxFaceSet::top>("top"),
        memberField<&delta::grfx::scene::SkyboxFaceSet::bottom>("bottom"),
        memberField<&delta::grfx::scene::SkyboxFaceSet::front>("front"),
        memberField<&delta::grfx::scene::SkyboxFaceSet::back>("back")
    );
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::scene::SkyboxComponent> {
    static constexpr std::string_view kName = "delta.grfx.scene.SkyboxComponent";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::scene::SkyboxComponent::enabled>("enabled"),
        memberField<&delta::grfx::scene::SkyboxComponent::faces>("faces"),
        memberField<&delta::grfx::scene::SkyboxComponent::environment_map>("environment_map"),
        memberField<&delta::grfx::scene::SkyboxComponent::sky_color>("sky_color"),
        memberField<&delta::grfx::scene::SkyboxComponent::ground_color>("ground_color"),
        memberField<&delta::grfx::scene::SkyboxComponent::diffuse_intensity>("diffuse_intensity"),
        memberField<&delta::grfx::scene::SkyboxComponent::specular_intensity>("specular_intensity")
    );
};

#endif // DELTA_GRFX_FEATURE_SKYBOX_COMPONENT_HPP
