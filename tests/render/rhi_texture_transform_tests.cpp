#include "rhi/texture_transform.hpp"

#include <doctest/doctest.h>

#include <vector>

namespace delta::grfx::rhi {
    namespace {

        [[nodiscard]] std::vector<core::u8> imagePixels(std::vector<core::u8> values) {
            std::vector<core::u8> pixels;
            pixels.reserve(values.size() * 4U);
            for (core::u8 value: values) {
                pixels.push_back(value);
                pixels.push_back(0);
                pixels.push_back(0);
                pixels.push_back(255);
            }
            return pixels;
        }

        [[nodiscard]] std::vector<core::u8> redValuesFromUpload(TextureUploadPixels const &pixels) {
            auto const           *data  = static_cast<core::u8 const *>(pixels.data());
            core::usize const     count = static_cast<core::usize>(pixels.width) * static_cast<core::usize>(pixels.height);
            std::vector<core::u8> values;
            values.reserve(count);
            for (core::usize index = 0; index < count; ++index) {
                values.push_back(data[index * 4U]);
            }
            return values;
        }

        [[nodiscard]] TextureUploadPixels transformed(TextureD4Transform transform) {
            static std::vector<core::u8> const source = imagePixels({
                1,
                2,
                3,
                4,
                5,
                6,
            });
            return transformedTextureUploadPixels(source.data(), 3, 2, transform);
        }

        TEST_CASE("texture D4 identity preserves source pixels without storage") {
            std::vector<core::u8> const source = imagePixels({
                1,
                2,
                3,
                4,
                5,
                6,
            });

            TextureUploadPixels const pixels = transformedTextureUploadPixels(
                source.data(),
                3,
                2,
                TextureD4Transform::Identity
            );

            CHECK(pixels.data() == source.data());
            CHECK(pixels.width == 3);
            CHECK(pixels.height == 2);
            CHECK(pixels.storage.empty());
        }

        TEST_CASE("texture D4 transform rotates clockwise by 90 degrees") {
            TextureUploadPixels const pixels = transformed(TextureD4Transform::RotateCw090);

            CHECK(pixels.width == 2);
            CHECK(pixels.height == 3);
            CHECK(redValuesFromUpload(pixels) == std::vector<core::u8>{4, 1, 5, 2, 6, 3});
        }

        TEST_CASE("texture D4 transform rotates clockwise by 180 degrees") {
            TextureUploadPixels const pixels = transformed(TextureD4Transform::RotateCw180);

            CHECK(pixels.width == 3);
            CHECK(pixels.height == 2);
            CHECK(redValuesFromUpload(pixels) == std::vector<core::u8>{6, 5, 4, 3, 2, 1});
        }

        TEST_CASE("texture D4 transform rotates clockwise by 270 degrees") {
            TextureUploadPixels const pixels = transformed(TextureD4Transform::RotateCw270);

            CHECK(pixels.width == 2);
            CHECK(pixels.height == 3);
            CHECK(redValuesFromUpload(pixels) == std::vector<core::u8>{3, 6, 2, 5, 1, 4});
        }

        TEST_CASE("texture D4 transform mirrors across x axis") {
            TextureUploadPixels const pixels = transformed(TextureD4Transform::MirrorAxisX);

            CHECK(pixels.width == 3);
            CHECK(pixels.height == 2);
            CHECK(redValuesFromUpload(pixels) == std::vector<core::u8>{4, 5, 6, 1, 2, 3});
        }

        TEST_CASE("texture D4 transform mirrors across y axis") {
            TextureUploadPixels const pixels = transformed(TextureD4Transform::MirrorAxisY);

            CHECK(pixels.width == 3);
            CHECK(pixels.height == 2);
            CHECK(redValuesFromUpload(pixels) == std::vector<core::u8>{3, 2, 1, 6, 5, 4});
        }

        TEST_CASE("texture D4 transform mirrors across main diagonal") {
            TextureUploadPixels const pixels = transformed(TextureD4Transform::MirrorMainD);

            CHECK(pixels.width == 2);
            CHECK(pixels.height == 3);
            CHECK(redValuesFromUpload(pixels) == std::vector<core::u8>{1, 4, 2, 5, 3, 6});
        }

        TEST_CASE("texture D4 transform mirrors across anti diagonal") {
            TextureUploadPixels const pixels = transformed(TextureD4Transform::MirrorAntiD);

            CHECK(pixels.width == 2);
            CHECK(pixels.height == 3);
            CHECK(redValuesFromUpload(pixels) == std::vector<core::u8>{6, 3, 5, 2, 4, 1});
        }

        TEST_CASE("texture D4 rotate 180 matches mirror x followed by mirror y") {
            std::vector<core::u8> const source = imagePixels({
                1,
                2,
                3,
                4,
                5,
                6,
            });

            TextureUploadPixels const mirror_x = transformedTextureUploadPixels(
                source.data(),
                3,
                2,
                TextureD4Transform::MirrorAxisX
            );
            TextureUploadPixels const mirror_x_then_y = transformedTextureUploadPixels(
                mirror_x.storage.data(),
                mirror_x.width,
                mirror_x.height,
                TextureD4Transform::MirrorAxisY
            );
            TextureUploadPixels const rotate_180 = transformedTextureUploadPixels(
                source.data(),
                3,
                2,
                TextureD4Transform::RotateCw180
            );

            CHECK(redValuesFromUpload(rotate_180) == redValuesFromUpload(mirror_x_then_y));
        }

    } // namespace
} // namespace delta::grfx::rhi
