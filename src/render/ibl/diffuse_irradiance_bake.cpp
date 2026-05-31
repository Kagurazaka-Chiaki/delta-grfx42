#include "render/ibl/diffuse_irradiance_bake.hpp"

#include "math/scalar/scalar.hpp"
#include "math/vector/vec_ops.hpp"
#include "render/ibl/cubemap_math.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] std::size_t texelIndex(core::u32 x, core::u32 y, core::u32 size) noexcept {
            return static_cast<std::size_t>(y) * static_cast<std::size_t>(size) + static_cast<std::size_t>(x);
        }

        struct CubemapSampleLocation {
            CubemapFace  face = CubemapFace::PositiveX;
            math::Scalar u    = 0.0F;
            math::Scalar v    = 0.0F;
        };

        [[nodiscard]] CubemapSampleLocation cubemapSampleLocation(math::Vec3 direction) noexcept {
            math::Vec3 const   normalized = math::normalized(direction);
            math::Scalar const abs_x      = math::abs(normalized.x);
            math::Scalar const abs_y      = math::abs(normalized.y);
            math::Scalar const abs_z      = math::abs(normalized.z);

            if (abs_x >= abs_y && abs_x >= abs_z) {
                if (normalized.x >= 0.0F) {
                    return {
                        .face = CubemapFace::PositiveX,
                        .u    = -normalized.z / abs_x,
                        .v    = -normalized.y / abs_x,
                    };
                }
                return {
                    .face = CubemapFace::NegativeX,
                    .u    = normalized.z / abs_x,
                    .v    = -normalized.y / abs_x,
                };
            }

            if (abs_y >= abs_z) {
                if (normalized.y >= 0.0F) {
                    return {
                        .face = CubemapFace::PositiveY,
                        .u    = normalized.x / abs_y,
                        .v    = normalized.z / abs_y,
                    };
                }
                return {
                    .face = CubemapFace::NegativeY,
                    .u    = normalized.x / abs_y,
                    .v    = -normalized.z / abs_y,
                };
            }

            if (normalized.z >= 0.0F) {
                return {
                    .face = CubemapFace::PositiveZ,
                    .u    = normalized.x / abs_z,
                    .v    = -normalized.y / abs_z,
                };
            }
            return {
                .face = CubemapFace::NegativeZ,
                .u    = -normalized.x / abs_z,
                .v    = -normalized.y / abs_z,
            };
        }

        void resizeFaces(CpuCubemapImage &image, core::u32 size, math::Vec3 value = {}) {
            image.size                    = size;
            std::size_t const texel_count = static_cast<std::size_t>(size) * static_cast<std::size_t>(size);
            for (std::vector<math::Vec3> &face: image.faces) {
                face.assign(texel_count, value);
            }
        }

    } // namespace

    bool CpuCubemapImage::isValid() const noexcept {
        if (size == 0U) {
            return false;
        }

        std::size_t const expected_texel_count = static_cast<std::size_t>(size) * static_cast<std::size_t>(size);
        return std::ranges::all_of(faces, [expected_texel_count](std::vector<math::Vec3> const &face) {
            return face.size() == expected_texel_count;
        });
    }

    math::Vec3 CpuCubemapImage::texel(CubemapFace face, core::u32 x, core::u32 y) const noexcept {
        if (!isValid() || x >= size || y >= size) {
            return {};
        }
        return faces[cubemapFaceIndex(face)][texelIndex(x, y, size)];
    }

    math::Vec3 CpuCubemapImage::sampleDirection(math::Vec3 direction) const noexcept {
        if (!isValid() || math::isNearlyZero(direction)) {
            return {};
        }

        CubemapSampleLocation const location = cubemapSampleLocation(direction);
        math::Scalar const          coord_x =
            (location.u * 0.5F + 0.5F) * static_cast<math::Scalar>(size) - 0.5F;
        math::Scalar const coord_y =
            (location.v * 0.5F + 0.5F) * static_cast<math::Scalar>(size) - 0.5F;

        core::i32 const x0 = static_cast<core::i32>(std::floor(coord_x));
        core::i32 const y0 = static_cast<core::i32>(std::floor(coord_y));
        core::i32 const x1 = x0 + 1;
        core::i32 const y1 = y0 + 1;

        auto clamp_coord = [this](core::i32 value) noexcept -> core::u32 {
            if (value <= 0) {
                return 0U;
            }
            core::u32 const unsigned_value = static_cast<core::u32>(value);
            return unsigned_value >= size ? size - 1U : unsigned_value;
        };

        math::Scalar const tx = math::clamp(coord_x - static_cast<math::Scalar>(x0), 0.0F, 1.0F);
        math::Scalar const ty = math::clamp(coord_y - static_cast<math::Scalar>(y0), 0.0F, 1.0F);

        math::Vec3 const c00 = texel(location.face, clamp_coord(x0), clamp_coord(y0));
        math::Vec3 const c10 = texel(location.face, clamp_coord(x1), clamp_coord(y0));
        math::Vec3 const c01 = texel(location.face, clamp_coord(x0), clamp_coord(y1));
        math::Vec3 const c11 = texel(location.face, clamp_coord(x1), clamp_coord(y1));

        math::Vec3 const cx0 = c00 * (1.0F - tx) + c10 * tx;
        math::Vec3 const cx1 = c01 * (1.0F - tx) + c11 * tx;
        return cx0 * (1.0F - ty) + cx1 * ty;
    }

    CpuCubemapImage makeConstantCpuCubemap(core::u32 size, math::Vec3 value) {
        CpuCubemapImage image;
        resizeFaces(image, size, value);
        return image;
    }

    CpuCubemapImage bakeDiffuseIrradiance(DiffuseIrradianceBakeDesc const &desc) {
        CpuCubemapImage result;
        if (desc.source == nullptr || !desc.source->isValid() || desc.output_size == 0U) {
            return result;
        }

        resizeFaces(result, desc.output_size);

        for (core::u32 output_face_index = 0; output_face_index < kCubemapFaceCount; ++output_face_index) {
            CubemapFace const output_face = cubemapFaceFromIndex(output_face_index);
            for (core::u32 y = 0; y < desc.output_size; ++y) {
                for (core::u32 x = 0; x < desc.output_size; ++x) {
                    math::Vec3 const normal = cubemapTexelDirection(output_face, x, y, desc.output_size);
                    math::Vec3       sum{};

                    for (core::u32 source_face_index = 0; source_face_index < kCubemapFaceCount; ++source_face_index) {
                        CubemapFace const source_face = cubemapFaceFromIndex(source_face_index);
                        for (core::u32 source_y = 0; source_y < desc.source->size; ++source_y) {
                            for (core::u32 source_x = 0; source_x < desc.source->size; ++source_x) {
                                math::Vec3 const   light_direction = cubemapTexelDirection(source_face, source_x, source_y, desc.source->size);
                                math::Scalar const cosine          = math::maximum(math::dot(normal, light_direction), 0.0F);
                                if (cosine <= 0.0F) {
                                    continue;
                                }

                                math::Scalar const solid_angle = cubemapTexelSolidAngle(source_x, source_y, desc.source->size);
                                sum += desc.source->texel(source_face, source_x, source_y) * (cosine * solid_angle);
                            }
                        }
                    }

                    result.faces[output_face_index][texelIndex(x, y, desc.output_size)] = sum / math::kPi;
                }
            }
        }

        return result;
    }

} // namespace delta::grfx::render
