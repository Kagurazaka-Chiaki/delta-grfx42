#include "asset/gltf/static_mesh/cook.hpp"

#include "asset/gltf/gltf_document.hpp"
#include "asset/gltf/static_mesh/geometry.hpp"
#include "asset/gltf/static_mesh/material.hpp"
#include "asset/gltf/static_mesh/scene.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/model/model_address.hpp"
#include "asset/model/model_product.hpp"
#include "core/result.hpp"
#include "core/types.hpp"
#include "mesh/tangent.hpp"

#include <string>
#include <utility>
#include <vector>

#define TINYGLTF_NOEXCEPTION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include <tiny_gltf.h>

namespace delta::grfx::asset::gltf {
    namespace {

        [[nodiscard]] core::Result<asset::mesh::StaticMeshAsset> makeStaticMeshAsset(
            GltfStaticMeshGeometry geometry
        ) {
            if (!geometry.mesh_data.isValid() || geometry.primitives.empty() || !geometry.has_bounds) {
                return core::fail(core::ErrorCode::ParseError, "GLB static mesh contains no valid triangle geometry.");
            }
            if (geometry.material_slots.empty()) {
                geometry.material_slots.push_back(asset::mesh::StaticMeshMaterialSlot{
                    .name             = "Default",
                    .default_material = makeDefaultGltfStaticMeshMaterial(),
                });
            }

            generateGltfStaticMeshMissingNormals(geometry);
            delta::grfx::mesh::generateMissingTangents(geometry.mesh_data);

            asset::mesh::StaticMeshAsset asset{};
            asset.material_slots = std::move(geometry.material_slots);
            asset.lods.push_back(asset::mesh::StaticMeshAssetLod{
                .mesh       = std::move(geometry.mesh_data),
                .primitives = std::move(geometry.primitives),
            });
            asset.bounds = geometry.bounds;
            return asset;
        }

        [[nodiscard]] asset::model::StaticMeshProduct makeStaticMeshProduct(
            std::string const           &source_canonical_uri,
            asset::mesh::StaticMeshAsset asset
        ) {
            asset::model::StaticMeshProduct product{
                .product_uri         = source_canonical_uri + "#static_mesh[0]",
                .mesh_address        = asset::model::modelAddress(source_canonical_uri, "#mesh[0]"),
                .primitive_addresses = {},
                .asset               = std::move(asset),
            };
            product.primitive_addresses.reserve(product.asset.lods.front().primitives.size());
            for (core::usize primitive_index = 0; primitive_index < product.asset.lods.front().primitives.size(); ++primitive_index) {
                product.primitive_addresses.push_back(asset::model::modelAddress(source_canonical_uri, "#mesh[0]/primitive[" + std::to_string(primitive_index) + "]"));
            }
            return product;
        }

    } // namespace

    GltfStaticMeshCookResult cookStaticMeshProductsFromGltf(
        GltfDocument const       &document,
        GltfStaticMeshCookOptions options
    ) {
        tinygltf::Model const &model = document.raw();
        if (options.source_canonical_uri.empty()) {
            options.source_canonical_uri = document.sourceUri().canonical_uri;
        }
        if (options.source_canonical_uri.empty()) {
            return core::fail(core::ErrorCode::InvalidArgument, "Cannot cook GLB static mesh products without a source URI.");
        }
        if (model.meshes.empty()) {
            return core::fail(core::ErrorCode::ParseError, "GLB static mesh contains no meshes.");
        }

        GltfStaticMeshMaterialSlotsResult material_slots =
            cookGltfStaticMeshMaterialSlots(model, options.source_canonical_uri);
        if (!core::ok(material_slots)) {
            return core::fail(material_slots.error());
        }

        GltfStaticMeshGeometry geometry{};
        geometry.material_slots          = std::move(*material_slots);
        core::Status const append_status = appendGltfStaticMeshSceneGeometry(model, options.transform, geometry);
        if (!core::ok(append_status)) {
            return core::fail(append_status.error());
        }

        core::Result<asset::mesh::StaticMeshAsset> asset = makeStaticMeshAsset(std::move(geometry));
        if (!core::ok(asset)) {
            return core::fail(asset.error());
        }

        std::vector<asset::model::StaticMeshProduct> products;
        products.push_back(makeStaticMeshProduct(options.source_canonical_uri, std::move(*asset)));
        return products;
    }

} // namespace delta::grfx::asset::gltf
