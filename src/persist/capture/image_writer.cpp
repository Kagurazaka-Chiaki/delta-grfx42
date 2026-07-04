#include "persist/capture/image_writer.hpp"

#include "core/result.hpp"

#include <stb_image_write.h>

#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include "color/encoding.hpp"
#include "color/packed.hpp"

namespace delta::grfx::persist::capture {
    namespace {

        [[nodiscard]] core::Status ensureParentDirectory(std::filesystem::path const &path) {
            std::filesystem::path const parent = path.parent_path();
            if (parent.empty()) {
                return {};
            }

            std::error_code error_code;
            std::filesystem::create_directories(parent, error_code);
            if (error_code) {
                return core::fail(
                    core::ErrorCode::IoError,
                    "Failed to create output directory: " + error_code.message()
                );
            }
            return {};
        }

        [[nodiscard]] std::vector<core::u8> srgbPngPixels(Rgba8ImageWriteDesc const &image) {
            if (image.encoding.transfer == color::TransferFunction::Srgb) {
                return {};
            }

            std::vector<core::u8> pixels(image.pixels_rgba8.begin(), image.pixels_rgba8.end());
            for (core::usize index = 0; index + 2U < pixels.size(); index += 4U) {
                pixels[index] = color::normalizedToU8(
                    color::srgb::encodeChannelSaturate(color::u8ToNormalized(pixels[index]))
                );
                pixels[index + 1U] = color::normalizedToU8(
                    color::srgb::encodeChannelSaturate(color::u8ToNormalized(pixels[index + 1U]))
                );
                pixels[index + 2U] = color::normalizedToU8(
                    color::srgb::encodeChannelSaturate(color::u8ToNormalized(pixels[index + 2U]))
                );
            }
            return pixels;
        }

    } // namespace

    core::Status writePng(std::filesystem::path const &path, Rgba8ImageWriteDesc const &image) {
        core::Status const directory_status = ensureParentDirectory(path);
        if (!core::ok(directory_status)) {
            return core::fail(directory_status.error());
        }

        if (image.width <= 0 || image.height <= 0 || image.pixels_rgba8.empty()) {
            return core::fail(core::ErrorCode::InvalidArgument, "PNG readback is empty.");
        }
        core::usize const expected_size = static_cast<core::usize>(image.width) *
                                          static_cast<core::usize>(image.height) * 4U;
        if (image.pixels_rgba8.size() != expected_size) {
            return core::fail(core::ErrorCode::InvalidArgument, "PNG readback size does not match extent.");
        }

        std::string const           output_path      = path.string();
        std::vector<core::u8> const converted_pixels = srgbPngPixels(image);
        core::u8 const             *pixels           = converted_pixels.empty() ? image.pixels_rgba8.data() : converted_pixels.data();
        int const                   result           = stbi_write_png(
            output_path.c_str(),
            image.width,
            image.height,
            4,
            pixels,
            image.width * 4
        );
        if (result == 0) {
            return core::fail(core::ErrorCode::IoError, "Failed to write PNG file: " + output_path);
        }

        return {};
    }

} // namespace delta::grfx::persist::capture
