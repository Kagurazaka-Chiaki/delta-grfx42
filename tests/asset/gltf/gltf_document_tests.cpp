#include "asset/gltf/gltf_document.hpp"
#include "core/result.hpp"

#include <doctest/doctest.h>

#include <filesystem>

TEST_CASE("GltfDocument loads a project GLB source") {
    std::filesystem::path const path = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} / "models" / "Box.glb";

    delta::grfx::core::Result<delta::grfx::asset::gltf::GltfDocument> const document =
        delta::grfx::asset::gltf::loadGltfDocument(path, "content://models/Box.glb");

    CHECK(delta::grfx::core::ok(document));
    if (!delta::grfx::core::ok(document)) {
        return;
    }
    CHECK(document->sourceUri().canonical_uri == "content://models/Box.glb");
}
