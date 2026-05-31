#include "asset/model/model_asset.hpp"
#include "asset/model/model_bounds.hpp"
#include "asset/model/model_product.hpp"
#include "asset/model/model_product_cache.hpp"
#include "core/result.hpp"
#include "engine/subsystem/asset_subsystem.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <filesystem>
#include <optional>

namespace {

    [[nodiscard]] bool startupAssetSubsystem(delta::grfx::AssetSubsystem &asset) {
        delta::grfx::core::Status const status =
            asset.startup(delta::grfx::AssetSubsystemConfig{.content_root = std::filesystem::path{DELTA_GRFX_CONTENT_DIR}});
        CHECK(delta::grfx::core::ok(status));
        return delta::grfx::core::ok(status);
    }

    void checkCookedModelBounds(delta::grfx::asset::model::ModelProductCache &cache, char const *uri) {
        delta::grfx::asset::model::ModelAssetRef const      model    = delta::grfx::asset::model::assetModelAssetRef(uri);
        delta::grfx::asset::model::ModelCookProducts const *products = cache.resolveModel(model);
        CHECK(products != nullptr);
        if (products == nullptr) {
            return;
        }

        std::optional<delta::grfx::asset::mesh::StaticMeshBounds> const bounds =
            delta::grfx::asset::model::modelCookProductBounds(*products);
        CHECK(bounds.has_value());
        if (!bounds.has_value()) {
            return;
        }
        CHECK(bounds->isValid());

        delta::grfx::math::Vec3 const   center = delta::grfx::asset::model::staticMeshBoundsCenter(*bounds);
        delta::grfx::math::Scalar const radius = delta::grfx::asset::model::staticMeshBoundsRadius(*bounds, center);
        CHECK(std::isfinite(radius));
        CHECK(radius > 0.0F);
    }

} // namespace

TEST_CASE("model product bounds aggregate cooked Box and Avocado products") {
    delta::grfx::AssetSubsystem asset;
    if (!startupAssetSubsystem(asset)) {
        return;
    }

    delta::grfx::asset::model::ModelProductCache cache;
    cache.initialize(asset.server());

    checkCookedModelBounds(cache, "content://models/Box.glb");
    checkCookedModelBounds(cache, "content://models/Avocado.glb");
    checkCookedModelBounds(cache, "content://models/MetalRoughSpheresNoTextures.glb");

    cache.shutdown();
    asset.shutdown();
}

TEST_CASE("model product bounds reject empty products") {
    delta::grfx::asset::model::ModelCookProducts products{};

    std::optional<delta::grfx::asset::mesh::StaticMeshBounds> const bounds =
        delta::grfx::asset::model::modelCookProductBounds(products);

    CHECK_FALSE(bounds.has_value());
}
