#include "asset/texture/hdr_texture_loader.hpp"

#include "asset/asset_server.hpp"
#include "core/result.hpp"

#include <stb_image.h>

#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace delta::grfx::asset::texture {
    namespace {

        inline constexpr int kDesiredChannelCount = 3;

        [[nodiscard]] core::Error hdrTextureLoadError(std::string message) {
            char const *reason = stbi_failure_reason();
            if (reason != nullptr && reason[0] != '\0') {
                message += ": ";
                message += reason;
            }
            return core::Error{.code = core::ErrorCode::ParseError, .message = std::move(message)};
        }

    } // namespace

    HdrTextureAssetLoader::HdrTextureAssetLoader(asset::AssetServer const &asset_server) noexcept
        : asset_server_{asset_server} {
    }

    HdrTextureAssetLoadResult HdrTextureAssetLoader::load(std::string_view uri) const {
        AssetResolveResult resolve_result = asset_server_.resolveUri(uri);
        if (!core::ok(resolve_result)) {
            return core::fail(std::move(resolve_result.error()));
        }

        std::error_code error_code;
        if (!std::filesystem::exists(resolve_result->resolved_path, error_code)) {
            return core::fail(core::ErrorCode::FileNotFound, "HDR texture asset file does not exist.");
        }
        if (!std::filesystem::is_regular_file(resolve_result->resolved_path, error_code) || error_code) {
            return core::fail(core::ErrorCode::InvalidArgument, "HDR texture URI does not resolve to a regular file.");
        }
        if (!stbi_is_hdr(resolve_result->resolved_path.string().c_str())) {
            return core::fail(core::ErrorCode::UnsupportedFormat, "HDR environment texture must be an .hdr float image.");
        }

        int    width             = 0;
        int    height            = 0;
        int    source_components = 0;
        float *raw_pixels        = stbi_loadf(
            resolve_result->resolved_path.string().c_str(),
            &width,
            &height,
            &source_components,
            kDesiredChannelCount
        );
        (void) source_components;
        if (raw_pixels == nullptr) {
            return core::fail(hdrTextureLoadError("Failed to decode HDR texture asset."));
        }
        if (width <= 0 || height <= 0) {
            stbi_image_free(raw_pixels);
            return core::fail(core::ErrorCode::ParseError, "Decoded HDR texture dimensions are invalid.");
        }

        core::usize const       pixel_count = static_cast<core::usize>(width) * static_cast<core::usize>(height);
        std::vector<math::Vec3> pixels;
        pixels.reserve(pixel_count);
        for (core::usize index = 0; index < pixel_count; ++index) {
            core::usize const base = index * kDesiredChannelCount;
            pixels.push_back({raw_pixels[base + 0U], raw_pixels[base + 1U], raw_pixels[base + 2U]});
        }
        stbi_image_free(raw_pixels);

        return HdrTextureAsset{
            .uri           = std::move(resolve_result->uri),
            .resolved_path = std::move(resolve_result->resolved_path),
            .width         = width,
            .height        = height,
            .pixels        = std::move(pixels),
        };
    }

} // namespace delta::grfx::asset::texture
