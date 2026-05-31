#include "asset/model/model_product_cache.hpp"

#include "asset/asset_server.hpp"
#include "asset/gltf/gltf_document.hpp"
#include "asset/gltf/gltf_fact_importer.hpp"
#include "asset/gltf/static_mesh/cook.hpp"
#include "asset/model/model_asset_builder.hpp"
#include "asset/model/model_fact_graph.hpp"
#include "core/logger.hpp"
#include "core/result.hpp"

#include <memory>
#include <string>
#include <utility>

namespace delta::grfx::asset::model {

    void ModelProductCache::initialize(asset::AssetServer const &asset_server) noexcept {
        asset_server_ = &asset_server;
    }

    void ModelProductCache::shutdown() {
        failed_models_.clear();
        products_.clear();
        asset_server_ = nullptr;
    }

    ModelCookProducts const *ModelProductCache::resolveModel(ModelAssetRef const &model) {
        if (model.canonical_uri.empty() || failed_models_.contains(model.canonical_uri)) {
            return nullptr;
        }

        auto const existing = products_.find(model.canonical_uri);
        if (existing != products_.end()) {
            return existing->second.get();
        }

        return loadModelProducts(model);
    }

    StaticMeshProduct const *ModelProductCache::resolveStaticMeshProduct(StaticMeshProductRef const &ref) {
        if (!isValid(ref)) {
            return nullptr;
        }

        ModelCookProducts const *products = resolveModel(assetModelAssetRef(ref.model_uri));
        if (products == nullptr) {
            return nullptr;
        }

        for (StaticMeshProduct const &product: products->static_meshes) {
            if (product.product_uri == ref.product_uri) {
                return &product;
            }
        }
        return nullptr;
    }

    ModelCookProducts *ModelProductCache::loadModelProducts(ModelAssetRef const &model) {
        if (asset_server_ == nullptr) {
            failed_models_.insert(model.canonical_uri);
            DELTA_GRFX_LOG_ERROR("Cannot cook model '{}': asset server is unavailable.", model.canonical_uri);
            return nullptr;
        }

        asset::AssetResolveResult const resolve_result = asset_server_->resolveUri(model.canonical_uri);
        if (!core::ok(resolve_result)) {
            failed_models_.insert(model.canonical_uri);
            DELTA_GRFX_LOG_ERROR("Failed to resolve model '{}': {}", model.canonical_uri, resolve_result.error().message);
            return nullptr;
        }

        core::Result<asset::gltf::GltfDocument> document = asset::gltf::loadGltfDocument(
            resolve_result->resolved_path,
            resolve_result->uri.canonical_uri
        );
        if (!core::ok(document)) {
            failed_models_.insert(model.canonical_uri);
            DELTA_GRFX_LOG_ERROR("Failed to load model '{}': {}", model.canonical_uri, document.error().message);
            return nullptr;
        }

        asset::gltf::GltfFactImportResult facts = asset::gltf::importGltfFacts(*document);
        if (!core::ok(facts)) {
            failed_models_.insert(model.canonical_uri);
            DELTA_GRFX_LOG_ERROR("Failed to import model facts '{}': {}", model.canonical_uri, facts.error().message);
            return nullptr;
        }
        if (hasFatalDiagnostics(*facts)) {
            failed_models_.insert(model.canonical_uri);
            DELTA_GRFX_LOG_ERROR("Failed to cook model '{}': fatal diagnostics were produced.", model.canonical_uri);
            return nullptr;
        }

        asset::gltf::GltfStaticMeshCookResult static_mesh_products = asset::gltf::cookStaticMeshProductsFromGltf(
            *document,
            asset::gltf::GltfStaticMeshCookOptions{.source_canonical_uri = resolve_result->uri.canonical_uri}
        );
        if (!core::ok(static_mesh_products)) {
            failed_models_.insert(model.canonical_uri);
            DELTA_GRFX_LOG_ERROR(
                "Failed to cook model static mesh products '{}': {}",
                model.canonical_uri,
                static_mesh_products.error().message
            );
            return nullptr;
        }

        auto products                       = std::make_unique<ModelCookProducts>();
        products->model                     = buildModelAsset(*facts);
        ModelAddress const document_address = modelAddress(resolve_result->uri.canonical_uri, "#document");
        ModelAddress const facts_address    = modelAddress(resolve_result->uri.canonical_uri, "#facts");
        ModelAddress const model_address    = modelAddress(resolve_result->uri.canonical_uri, "#model");
        products->cook_plan.steps.push_back(ModelCookStep{
            .name    = "ImportGltfFacts",
            .inputs  = {document_address},
            .outputs = {facts_address},
        });
        products->cook_plan.products.push_back(ModelProductDecl{
            .kind          = ModelProductKind::ModelAsset,
            .address       = model_address,
            .canonical_uri = resolve_result->uri.canonical_uri,
        });
        products->cook_plan.steps.push_back(ModelCookStep{
            .name    = "BuildModelAsset",
            .inputs  = {facts_address},
            .outputs = {model_address},
        });
        for (StaticMeshProduct const &product: *static_mesh_products) {
            products->cook_plan.products.push_back(ModelProductDecl{
                .kind          = ModelProductKind::StaticMeshAsset,
                .address       = product.mesh_address,
                .canonical_uri = product.product_uri,
            });
            products->cook_plan.steps.push_back(ModelCookStep{
                .name    = "BuildStaticMeshProduct",
                .inputs  = {facts_address, product.mesh_address},
                .outputs = {product.mesh_address},
            });
        }
        products->static_meshes = std::move(*static_mesh_products);

        ModelCookProducts *result = products.get();
        products_.insert_or_assign(model.canonical_uri, std::move(products));
        return result;
    }

} // namespace delta::grfx::asset::model
