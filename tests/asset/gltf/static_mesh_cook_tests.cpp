#include "asset/gltf/gltf_document.hpp"
#include "asset/gltf/static_mesh/cook.hpp"
#include "asset/gltf/static_mesh/material.hpp"
#include "asset/model/model_product.hpp"
#include "core/result.hpp"
#include "math/vector.hpp"
#include "mesh/mesh_data.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <string>
#include <vector>

#include "coordinate/transform.hpp"

namespace {

    [[nodiscard]] delta::grfx::core::Result<std::vector<delta::grfx::asset::model::StaticMeshProduct>> cookProducts(
        char const *relative_path,
        char const *uri
    ) {
        std::filesystem::path const path     = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} / relative_path;
        auto                        document = delta::grfx::asset::gltf::loadGltfDocument(path, uri);
        CHECK(delta::grfx::core::ok(document));
        if (!delta::grfx::core::ok(document)) {
            return delta::grfx::core::fail(document.error());
        }
        return delta::grfx::asset::gltf::cookStaticMeshProductsFromGltf(*document);
    }

    [[nodiscard]] bool anySlotWithAllCoreTextures(
        std::vector<delta::grfx::asset::model::StaticMeshProduct> const &products
    ) {
        for (delta::grfx::asset::model::StaticMeshProduct const &product: products) {
            for (auto const &slot: product.asset.material_slots) {
                auto const &material = slot.default_material;
                if (material.base_color_texture.has_value() &&
                    material.metallic_roughness_texture.has_value() &&
                    material.normal_texture.has_value() &&
                    material.occlusion_texture.has_value() &&
                    material.emissive_texture.has_value()) {
                    return true;
                }
            }
        }
        return false;
    }

    [[nodiscard]] bool allVerticesHaveTangents(delta::grfx::asset::model::StaticMeshProduct const &product) {
        for (delta::grfx::mesh::MeshVertex const &vertex: product.asset.lods.front().mesh.vertices) {
            if (!vertex.has_tangent || !delta::grfx::math::isFinite(vertex.tangent)) {
                return false;
            }
        }
        return !product.asset.lods.front().mesh.vertices.empty();
    }

} // namespace

TEST_CASE("GltfStaticMeshCook cooks Box static mesh products") {
    auto products = cookProducts("models/Box.glb", "content://models/Box.glb");
    CHECK(delta::grfx::core::ok(products));
    if (!delta::grfx::core::ok(products)) {
        return;
    }

    CHECK_FALSE(products->empty());
    CHECK(products->front().product_uri == "content://models/Box.glb#static_mesh[0]");
    CHECK(products->front().asset.isValid());
    CHECK_FALSE(products->front().primitive_addresses.empty());
}

TEST_CASE("GltfStaticMeshCook keeps authored coordinates by default") {
    delta::grfx::asset::gltf::GltfStaticMeshCookOptions const options{};

    CHECK(
        options.transform.position_transform ==
        delta::grfx::coordinate::homogeneousTransform3(
            delta::grfx::coordinate::WorldSpaceId::DefaultWorld,
            delta::grfx::coordinate::WorldSpaceId::DefaultWorld
        )
    );
    CHECK(
        options.transform.normal_transform ==
        delta::grfx::coordinate::basisTransform3(
            delta::grfx::coordinate::WorldSpaceId::DefaultWorld,
            delta::grfx::coordinate::WorldSpaceId::DefaultWorld
        )
    );
    CHECK(
        delta::grfx::coordinate::transformVector(
            delta::grfx::math::Vec3{0.0F, 1.0F, 0.0F},
            delta::grfx::coordinate::WorldSpaceId::DefaultWorld,
            delta::grfx::coordinate::WorldSpaceId::DefaultWorld
        ) == delta::grfx::math::Vec3{0.0F, 1.0F, 0.0F}
    );
    CHECK(
        delta::grfx::coordinate::transformVector(
            delta::grfx::math::Vec3{0.0F, 0.0F, 1.0F},
            delta::grfx::coordinate::WorldSpaceId::DefaultWorld,
            delta::grfx::coordinate::WorldSpaceId::DefaultWorld
        ) == delta::grfx::math::Vec3{0.0F, 0.0F, 1.0F}
    );
}

TEST_CASE("GltfStaticMeshCook preserves Avocado PBR material texture refs") {
    auto products = cookProducts("models/Avocado.glb", "content://models/Avocado.glb");
    CHECK(delta::grfx::core::ok(products));
    if (!delta::grfx::core::ok(products) || products->empty()) {
        return;
    }

    delta::grfx::asset::model::StaticMeshProduct const &product = products->front();
    CHECK(product.asset.isValid());
    CHECK_FALSE(product.asset.material_slots.empty());

    bool has_base_color_texture         = false;
    bool has_metallic_roughness_texture = false;
    for (auto const &slot: product.asset.material_slots) {
        has_base_color_texture = has_base_color_texture || slot.default_material.base_color_texture.has_value();
        has_metallic_roughness_texture =
            has_metallic_roughness_texture || slot.default_material.metallic_roughness_texture.has_value();
    }

    CHECK(has_base_color_texture);
    CHECK(has_metallic_roughness_texture);
    CHECK(allVerticesHaveTangents(product));
}

TEST_CASE("GltfStaticMeshCook preserves DamagedHelmet core material texture refs") {
    auto products = cookProducts("models/DamagedHelmet.glb", "content://models/DamagedHelmet.glb");
    CHECK(delta::grfx::core::ok(products));
    if (!delta::grfx::core::ok(products)) {
        return;
    }

    CHECK(anySlotWithAllCoreTextures(*products));
    CHECK_FALSE(products->empty());
    if (!products->empty()) {
        CHECK(allVerticesHaveTangents(products->front()));
    }

    bool found_defaults = false;
    for (delta::grfx::asset::model::StaticMeshProduct const &product: *products) {
        for (auto const &slot: product.asset.material_slots) {
            auto const &material = slot.default_material;
            if (material.normal_texture.has_value() && material.occlusion_texture.has_value() &&
                material.emissive_texture.has_value()) {
                CHECK(material.normal_scale == 1.0F);
                CHECK(material.occlusion_strength == 1.0F);
                CHECK(material.emissive_factor == delta::grfx::math::Vec3{1.0F, 1.0F, 1.0F});
                found_defaults = true;
            }
        }
    }
    CHECK(found_defaults);
}

TEST_CASE("GltfStaticMeshCook preserves MetalRoughSpheres texture refs") {
    auto products = cookProducts("models/MetalRoughSpheres.glb", "content://models/MetalRoughSpheres.glb");
    CHECK(delta::grfx::core::ok(products));
    if (!delta::grfx::core::ok(products)) {
        return;
    }

    bool has_base_color_texture         = false;
    bool has_metallic_roughness_texture = false;
    for (delta::grfx::asset::model::StaticMeshProduct const &product: *products) {
        for (auto const &slot: product.asset.material_slots) {
            has_base_color_texture = has_base_color_texture || slot.default_material.base_color_texture.has_value();
            has_metallic_roughness_texture =
                has_metallic_roughness_texture || slot.default_material.metallic_roughness_texture.has_value();
        }
    }

    CHECK(has_base_color_texture);
    CHECK(has_metallic_roughness_texture);
}

TEST_CASE("GltfStaticMeshCook preserves MetalRoughSpheresNoTextures material factors without texture refs") {
    auto products =
        cookProducts("models/MetalRoughSpheresNoTextures.glb", "content://models/MetalRoughSpheresNoTextures.glb");
    CHECK(delta::grfx::core::ok(products));
    if (!delta::grfx::core::ok(products)) {
        return;
    }

    bool found_material = false;
    for (delta::grfx::asset::model::StaticMeshProduct const &product: *products) {
        for (auto const &slot: product.asset.material_slots) {
            auto const &material = slot.default_material;
            found_material       = true;
            CHECK_FALSE(material.base_color_texture.has_value());
            CHECK_FALSE(material.metallic_roughness_texture.has_value());
            CHECK_FALSE(material.normal_texture.has_value());
            CHECK_FALSE(material.occlusion_texture.has_value());
            CHECK_FALSE(material.emissive_texture.has_value());
        }
    }
    CHECK(found_material);
}

TEST_CASE("GltfStaticMeshMaterialCook preserves Avocado PBR texture refs") {
    std::filesystem::path const path     = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} / "models/Avocado.glb";
    auto                        document = delta::grfx::asset::gltf::loadGltfDocument(path, "content://models/Avocado.glb");
    CHECK(delta::grfx::core::ok(document));
    if (!delta::grfx::core::ok(document)) {
        return;
    }

    auto slots = delta::grfx::asset::gltf::cookGltfStaticMeshMaterialSlots(
        document->raw(),
        "content://models/Avocado.glb"
    );
    CHECK(delta::grfx::core::ok(slots));
    if (!delta::grfx::core::ok(slots)) {
        return;
    }

    bool has_base_color_texture         = false;
    bool has_metallic_roughness_texture = false;
    for (auto const &slot: *slots) {
        has_base_color_texture = has_base_color_texture || slot.default_material.base_color_texture.has_value();
        has_metallic_roughness_texture =
            has_metallic_roughness_texture || slot.default_material.metallic_roughness_texture.has_value();
    }
    CHECK(has_base_color_texture);
    CHECK(has_metallic_roughness_texture);
}
