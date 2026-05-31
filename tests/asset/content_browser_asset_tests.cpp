#include "asset/asset_server.hpp"
#include "editor/imgui/content_browser/content_browser_types.hpp"

#include <doctest/doctest.h>

#include <string>
#include <utility>

namespace {

    [[nodiscard]] delta::grfx::asset::AssetDirectoryEntry displayEntry(std::string name, bool directory) {
        return delta::grfx::asset::AssetDirectoryEntry{
            .name          = std::move(name),
            .relative_path = {},
            .uri           = {},
            .id            = {},
            .directory     = directory,
            .size_bytes    = 0,
        };
    }

} // namespace

TEST_CASE("Content browser infers display asset types") {
    namespace editor_imgui = delta::grfx::editor::imgui;

    CHECK(
        editor_imgui::displayTypeFrom(displayEntry("shader.slang", false)) == editor_imgui::AssetDisplayType::Shader
    );
    CHECK(editor_imgui::displayTypeFrom(displayEntry("shader.vert", false)) == editor_imgui::AssetDisplayType::File);
    CHECK(editor_imgui::displayTypeFrom(displayEntry("shader.frag", false)) == editor_imgui::AssetDisplayType::File);
    CHECK(editor_imgui::displayTypeFrom(displayEntry("shader.spv", false)) == editor_imgui::AssetDisplayType::File);
    CHECK(editor_imgui::displayTypeFrom(displayEntry("texture.png", false)) == editor_imgui::AssetDisplayType::Image);
    CHECK(editor_imgui::displayTypeFrom(displayEntry("mesh.obj", false)) == editor_imgui::AssetDisplayType::Model);
    CHECK(editor_imgui::displayTypeFrom(displayEntry("mesh.gltf", false)) == editor_imgui::AssetDisplayType::Model);
    CHECK(editor_imgui::displayTypeFrom(displayEntry("mesh.glb", false)) == editor_imgui::AssetDisplayType::Model);
    CHECK(editor_imgui::displayTypeFrom(displayEntry("mesh.fbx", false)) == editor_imgui::AssetDisplayType::Model);
    CHECK(
        editor_imgui::displayTypeFrom(displayEntry("default.material", false)) ==
        editor_imgui::AssetDisplayType::Material
    );
    CHECK(editor_imgui::displayTypeFrom(displayEntry("folder", true)) == editor_imgui::AssetDisplayType::Directory);
    CHECK(editor_imgui::displayTypeFrom(displayEntry("unknown.bin", false)) == editor_imgui::AssetDisplayType::File);
}

TEST_CASE("Content browser supports OBJ assets as static mesh drag sources") {
    namespace editor_imgui = delta::grfx::editor::imgui;

    CHECK(editor_imgui::isSupportedStaticMeshAsset(displayEntry("mesh.obj", false)));
    CHECK(editor_imgui::isSupportedStaticMeshAsset(displayEntry("mesh.OBJ", false)));
    CHECK_FALSE(editor_imgui::isSupportedStaticMeshAsset(displayEntry("mesh.glb", false)));
    CHECK_FALSE(editor_imgui::isSupportedStaticMeshAsset(displayEntry("mesh.GLB", false)));
    CHECK_FALSE(editor_imgui::isSupportedStaticMeshAsset(displayEntry("mesh.gltf", false)));
    CHECK_FALSE(editor_imgui::isSupportedStaticMeshAsset(displayEntry("mesh.fbx", false)));
    CHECK_FALSE(editor_imgui::isSupportedStaticMeshAsset(displayEntry("folder.obj", true)));
    CHECK_FALSE(editor_imgui::isSupportedStaticMeshAsset(displayEntry("texture.png", false)));
    CHECK_FALSE(editor_imgui::isSupportedStaticMeshAsset(displayEntry("unknown.bin", false)));
}

TEST_CASE("Content browser supports GLB assets as model drag sources") {
    namespace editor_imgui = delta::grfx::editor::imgui;

    CHECK(editor_imgui::isSupportedModelAsset(displayEntry("mesh.glb", false)));
    CHECK(editor_imgui::isSupportedModelAsset(displayEntry("mesh.GLB", false)));
    CHECK_FALSE(editor_imgui::isSupportedModelAsset(displayEntry("mesh.obj", false)));
    CHECK_FALSE(editor_imgui::isSupportedModelAsset(displayEntry("mesh.gltf", false)));
    CHECK_FALSE(editor_imgui::isSupportedModelAsset(displayEntry("mesh.fbx", false)));
    CHECK_FALSE(editor_imgui::isSupportedModelAsset(displayEntry("folder.glb", true)));
    CHECK_FALSE(editor_imgui::isSupportedModelAsset(displayEntry("texture.png", false)));
    CHECK_FALSE(editor_imgui::isSupportedModelAsset(displayEntry("unknown.bin", false)));
}

TEST_CASE("Content browser supports material assets as material drag sources") {
    namespace editor_imgui = delta::grfx::editor::imgui;

    CHECK(editor_imgui::isSupportedMaterialAsset(displayEntry("default.material", false)));
    CHECK(editor_imgui::isSupportedMaterialAsset(displayEntry("DEFAULT.MATERIAL", false)));
    CHECK_FALSE(editor_imgui::isSupportedMaterialAsset(displayEntry("folder.material", true)));
    CHECK_FALSE(editor_imgui::isSupportedMaterialAsset(displayEntry("mesh.obj", false)));
    CHECK_FALSE(editor_imgui::isSupportedMaterialAsset(displayEntry("material.json", false)));
}

TEST_CASE("Content browser supports image assets as texture drag sources") {
    namespace editor_imgui = delta::grfx::editor::imgui;

    CHECK(editor_imgui::isSupportedTextureAsset(displayEntry("sky_right.jpg", false)));
    CHECK(editor_imgui::isSupportedTextureAsset(displayEntry("sky_left.JPG", false)));
    CHECK(editor_imgui::isSupportedTextureAsset(displayEntry("checker.png", false)));
    CHECK(editor_imgui::isSupportedTextureAsset(displayEntry("photo.jpeg", false)));
    CHECK_FALSE(editor_imgui::isSupportedTextureAsset(displayEntry("folder.png", true)));
    CHECK_FALSE(editor_imgui::isSupportedTextureAsset(displayEntry("mesh.obj", false)));
    CHECK_FALSE(editor_imgui::isSupportedTextureAsset(displayEntry("default.material", false)));
}
