#include "scene/schema.hpp"

#include "asset/asset_id.hpp"
#include "asset/texture/texture_asset.hpp"
#include "core/reflection.hpp"
#include "scene/component/registration.hpp"

#include <array>
#include <span>

#include "feature/skybox/component.hpp"
#include "schema/action.hpp"
#include "schema/component.hpp"
#include "schema/definition/property_builder.hpp"
#include "schema/property.hpp"
#include "schema/property_lens.hpp"
#include "schema/value.hpp"

namespace delta::grfx::feature {
    namespace {

        struct SkyboxRightFaceLens {
            using Value                     = schema::AssetRefValue;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(scene::SkyboxComponent const &component) {
                return schema::propertyLensReadOk(
                    Value{component.faces.right.canonical_uri, component.faces.right.asset_id.value}
                );
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(scene::SkyboxComponent &component, Value const &value) {
                scene::SkyboxComponent const before = component;
                component.faces.right =
                    asset::texture::assetTextureAssetRef(value.uri, asset::AssetId{value.id}, component.faces.right.v_origin);
                return schema::operationOk(before != component);
            }
        };

        struct SkyboxLeftFaceLens {
            using Value                     = schema::AssetRefValue;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(scene::SkyboxComponent const &component) {
                return schema::propertyLensReadOk(
                    Value{component.faces.left.canonical_uri, component.faces.left.asset_id.value}
                );
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(scene::SkyboxComponent &component, Value const &value) {
                scene::SkyboxComponent const before = component;
                component.faces.left =
                    asset::texture::assetTextureAssetRef(value.uri, asset::AssetId{value.id}, component.faces.left.v_origin);
                return schema::operationOk(before != component);
            }
        };

        struct SkyboxTopFaceLens {
            using Value                     = schema::AssetRefValue;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(scene::SkyboxComponent const &component) {
                return schema::propertyLensReadOk(
                    Value{component.faces.top.canonical_uri, component.faces.top.asset_id.value}
                );
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(scene::SkyboxComponent &component, Value const &value) {
                scene::SkyboxComponent const before = component;
                component.faces.top =
                    asset::texture::assetTextureAssetRef(value.uri, asset::AssetId{value.id}, component.faces.top.v_origin);
                return schema::operationOk(before != component);
            }
        };

        struct SkyboxBottomFaceLens {
            using Value                     = schema::AssetRefValue;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(scene::SkyboxComponent const &component) {
                return schema::propertyLensReadOk(
                    Value{component.faces.bottom.canonical_uri, component.faces.bottom.asset_id.value}
                );
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(scene::SkyboxComponent &component, Value const &value) {
                scene::SkyboxComponent const before = component;
                component.faces.bottom              = asset::texture::assetTextureAssetRef(
                    value.uri,
                    asset::AssetId{value.id},
                    component.faces.bottom.v_origin
                );
                return schema::operationOk(before != component);
            }
        };

        struct SkyboxFrontFaceLens {
            using Value                     = schema::AssetRefValue;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(scene::SkyboxComponent const &component) {
                return schema::propertyLensReadOk(
                    Value{component.faces.front.canonical_uri, component.faces.front.asset_id.value}
                );
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(scene::SkyboxComponent &component, Value const &value) {
                scene::SkyboxComponent const before = component;
                component.faces.front =
                    asset::texture::assetTextureAssetRef(value.uri, asset::AssetId{value.id}, component.faces.front.v_origin);
                return schema::operationOk(before != component);
            }
        };

        struct SkyboxBackFaceLens {
            using Value                     = schema::AssetRefValue;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(scene::SkyboxComponent const &component) {
                return schema::propertyLensReadOk(
                    Value{component.faces.back.canonical_uri, component.faces.back.asset_id.value}
                );
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(scene::SkyboxComponent &component, Value const &value) {
                scene::SkyboxComponent const before = component;
                component.faces.back =
                    asset::texture::assetTextureAssetRef(value.uri, asset::AssetId{value.id}, component.faces.back.v_origin);
                return schema::operationOk(before != component);
            }
        };

        using SkyboxRightFaceBinding  = schema::ObjectPropertyLensBinding<scene::SkyboxComponent, SkyboxRightFaceLens>;
        using SkyboxLeftFaceBinding   = schema::ObjectPropertyLensBinding<scene::SkyboxComponent, SkyboxLeftFaceLens>;
        using SkyboxTopFaceBinding    = schema::ObjectPropertyLensBinding<scene::SkyboxComponent, SkyboxTopFaceLens>;
        using SkyboxBottomFaceBinding = schema::ObjectPropertyLensBinding<scene::SkyboxComponent, SkyboxBottomFaceLens>;
        using SkyboxFrontFaceBinding  = schema::ObjectPropertyLensBinding<scene::SkyboxComponent, SkyboxFrontFaceLens>;
        using SkyboxBackFaceBinding   = schema::ObjectPropertyLensBinding<scene::SkyboxComponent, SkyboxBackFaceLens>;

        constexpr std::array<schema::ActionSchema, 0> kNoActions{};

        [[nodiscard]] constexpr schema::AssetConstraintDesc skyboxTextureConstraint() noexcept {
            return schema::assetConstraint("Texture");
        }

        constexpr std::array<schema::PropertySchema, 11> kSkyboxProperties{
            schema::reflectedField<bool>("scene.skybox.enabled", "enabled").ui("Skybox", "Enabled", 0).build(),
            schema::field<SkyboxRightFaceBinding>("scene.skybox.right")
                .ui("Faces", "Right (+X)", 10)
                .asset(skyboxTextureConstraint())
                .build(),
            schema::field<SkyboxLeftFaceBinding>("scene.skybox.left")
                .ui("Faces", "Left (-X)", 11)
                .asset(skyboxTextureConstraint())
                .build(),
            schema::field<SkyboxTopFaceBinding>("scene.skybox.top")
                .ui("Faces", "Top (+Y)", 12)
                .asset(skyboxTextureConstraint())
                .build(),
            schema::field<SkyboxBottomFaceBinding>("scene.skybox.bottom")
                .ui("Faces", "Bottom (-Y)", 13)
                .asset(skyboxTextureConstraint())
                .build(),
            schema::field<SkyboxFrontFaceBinding>("scene.skybox.front")
                .ui("Faces", "Front (-Z)", 14)
                .asset(skyboxTextureConstraint())
                .build(),
            schema::field<SkyboxBackFaceBinding>("scene.skybox.back")
                .ui("Faces", "Back (+Z)", 15)
                .asset(skyboxTextureConstraint())
                .build(),
            schema::reflectedField<schema::Color3Value>("scene.skybox.sky_color", "sky_color")
                .ui("Environment", "Sky Color", 20)
                .build(),
            schema::reflectedField<schema::Color3Value>("scene.skybox.ground_color", "ground_color")
                .ui("Environment", "Ground Color", 21)
                .build(),
            schema::reflectedField<core::f32>("scene.skybox.diffuse_intensity", "diffuse_intensity")
                .ui("Environment", "Diffuse Intensity", 22)
                .build(),
            schema::reflectedField<core::f32>("scene.skybox.specular_intensity", "specular_intensity")
                .ui("Environment", "Specular Intensity", 23)
                .build(),
        };

    } // namespace

    scene::ComponentSchema skyboxComponentSchema() noexcept {
        return scene::ComponentSchema{
            scene::SceneComponentKind::Extension,
            schema::ComponentSchema{
                                    "scene.skybox",
                                    "Skybox",
                                    core::typeInfo<scene::SkyboxComponent>(),
                                    std::span{kSkyboxProperties},
                                    std::span{kNoActions},
                                    },
            true,
            true,
        };
    }

    void registerSkyboxSceneFeature(scene::SceneComponentRegistryBuilder &registry) {
        registry.add(scene::sceneComponentDesc<scene::SkyboxComponent>(skyboxComponentSchema()));
    }

} // namespace delta::grfx::feature
