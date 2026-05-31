#include "asset/texture/texture_loader.hpp"

#include "asset/asset_server.hpp"
#include "asset/asset_uri.hpp"
#include "asset/texture/texture_asset.hpp"
#include "core/result.hpp"
#include "core/types.hpp"

#include <stb_image.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#define TINYGLTF_NOEXCEPTION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include <tiny_gltf.h>

namespace delta::grfx::asset::texture {
    namespace {

        inline constexpr int              kDesiredChannelCount    = 4;
        inline constexpr std::string_view kGlbImageFragmentPrefix = "image=";

        struct GlbImageTextureUri {
            std::string canonical_uri;
            std::string container_uri;
            core::usize image_index = 0;
        };

        [[nodiscard]] core::Error textureLoadError(std::string message) {
            char const *reason = stbi_failure_reason();
            if (reason != nullptr && reason[0] != '\0') {
                message += ": ";
                message += reason;
            }
            return core::Error{.code = core::ErrorCode::ParseError, .message = std::move(message)};
        }

        void flipRowsVertically(std::vector<core::u8> &pixels, int width, int height) {
            core::usize const     row_size = static_cast<core::usize>(width) * static_cast<core::usize>(kDesiredChannelCount);
            std::vector<core::u8> row_buffer(row_size);
            for (int y = 0; y < height / 2; ++y) {
                core::usize const top_offset    = static_cast<core::usize>(y) * row_size;
                core::usize const bottom_offset = static_cast<core::usize>(height - 1 - y) * row_size;

                std::copy_n(pixels.data() + top_offset, row_size, row_buffer.data());
                std::copy_n(pixels.data() + bottom_offset, row_size, pixels.data() + top_offset);
                std::copy_n(row_buffer.data(), row_size, pixels.data() + bottom_offset);
            }
        }

        [[nodiscard]] std::string lowercaseExtension(std::filesystem::path const &path) {
            std::string extension = path.extension().string();
            std::ranges::transform(extension, extension.begin(), [](unsigned char character) {
                return static_cast<char>(std::tolower(character));
            });
            return extension;
        }

        [[nodiscard]] bool loadImageDataAsRawBytes(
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

        [[nodiscard]] std::optional<core::Result<GlbImageTextureUri>> parseGlbImageTextureUri(std::string_view uri) {
            std::size_t const fragment_index = uri.find('#');
            if (fragment_index == std::string_view::npos) {
                return std::nullopt;
            }

            std::string_view const fragment = uri.substr(fragment_index + 1U);
            if (!fragment.starts_with(kGlbImageFragmentPrefix)) {
                return core::fail(core::ErrorCode::InvalidArgument, "Texture URI fragment must use '#image=N'.");
            }

            std::string_view const image_index_text = fragment.substr(kGlbImageFragmentPrefix.size());
            if (image_index_text.empty()) {
                return core::fail(core::ErrorCode::InvalidArgument, "GLB image texture URI has no image index.");
            }

            core::usize image_index = 0;
            auto const  parse_result =
                std::from_chars(image_index_text.data(), image_index_text.data() + image_index_text.size(), image_index);
            if (parse_result.ec != std::errc{} || parse_result.ptr != image_index_text.data() + image_index_text.size()) {
                return core::fail(core::ErrorCode::InvalidArgument, "GLB image texture URI image index is invalid.");
            }

            return core::Result<GlbImageTextureUri>{
                GlbImageTextureUri{
                                   .canonical_uri = std::string{uri},
                                   .container_uri = std::string{uri.substr(0, fragment_index)},
                                   .image_index   = image_index,
                                   }
            };
        }

        [[nodiscard]] core::Result<std::vector<core::u8>> decodeTextureBytes(
            unsigned char const *encoded_bytes,
            int                  encoded_size,
            int                 &width,
            int                 &height
        ) {
            int      source_components = 0;
            stbi_uc *raw_pixels        = stbi_load_from_memory(
                encoded_bytes,
                encoded_size,
                &width,
                &height,
                &source_components,
                kDesiredChannelCount
            );
            (void) source_components;
            if (raw_pixels == nullptr) {
                return core::fail(textureLoadError("Failed to decode texture asset."));
            }
            if (width <= 0 || height <= 0) {
                stbi_image_free(raw_pixels);
                return core::fail(core::ErrorCode::ParseError, "Decoded texture dimensions are invalid.");
            }

            core::usize const     pixel_count = static_cast<core::usize>(width) * static_cast<core::usize>(height) *
                                                static_cast<core::usize>(kDesiredChannelCount);
            std::vector<core::u8> pixels(raw_pixels, raw_pixels + pixel_count);
            stbi_image_free(raw_pixels);
            return pixels;
        }

    } // namespace

    TextureAssetLoader::TextureAssetLoader(asset::AssetServer const &asset_server) noexcept
        : asset_server_{asset_server} {
    }

    TextureAssetLoadResult TextureAssetLoader::load(TextureAssetRef const &texture) const {
        return load(texture.canonical_uri, TextureAssetLoadOptions{.desired_v_origin = texture.v_origin});
    }

    TextureAssetLoadResult TextureAssetLoader::load(std::string_view uri) const {
        return load(uri, TextureAssetLoadOptions{});
    }

    TextureAssetLoadResult TextureAssetLoader::load(
        std::string_view        uri,
        TextureAssetLoadOptions options
    ) const {
        std::optional<core::Result<GlbImageTextureUri>> const glb_image_uri = parseGlbImageTextureUri(uri);
        if (glb_image_uri.has_value() && core::ok(*glb_image_uri)) {
            GlbImageTextureUri const &glb_image_texture    = **glb_image_uri;
            AssetParseResult          virtual_parse_result = asset_server_.parseUri(glb_image_texture.canonical_uri);
            if (!core::ok(virtual_parse_result)) {
                return core::fail(std::move(virtual_parse_result.error()));
            }

            asset::AssetResolveResult resolve_result = asset_server_.resolveUri(glb_image_texture.container_uri);
            if (!core::ok(resolve_result)) {
                return core::fail(std::move(resolve_result.error()));
            }

            std::error_code error_code;
            if (!std::filesystem::exists(resolve_result->resolved_path, error_code)) {
                return core::fail(core::ErrorCode::FileNotFound, "GLB texture container file does not exist.");
            }
            if (!std::filesystem::is_regular_file(resolve_result->resolved_path, error_code) || error_code) {
                return core::fail(
                    core::ErrorCode::InvalidArgument,
                    "GLB texture container URI does not resolve to a regular file."
                );
            }
            if (lowercaseExtension(resolve_result->resolved_path) != ".glb") {
                return core::fail(core::ErrorCode::UnsupportedFormat, "GLB image texture URI must reference a .glb container.");
            }

            tinygltf::TinyGLTF loader;
            loader.SetImagesAsIs(true);
            loader.SetImageLoader(loadImageDataAsRawBytes, nullptr);

            tinygltf::Model model;
            std::string     error;
            std::string     warning;
            bool const      loaded = loader.LoadBinaryFromFile(&model, &error, &warning, resolve_result->resolved_path.string());
            if (!loaded) {
                std::string message = error.empty() ? "Failed to load GLB texture container." : error;
                if (!warning.empty()) {
                    message += " Warning: " + warning;
                }
                return core::fail(core::ErrorCode::IoError, std::move(message));
            }

            if (glb_image_texture.image_index >= model.images.size()) {
                return core::fail(core::ErrorCode::InvalidArgument, "GLB image texture URI references an invalid image index.");
            }

            tinygltf::Image const &image = model.images[glb_image_texture.image_index];
            if (image.image.empty()) {
                return core::fail(core::ErrorCode::ParseError, "GLB image texture payload is empty.");
            }

            int                                 width  = 0;
            int                                 height = 0;
            core::Result<std::vector<core::u8>> pixels = decodeTextureBytes(
                image.image.data(),
                static_cast<int>(image.image.size()),
                width,
                height
            );
            if (!core::ok(pixels)) {
                return core::fail(std::move(pixels.error()));
            }
            if (coordinate::shouldFlipDecodedRows(coordinate::TextureVOrigin::Top, options.desired_v_origin)) {
                flipRowsVertically(*pixels, width, height);
            }

            return TextureAsset{
                .uri           = std::move(*virtual_parse_result),
                .resolved_path = std::move(resolve_result->resolved_path),
                .width         = width,
                .height        = height,
                .format        = ::delta::grfx::image::PixelFormat::R8G8B8A8Srgb,
                .pixels        = std::move(*pixels),
            };
        }
        if (glb_image_uri.has_value()) {
            return core::fail((*glb_image_uri).error());
        }

        asset::AssetResolveResult resolve_result = asset_server_.resolveUri(uri);
        if (!core::ok(resolve_result)) {
            return core::fail(std::move(resolve_result.error()));
        }

        std::error_code error_code;
        if (!std::filesystem::exists(resolve_result->resolved_path, error_code)) {
            return core::fail(core::ErrorCode::FileNotFound, "Texture asset file does not exist.");
        }

        if (!std::filesystem::is_regular_file(resolve_result->resolved_path, error_code) || error_code) {
            return core::fail(
                core::ErrorCode::InvalidArgument,
                "Texture asset URI does not resolve to a regular file."
            );
        }

        int      width             = 0;
        int      height            = 0;
        int      source_components = 0;
        stbi_uc *raw_pixels        = stbi_load(
            resolve_result->resolved_path.string().c_str(),
            &width,
            &height,
            &source_components,
            kDesiredChannelCount
        );
        (void) source_components;
        if (raw_pixels == nullptr) {
            return core::fail(textureLoadError("Failed to decode texture asset."));
        }
        if (width <= 0 || height <= 0) {
            stbi_image_free(raw_pixels);
            return core::fail(core::ErrorCode::ParseError, "Decoded texture dimensions are invalid.");
        }

        core::usize const     pixel_count = static_cast<core::usize>(width) * static_cast<core::usize>(height) *
                                            static_cast<core::usize>(kDesiredChannelCount);
        std::vector<core::u8> pixels(raw_pixels, raw_pixels + pixel_count);
        stbi_image_free(raw_pixels);
        if (coordinate::shouldFlipDecodedRows(coordinate::TextureVOrigin::Top, options.desired_v_origin)) {
            flipRowsVertically(pixels, width, height);
        }

        return TextureAsset{
            .uri           = std::move(resolve_result->uri),
            .resolved_path = std::move(resolve_result->resolved_path),
            .width         = width,
            .height        = height,
            .format        = ::delta::grfx::image::PixelFormat::R8G8B8A8Srgb,
            .pixels        = std::move(pixels),
        };
    }

} // namespace delta::grfx::asset::texture
