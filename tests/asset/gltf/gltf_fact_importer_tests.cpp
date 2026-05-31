#include "asset/gltf/gltf_document.hpp"
#include "asset/gltf/gltf_fact_importer.hpp"
#include "core/result.hpp"

#include <doctest/doctest.h>

#include <filesystem>

namespace {

    [[nodiscard]] delta::grfx::core::Result<delta::grfx::asset::model::ModelFactGraph> importFacts(
        char const *file_name,
        char const *uri
    ) {
        std::filesystem::path const path     = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} / "models" / file_name;
        auto                        document = delta::grfx::asset::gltf::loadGltfDocument(path, uri);
        if (!delta::grfx::core::ok(document)) {
            return delta::grfx::core::fail(document.error());
        }
        return delta::grfx::asset::gltf::importGltfFacts(*document);
    }

} // namespace

TEST_CASE("GltfFactImporter builds facts for Box GLB") {
    auto facts = importFacts("Box.glb", "content://models/Box.glb");

    CHECK(delta::grfx::core::ok(facts));
    if (!delta::grfx::core::ok(facts)) {
        return;
    }
    CHECK_FALSE(facts->scenes.empty());
    CHECK_FALSE(facts->nodes.empty());
    CHECK_FALSE(facts->meshes.empty());
    CHECK_FALSE(facts->primitives.empty());
    CHECK_FALSE(facts->provenance.empty());
}

TEST_CASE("GltfFactImporter preserves Avocado PBR texture facts") {
    auto facts = importFacts("Avocado.glb", "content://models/Avocado.glb");

    CHECK(delta::grfx::core::ok(facts));
    if (!delta::grfx::core::ok(facts)) {
        return;
    }

    bool found_base_color_texture         = false;
    bool found_metallic_roughness_texture = false;
    for (delta::grfx::asset::model::ModelMaterialFact const &material: facts->materials) {
        found_base_color_texture = found_base_color_texture || material.base_color_texture.has_value();
        found_metallic_roughness_texture =
            found_metallic_roughness_texture || material.metallic_roughness_texture.has_value();
    }

    CHECK(found_base_color_texture);
    CHECK(found_metallic_roughness_texture);
}

TEST_CASE("GltfFactImporter preserves DamagedHelmet advanced material texture facts") {
    auto facts = importFacts("DamagedHelmet.glb", "content://models/DamagedHelmet.glb");

    CHECK(delta::grfx::core::ok(facts));
    if (!delta::grfx::core::ok(facts)) {
        return;
    }

    bool found_normal    = false;
    bool found_occlusion = false;
    bool found_emissive  = false;
    for (delta::grfx::asset::model::ModelMaterialFact const &material: facts->materials) {
        found_normal    = found_normal || material.normal_texture.has_value();
        found_occlusion = found_occlusion || material.occlusion_texture.has_value();
        found_emissive  = found_emissive || material.emissive_texture.has_value();
    }

    CHECK(found_normal);
    CHECK(found_occlusion);
    CHECK(found_emissive);
}
