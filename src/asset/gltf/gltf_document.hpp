#ifndef DELTA_GRFX_ASSET_GLTF_GLTF_DOCUMENT_HPP
#define DELTA_GRFX_ASSET_GLTF_GLTF_DOCUMENT_HPP

#include "asset/source/source_uri.hpp"
#include "core/result.hpp"

#include <filesystem>
#include <memory>
#include <string>

namespace tinygltf {
    class Model;
}

namespace delta::grfx::asset::gltf {

    class GltfDocument {
      public:
        GltfDocument();
        GltfDocument(GltfDocument &&) noexcept;
        GltfDocument &operator=(GltfDocument &&) noexcept;
        GltfDocument(GltfDocument const &)            = delete;
        GltfDocument &operator=(GltfDocument const &) = delete;
        ~GltfDocument();

        [[nodiscard]] tinygltf::Model const          &raw() const noexcept;
        [[nodiscard]] asset::source::SourceUri const &sourceUri() const noexcept;
        [[nodiscard]] std::string const              &warning() const noexcept;
        [[nodiscard]] std::string const              &error() const noexcept;

      private:
        friend core::Result<GltfDocument> loadGltfDocument(
            std::filesystem::path const &path,
            std::string                  source_canonical_uri
        );

        std::unique_ptr<tinygltf::Model> model_;
        asset::source::SourceUri         source_uri_;
        std::string                      warning_;
        std::string                      error_;
    };

    [[nodiscard]] core::Result<GltfDocument> loadGltfDocument(
        std::filesystem::path const &path,
        std::string                  source_canonical_uri
    );

} // namespace delta::grfx::asset::gltf

#endif // DELTA_GRFX_ASSET_GLTF_GLTF_DOCUMENT_HPP
