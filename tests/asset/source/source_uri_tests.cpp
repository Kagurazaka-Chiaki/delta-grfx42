#include "asset/source/asset_source_id.hpp"
#include "asset/source/source_range.hpp"
#include "asset/source/source_uri.hpp"

#include <doctest/doctest.h>

TEST_CASE("Source URI records canonical source identity") {
    delta::grfx::asset::source::SourceUri const uri =
        delta::grfx::asset::source::sourceUri("content://models/Box.glb");

    CHECK(delta::grfx::asset::source::isValid(uri));
    CHECK(uri.canonical_uri == "content://models/Box.glb");
}

TEST_CASE("AssetSourceId is stable for a canonical URI") {
    delta::grfx::asset::source::AssetSourceId const first =
        delta::grfx::asset::source::assetSourceId("content://models/Box.glb");
    delta::grfx::asset::source::AssetSourceId const second =
        delta::grfx::asset::source::assetSourceId("content://models/Box.glb");

    CHECK(delta::grfx::asset::source::isValid(first));
    CHECK(first == second);
}

TEST_CASE("SourceRange can start as path-only provenance") {
    delta::grfx::asset::source::SourceRange const range{.source_path = "/nodes/0"};

    CHECK(range.source_path == "/nodes/0");
    CHECK_FALSE(delta::grfx::asset::source::hasByteRange(range));
}
