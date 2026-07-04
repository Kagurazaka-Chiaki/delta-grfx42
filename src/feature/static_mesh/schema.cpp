#include "scene/schema.hpp"

#include "asset/asset_id.hpp"
#include "asset/material/material_asset.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "core/reflection.hpp"
#include "scene/component/registration.hpp"

#include <array>
#include <span>

#include "feature/static_mesh/component.hpp"
#include "schema/action.hpp"
#include "schema/component.hpp"
#include "schema/definition/property_builder.hpp"
#include "schema/property.hpp"
#include "schema/property_lens.hpp"
#include "schema/value.hpp"

namespace delta::grfx::feature {
    namespace {

        struct StaticMeshAssetRefLens {
            using Value                     = schema::AssetRefValue;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(
                asset::mesh::StaticMeshAssetRef const &mesh
            ) {
                return schema::propertyLensReadOk(Value{mesh.canonical_uri, mesh.asset_id.value});
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(
                asset::mesh::StaticMeshAssetRef &mesh,
                Value const                     &value
            ) {
                asset::mesh::StaticMeshAssetRef const before = mesh;
                mesh                                         = asset::mesh::assetStaticMeshAssetRef(value.uri, asset::AssetId{value.id});
                return schema::operationOk(before != mesh);
            }
        };

        struct StaticMeshMaterialRefLens {
            using Value                     = schema::AssetRefValue;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(
                asset::material::MaterialAssetRef const &material
            ) {
                return schema::propertyLensReadOk(Value{material.canonical_uri, material.asset_id.value});
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(
                asset::material::MaterialAssetRef &material,
                Value const                       &value
            ) {
                asset::material::MaterialAssetRef const before = material;
                material                                       = asset::material::assetMaterialAssetRef(value.uri, asset::AssetId{value.id});
                return schema::operationOk(before != material);
            }
        };

        using StaticMeshAssetBinding =
            schema::MemberPropertyLensBinding<scene::StaticMeshComponent, &scene::StaticMeshComponent::mesh, StaticMeshAssetRefLens>;
        using StaticMeshMaterialBinding = schema::
            MemberPropertyLensBinding<scene::StaticMeshComponent, &scene::StaticMeshComponent::material, StaticMeshMaterialRefLens>;

        constexpr std::array<schema::ActionSchema, 0> kNoActions{};

        constexpr std::array<schema::PropertySchema, 3> kStaticMeshProperties{
            schema::reflectedBool(
                "scene.static_mesh.enabled",
                "enabled",
                schema::ui("Static Mesh", "Enabled", schema::PropertyUiControl::Checkbox, 0)
            ),
            schema::field<StaticMeshAssetBinding>("scene.static_mesh.mesh")
                .ui("Static Mesh", "Mesh Asset", 1)
                .asset(schema::assetConstraint("StaticMesh"))
                .build(),
            schema::field<StaticMeshMaterialBinding>("scene.static_mesh.material")
                .ui("Static Mesh", "Material Asset", 2)
                .asset(schema::assetConstraint("Material"))
                .build(),
        };

    } // namespace

    scene::ComponentSchema staticMeshComponentSchema() noexcept {
        return scene::ComponentSchema{
            scene::SceneComponentKind::Extension,
            schema::ComponentSchema{
                                    "scene.static_mesh",
                                    "Static Mesh",
                                    core::typeInfo<scene::StaticMeshComponent>(),
                                    std::span{kStaticMeshProperties},
                                    std::span{kNoActions},
                                    },
            true,
            true,
        };
    }

    void registerStaticMeshSceneFeature(scene::SceneComponentRegistryBuilder &registry) {
        registry.add(scene::sceneComponentDesc<scene::StaticMeshComponent>(staticMeshComponentSchema()));
    }

} // namespace delta::grfx::feature
