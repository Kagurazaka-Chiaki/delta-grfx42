#include "render/ibl/cubemap_math.hpp"

#include "math/vector/vec_ops.hpp"

#include <cmath>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] math::Scalar texelCenterToCubeCoord(core::u32 coordinate, core::u32 size) noexcept {
            return (math::Scalar{2} * (static_cast<math::Scalar>(coordinate) + math::Scalar{0.5}) / static_cast<math::Scalar>(size)) - math::Scalar{1};
        }

        [[nodiscard]] math::Scalar texelEdgeToCubeCoord(core::u32 coordinate, core::u32 size) noexcept {
            return (math::Scalar{2} * static_cast<math::Scalar>(coordinate) / static_cast<math::Scalar>(size)) - math::Scalar{1};
        }

        [[nodiscard]] math::Scalar projectedCubeAreaElement(math::Scalar u, math::Scalar v) noexcept {
            return std::atan2(u * v, std::sqrt(u * u + v * v + math::Scalar{1}));
        }

    } // namespace

    math::Vec3 cubemapTexelDirection(CubemapFace face, core::u32 x, core::u32 y, core::u32 size) noexcept {
        if (size == 0U) {
            return math::Vec3{0.0F, 0.0F, 1.0F};
        }

        math::Scalar const s = texelCenterToCubeCoord(x, size);
        math::Scalar const t = texelCenterToCubeCoord(y, size);

        switch (face) {
            case CubemapFace::PositiveX:
                return math::normalized(math::Vec3{1.0F, -t, -s});
            case CubemapFace::NegativeX:
                return math::normalized(math::Vec3{-1.0F, -t, s});
            case CubemapFace::PositiveY:
                return math::normalized(math::Vec3{s, 1.0F, t});
            case CubemapFace::NegativeY:
                return math::normalized(math::Vec3{s, -1.0F, -t});
            case CubemapFace::PositiveZ:
                return math::normalized(math::Vec3{s, -t, 1.0F});
            case CubemapFace::NegativeZ:
                return math::normalized(math::Vec3{-s, -t, -1.0F});
        }
        return math::Vec3{0.0F, 0.0F, 1.0F};
    }

    math::Scalar cubemapTexelSolidAngle(core::u32 x, core::u32 y, core::u32 size) noexcept {
        if (size == 0U) {
            return 0.0F;
        }

        math::Scalar const u0 = texelEdgeToCubeCoord(x, size);
        math::Scalar const u1 = texelEdgeToCubeCoord(x + 1U, size);
        math::Scalar const v0 = texelEdgeToCubeCoord(y, size);
        math::Scalar const v1 = texelEdgeToCubeCoord(y + 1U, size);

        math::Scalar const solid_angle = projectedCubeAreaElement(u1, v1) - projectedCubeAreaElement(u0, v1) - projectedCubeAreaElement(u1, v0) + projectedCubeAreaElement(u0, v0);
        return math::abs(solid_angle);
    }

} // namespace delta::grfx::render
