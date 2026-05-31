#include "asset/asset_server.hpp"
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

} // namespace

TEST_CASE("AssetSubsystemConfig default content root uses target content definition") {
    delta::grfx::AssetSubsystemConfig const config;

    CHECK(config.content_root == std::filesystem::path{DELTA_GRFX_CONTENT_DIR});
}

TEST_CASE("AssetSubsystem loads primitive shaders from shader route") {
    delta::grfx::AssetSubsystem asset;
    if (!startupAssetSubsystem(asset)) {
        return;
    }

    delta::grfx::asset::AssetTextLoadResult const shader = asset.server().loadTextAsset("shader://primitive.vert.glsl");

    CHECK(delta::grfx::core::ok(shader));
    if (!delta::grfx::core::ok(shader)) {
        asset.shutdown();
        return;
    }
    CHECK(shader->text.find("ViewUniformBlock") != std::string::npos);
    CHECK(shader->text.find("void main()") != std::string::npos);
    CHECK(shader->text.find("material_base_color") != std::string::npos);

    asset.shutdown();
}

TEST_CASE("Content shader directory contains GLSL primitive source files") {
    std::filesystem::path const shader_root = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} / "shaders";

    CHECK(std::filesystem::exists(shader_root / "primitive.vert.glsl"));
    CHECK(std::filesystem::exists(shader_root / "primitive.frag.glsl"));
}
