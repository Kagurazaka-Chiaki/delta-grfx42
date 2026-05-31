#include "editor/imgui/content_browser/content_browser_types.hpp"

#include "asset/asset_server.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>

namespace delta::grfx::editor::imgui {
    namespace {

        [[nodiscard]] std::string lowercaseExtension(std::string const &path) {
            std::string extension = std::filesystem::path{path}.extension().string();
            std::ranges::transform(extension, extension.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return extension;
        }

    } // namespace

    AssetDisplayType displayTypeFrom(asset::AssetDirectoryEntry const &entry) {
        if (entry.directory) {
            return AssetDisplayType::Directory;
        }

        std::string const extension = lowercaseExtension(entry.name);
        if (extension == ".slang") {
            return AssetDisplayType::Shader;
        }

        if (extension == ".png" || extension == ".jpg" || extension == ".jpeg") {
            return AssetDisplayType::Image;
        }

        if (extension == ".obj" || extension == ".gltf" || extension == ".glb" || extension == ".fbx") {
            return AssetDisplayType::Model;
        }

        if (extension == ".material") {
            return AssetDisplayType::Material;
        }

        if (extension == ".txt" || extension == ".md" || extension == ".json" || extension == ".mtl") {
            return AssetDisplayType::Text;
        }

        return AssetDisplayType::File;
    }

    char const *displayTypeLabel(AssetDisplayType type) noexcept {
        switch (type) {
            case AssetDisplayType::Directory:
                return "DIR";
            case AssetDisplayType::Shader:
                return "SHADER";
            case AssetDisplayType::Image:
                return "IMAGE";
            case AssetDisplayType::Model:
                return "MODEL";
            case AssetDisplayType::Material:
                return "MATERIAL";
            case AssetDisplayType::Text:
                return "TEXT";
            case AssetDisplayType::File:
                return "FILE";
            case AssetDisplayType::UnKnown:
                return "Unknown";
        }

        return "FILE";
    }

    bool isSupportedStaticMeshAsset(asset::AssetDirectoryEntry const &entry) {
        if (entry.directory) {
            return false;
        }

        std::string const extension = lowercaseExtension(entry.name);
        return extension == ".obj";
    }

    bool isSupportedModelAsset(asset::AssetDirectoryEntry const &entry) {
        if (entry.directory) {
            return false;
        }

        std::string const extension = lowercaseExtension(entry.name);
        return extension == ".glb";
    }

    bool isSupportedMaterialAsset(asset::AssetDirectoryEntry const &entry) {
        if (entry.directory) {
            return false;
        }

        return lowercaseExtension(entry.name) == ".material";
    }

    bool isSupportedTextureAsset(asset::AssetDirectoryEntry const &entry) {
        if (entry.directory) {
            return false;
        }

        std::string const extension = lowercaseExtension(entry.name);
        return extension == ".png" || extension == ".jpg" || extension == ".jpeg";
    }

} // namespace delta::grfx::editor::imgui
