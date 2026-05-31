#include "asset/asset_server.hpp"
#include "asset/builtin/catalog.hpp"
#include "core/hash.hpp"
#include "core/result.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <ios>
#include <string>

namespace {

    [[nodiscard]] std::filesystem::path normalizedAbsolutePath(std::filesystem::path const &path) {
        return std::filesystem::absolute(path).lexically_normal();
    }

    [[nodiscard]] std::filesystem::path testContentRoot() {
        return std::filesystem::temp_directory_path() / "delta_grfx_asset_server_tests";
    }

} // namespace

TEST_CASE("AssetServer loads builtin shader text assets through virtual provider") {
    delta::grfx::asset::AssetServer server;

    delta::grfx::asset::AssetTextLoadResult const shader =
        server.loadTextAsset(delta::grfx::asset::builtin::kPrimitiveShaderUri);

    CHECK(delta::grfx::core::ok(shader));
    if (!delta::grfx::core::ok(shader)) {
        return;
    }
    CHECK(shader->uri.canonical_uri == std::string{delta::grfx::asset::builtin::kPrimitiveShaderUri});
    CHECK(shader->resolved_path.empty());
    CHECK(shader->text.find("ViewUniformBlock") != std::string::npos);
    CHECK(shader->text.find("void main()") != std::string::npos);
    CHECK(shader->text.find("material_base_color") != std::string::npos);
}

TEST_CASE("AssetServer reports unknown builtin text assets") {
    delta::grfx::asset::AssetServer server;

    delta::grfx::asset::AssetTextLoadResult const missing = server.loadTextAsset("builtin://shaders/missing.glsl");

    CHECK_FALSE(delta::grfx::core::ok(missing));
    if (!delta::grfx::core::ok(missing)) {
        CHECK(missing.error().code == delta::grfx::core::ErrorCode::FileNotFound);
        CHECK(!missing.error().message.empty());
    }
}

TEST_CASE("AssetServer resolves content URIs under mounted roots") {
    std::filesystem::path const root = testContentRoot();

    delta::grfx::asset::AssetServer server;
    CHECK(delta::grfx::core::ok(server.mountScheme("content", root)));

    delta::grfx::asset::AssetRouteResult const route = server.routeRoot("content");
    CHECK(delta::grfx::core::ok(route));
    if (!delta::grfx::core::ok(route)) {
        return;
    }
    CHECK(route->root == normalizedAbsolutePath(root));

    delta::grfx::asset::AssetResolveResult const result = server.resolveUri("content://textures/checker.png");

    CHECK(delta::grfx::core::ok(result));
    if (!delta::grfx::core::ok(result)) {
        return;
    }
    CHECK(result->uri.canonical_uri == "content://textures/checker.png");
    CHECK(result->resolved_path == normalizedAbsolutePath(root / "textures/checker.png"));
}

TEST_CASE("AssetServer creates stable URI hash asset ids") {
    delta::grfx::asset::AssetServer server;

    delta::grfx::asset::AssetParseResult const first  = server.assetIdFor("shader://common/view.glsl");
    delta::grfx::asset::AssetParseResult const second = server.assetIdFor("shader://common/view.glsl");
    delta::grfx::asset::AssetParseResult const other  = server.assetIdFor("shader://common/material.glsl");
    delta::grfx::asset::AssetParseResult const builtin =
        server.assetIdFor(delta::grfx::asset::builtin::kCubeMeshUri);

    CHECK(delta::grfx::core::ok(first));
    CHECK(delta::grfx::core::ok(second));
    CHECK(delta::grfx::core::ok(other));
    CHECK(delta::grfx::core::ok(builtin));
    if (!delta::grfx::core::ok(first) || !delta::grfx::core::ok(second) || !delta::grfx::core::ok(other) ||
        !delta::grfx::core::ok(builtin)) {
        return;
    }
    CHECK(first->id == second->id);
    CHECK(first->id != other->id);
    CHECK(builtin->id.value == delta::grfx::core::hashString64(delta::grfx::asset::builtin::kCubeMeshUri));
}

TEST_CASE("AssetServer rejects invalid or unmounted URIs") {
    delta::grfx::asset::AssetServer server;
    CHECK(delta::grfx::core::ok(server.mountScheme("shader", testContentRoot() / "shaders")));

    CHECK(server.parseUri("shader://../x.glsl").error().code == delta::grfx::core::ErrorCode::InvalidArgument);
    CHECK(server.parseUri("shader://C:/x.glsl").error().code == delta::grfx::core::ErrorCode::InvalidArgument);
    CHECK(server.parseUri("shader://").error().code == delta::grfx::core::ErrorCode::InvalidArgument);
    CHECK(server.resolveUri("unknown://x").error().code == delta::grfx::core::ErrorCode::InvalidArgument);
    CHECK(
        server.resolveUri(delta::grfx::asset::builtin::kPrimitiveShaderUri).error().code ==
        delta::grfx::core::ErrorCode::InvalidArgument
    );
}

TEST_CASE("AssetServer loads text assets and reports missing files") {
    std::filesystem::path const root = testContentRoot();
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root / "shaders");

    std::filesystem::path const shader_path = root / "shaders" / "abc.glsl";
    {
        std::ofstream output{shader_path, std::ios::out | std::ios::binary};
        output << "#version 450 core\nvoid main() {}\n";
    }

    delta::grfx::asset::AssetServer server;
    CHECK(delta::grfx::core::ok(server.mountScheme("shader", root / "shaders")));

    delta::grfx::asset::AssetTextLoadResult const loaded = server.loadTextAsset("shader://abc.glsl");
    CHECK(delta::grfx::core::ok(loaded));
    if (!delta::grfx::core::ok(loaded)) {
        std::filesystem::remove_all(root);
        return;
    }
    CHECK(loaded->resolved_path == normalizedAbsolutePath(shader_path));
    CHECK(loaded->text == "#version 450 core\nvoid main() {}\n");

    delta::grfx::asset::AssetTextLoadResult const missing = server.loadTextAsset("shader://missing.glsl");
    CHECK_FALSE(delta::grfx::core::ok(missing));
    if (!delta::grfx::core::ok(missing)) {
        CHECK(missing.error().code == delta::grfx::core::ErrorCode::FileNotFound);
        CHECK(!missing.error().message.empty());
    }

    std::filesystem::remove_all(root);
}
