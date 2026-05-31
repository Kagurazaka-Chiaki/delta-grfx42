#include "asset/gltf/gltf_document.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>

#define TINYGLTF_NOEXCEPTION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include <tiny_gltf.h>

namespace delta::grfx::asset::gltf {
    namespace {

        [[nodiscard]] std::string lowercaseExtension(std::filesystem::path const &path) {
            std::string extension = path.extension().string();
            std::ranges::transform(extension, extension.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return extension;
        }

        bool loadImageDataAsRawBytes(
            tinygltf::Image     *image,
            int                  image_index,
            std::string         *error,
            std::string         *warning,
            int                  required_width,
            int                  required_height,
            unsigned char const *bytes,
            int                  size,
            void                *user_data
        ) {
            (void) image_index;
            (void) warning;
            (void) required_width;
            (void) required_height;
            (void) user_data;

            if (image == nullptr || bytes == nullptr || size < 0) {
                if (error != nullptr) {
                    *error += "Invalid GLB image payload.\n";
                }
                return false;
            }

            image->as_is = true;
            image->image.assign(bytes, bytes + size);
            return true;
        }

    } // namespace

    GltfDocument::GltfDocument()
        : model_{std::make_unique<tinygltf::Model>()} {
    }

    GltfDocument::GltfDocument(GltfDocument &&) noexcept            = default;
    GltfDocument &GltfDocument::operator=(GltfDocument &&) noexcept = default;
    GltfDocument::~GltfDocument()                                   = default;

    tinygltf::Model const &GltfDocument::raw() const noexcept {
        return *model_;
    }

    asset::source::SourceUri const &GltfDocument::sourceUri() const noexcept {
        return source_uri_;
    }

    std::string const &GltfDocument::warning() const noexcept {
        return warning_;
    }

    std::string const &GltfDocument::error() const noexcept {
        return error_;
    }

    core::Result<GltfDocument> loadGltfDocument(std::filesystem::path const &path, std::string source_canonical_uri) {
        if (lowercaseExtension(path) != ".glb") {
            return core::fail(core::ErrorCode::UnsupportedFormat, "Only GLB documents are supported by v19a.");
        }

        std::error_code error_code;
        if (!std::filesystem::exists(path, error_code)) {
            return core::fail(core::ErrorCode::FileNotFound, "GLB document file does not exist.");
        }
        if (!std::filesystem::is_regular_file(path, error_code) || error_code) {
            return core::fail(core::ErrorCode::InvalidArgument, "GLB document path does not resolve to a regular file.");
        }

        GltfDocument document;
        document.source_uri_ = asset::source::sourceUri(std::move(source_canonical_uri), path);

        tinygltf::TinyGLTF loader;
        loader.SetImageLoader(loadImageDataAsRawBytes, nullptr);

        bool const loaded = loader.LoadBinaryFromFile(
            document.model_.get(),
            &document.error_,
            &document.warning_,
            path.string()
        );
        if (!loaded) {
            return core::fail(core::ErrorCode::ParseError, document.error_.empty() ? "Failed to load GLB document." : document.error_);
        }

        return std::move(document);
    }

} // namespace delta::grfx::asset::gltf
