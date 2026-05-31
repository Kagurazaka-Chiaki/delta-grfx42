#include "asset/asset_server.hpp"
#include "core/hash.hpp"
#include "core/result.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string_view>
#include <vector>

namespace {

    [[nodiscard]] std::filesystem::path normalizedAbsolutePath(std::filesystem::path const &path) {
        return std::filesystem::absolute(path).lexically_normal();
    }

    [[nodiscard]] std::filesystem::path testContentRoot() {
        return std::filesystem::temp_directory_path() / "delta_grfx_asset_server_directory_tests";
    }

    [[nodiscard]] auto findEntry(
        std::vector<delta::grfx::asset::AssetDirectoryEntry> const &entries,
        std::string_view                                            name
    ) {
        return std::ranges::find_if(entries, [name](delta::grfx::asset::AssetDirectoryEntry const &entry) {
            return entry.name == name;
        });
    }

} // namespace

TEST_CASE("AssetServer lists mounted asset directories") {
    std::filesystem::path const root = testContentRoot();
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root / "z_dir");
    std::filesystem::create_directories(root / "a_dir");
    {
        std::ofstream output{root / "b_file.txt", std::ios::out | std::ios::binary};
        output << "asset";
    }

    delta::grfx::asset::AssetServer server;
    CHECK(delta::grfx::core::ok(server.mountScheme("content", root)));

    delta::grfx::asset::AssetDirectoryListResult const result = server.listDirectory("content");

    CHECK(delta::grfx::core::ok(result));
    if (!delta::grfx::core::ok(result)) {
        std::filesystem::remove_all(root);
        return;
    }
    CHECK(result->scheme == "content");
    CHECK(result->relative_path.empty());
    CHECK(result->root == normalizedAbsolutePath(root));
    CHECK(result->entries.size() == 3);

    if (result->entries.size() == 3) {
        CHECK(result->entries[0].name == "a_dir");
        CHECK(result->entries[0].directory);
        CHECK(result->entries[1].name == "z_dir");
        CHECK(result->entries[1].directory);
        CHECK(result->entries[2].name == "b_file.txt");
        CHECK(!result->entries[2].directory);
    }

    auto const file_entry = findEntry(result->entries, "b_file.txt");
    if (file_entry != result->entries.end()) {
        CHECK(file_entry->relative_path == "b_file.txt");
        CHECK(file_entry->uri == "content://b_file.txt");
        CHECK(file_entry->id.value == delta::grfx::core::hashString64("content://b_file.txt"));
        CHECK(file_entry->size_bytes == 5);
    }

    std::filesystem::remove_all(root);
}

TEST_CASE("AssetServer lists nested asset directories") {
    std::filesystem::path const root = testContentRoot();
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root / "sub");
    {
        std::ofstream output{root / "sub" / "file.ext", std::ios::out | std::ios::binary};
        output << "nested";
    }

    delta::grfx::asset::AssetServer server;
    CHECK(delta::grfx::core::ok(server.mountScheme("content", root)));

    delta::grfx::asset::AssetDirectoryListResult const result = server.listDirectory("content", "sub");

    CHECK(delta::grfx::core::ok(result));
    if (!delta::grfx::core::ok(result)) {
        std::filesystem::remove_all(root);
        return;
    }
    CHECK(result->relative_path == "sub");
    CHECK(result->entries.size() == 1);

    if (!result->entries.empty()) {
        delta::grfx::asset::AssetDirectoryEntry const &entry = result->entries.front();
        CHECK(entry.name == "file.ext");
        CHECK(entry.relative_path == "sub/file.ext");
        CHECK(entry.uri == "content://sub/file.ext");
        CHECK(entry.id.value == delta::grfx::core::hashString64("content://sub/file.ext"));
        CHECK(!entry.directory);
    }

    std::filesystem::remove_all(root);
}

TEST_CASE("AssetServer lists empty directories") {
    std::filesystem::path const root = testContentRoot();
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root / "empty");

    delta::grfx::asset::AssetServer server;
    CHECK(delta::grfx::core::ok(server.mountScheme("content", root)));

    delta::grfx::asset::AssetDirectoryListResult const result = server.listDirectory("content", "empty");

    CHECK(delta::grfx::core::ok(result));
    if (!delta::grfx::core::ok(result)) {
        std::filesystem::remove_all(root);
        return;
    }
    CHECK(result->relative_path == "empty");
    CHECK(result->entries.empty());

    std::filesystem::remove_all(root);
}

TEST_CASE("AssetServer rejects invalid directory list requests") {
    delta::grfx::asset::AssetServer server;
    CHECK(delta::grfx::core::ok(server.mountScheme("content", testContentRoot())));

    CHECK(server.listDirectory("content", "../x").error().code == delta::grfx::core::ErrorCode::InvalidArgument);
    CHECK(server.listDirectory("content", "C:/x").error().code == delta::grfx::core::ErrorCode::InvalidArgument);
    CHECK(server.listDirectory("content", ".").error().code == delta::grfx::core::ErrorCode::InvalidArgument);
    CHECK(server.listDirectory("content", "..").error().code == delta::grfx::core::ErrorCode::InvalidArgument);
    CHECK(server.listDirectory("unknown").error().code == delta::grfx::core::ErrorCode::InvalidArgument);
}
