#include "asset/model/model_asset.hpp"
#include "asset/model/model_product_cache.hpp"
#include "core/result.hpp"
#include "engine/subsystem/asset_subsystem.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <string>

namespace {

    [[nodiscard]] bool startupAssetSubsystem(delta::grfx::AssetSubsystem &asset) {
        delta::grfx::core::Status const status =
            asset.startup(delta::grfx::AssetSubsystemConfig{.content_root = std::filesystem::path{DELTA_GRFX_CONTENT_DIR}});
        CHECK(delta::grfx::core::ok(status));
        return delta::grfx::core::ok(status);
    }

    void checkCookedModel(delta::grfx::asset::model::ModelProductCache &cache, char const *uri) {
        delta::grfx::asset::model::ModelAssetRef const      model    = delta::grfx::asset::model::assetModelAssetRef(uri);
        delta::grfx::asset::model::ModelCookProducts const *products = cache.resolveModel(model);
        CHECK(products != nullptr);
        if (products == nullptr) {
            return;
        }

        CHECK(delta::grfx::asset::model::isValid(products->model));
        CHECK_FALSE(products->static_meshes.empty());
        CHECK_FALSE(products->cook_plan.steps.empty());
        CHECK_FALSE(products->cook_plan.products.empty());
        CHECK(products->static_meshes.front().asset.isValid());
        CHECK(products->static_meshes.front().product_uri == std::string{uri} + "#static_mesh[0]");

        delta::grfx::asset::model::StaticMeshProduct const *static_mesh = cache.resolveStaticMeshProduct(
            delta::grfx::asset::model::firstStaticMeshProductRef(uri)
        );
        CHECK(static_mesh != nullptr);
        if (static_mesh != nullptr) {
            CHECK(static_mesh->asset.isValid());
        }
    }

} // namespace

TEST_CASE("ModelProductCache cooks Box and Avocado GLB static mesh products") {
    delta::grfx::AssetSubsystem asset;
    if (!startupAssetSubsystem(asset)) {
        return;
    }

    delta::grfx::asset::model::ModelProductCache cache;
    cache.initialize(asset.server());

    checkCookedModel(cache, "content://models/Box.glb");
    checkCookedModel(cache, "content://models/Avocado.glb");

    cache.shutdown();
    asset.shutdown();
}
