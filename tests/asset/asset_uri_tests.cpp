#include "asset/asset_uri.hpp"
#include "core/hash.hpp"
#include "core/result.hpp"

#include <doctest/doctest.h>

TEST_CASE("AssetUri parses shader URIs") {
    delta::grfx::asset::AssetParseResult const result =
        delta::grfx::asset::AssetUri::parse("shader://abc.slang");

    CHECK(delta::grfx::core::ok(result));
    if (!delta::grfx::core::ok(result)) {
        return;
    }
    CHECK(result->scheme == "shader");
    CHECK(result->path == "abc.slang");
    CHECK(result->canonical_uri == "shader://abc.slang");
    CHECK(result->id.value == delta::grfx::core::hashString64("shader://abc.slang"));
    CHECK(result->id.isValid());
}

TEST_CASE("AssetScheme validates route scheme syntax") {
    using delta::grfx::asset::AssetScheme;
    using delta::grfx::core::ErrorCode;

    CHECK(delta::grfx::core::ok(AssetScheme::parse("content")));
    CHECK(delta::grfx::core::ok(AssetScheme::parse("shader_cache-1")));
    CHECK(AssetScheme::parse("").error().code == ErrorCode::InvalidArgument);
    CHECK(AssetScheme::parse("Content").error().code == ErrorCode::InvalidArgument);
    CHECK(AssetScheme::parse("shader.cache").error().code == ErrorCode::InvalidArgument);
}

TEST_CASE("AssetPath validates relative asset paths") {
    using delta::grfx::asset::AssetPath;
    using delta::grfx::core::ErrorCode;

    delta::grfx::asset::AssetPathParseResult const normalized = AssetPath::parse("models\\cube.obj");
    CHECK(delta::grfx::core::ok(normalized));
    if (!delta::grfx::core::ok(normalized)) {
        return;
    }
    CHECK(normalized->value == "models/cube.obj");

    CHECK(AssetPath::parse("").error().code == ErrorCode::InvalidArgument);
    CHECK(AssetPath::parse("/models/cube.obj").error().code == ErrorCode::InvalidArgument);
    CHECK(AssetPath::parse("C:/models/cube.obj").error().code == ErrorCode::InvalidArgument);
    CHECK(AssetPath::parse("models/./cube.obj").error().code == ErrorCode::InvalidArgument);
    CHECK(AssetPath::parse("models/../cube.obj").error().code == ErrorCode::InvalidArgument);
    CHECK(AssetPath::parse("models//cube.obj").error().code == ErrorCode::InvalidArgument);
}

TEST_CASE("AssetPath accepts empty directory root only for directory paths") {
    using delta::grfx::asset::AssetPath;
    using delta::grfx::core::ErrorCode;

    delta::grfx::asset::AssetPathParseResult const root = AssetPath::parseDirectory("");
    CHECK(delta::grfx::core::ok(root));
    if (!delta::grfx::core::ok(root)) {
        return;
    }
    CHECK(root->value.empty());

    delta::grfx::asset::AssetPathParseResult const nested = AssetPath::parseDirectory("models\\characters");
    CHECK(delta::grfx::core::ok(nested));
    if (!delta::grfx::core::ok(nested)) {
        return;
    }
    CHECK(nested->value == "models/characters");

    CHECK(AssetPath::parseDirectory(".").error().code == ErrorCode::InvalidArgument);
    CHECK(AssetPath::parseDirectory("..").error().code == ErrorCode::InvalidArgument);
    CHECK(AssetPath::parseDirectory("models//characters").error().code == ErrorCode::InvalidArgument);
}
