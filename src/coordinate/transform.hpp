#ifndef DELTA_GRFX_COORDINATE_TRANSFORM_HPP
#define DELTA_GRFX_COORDINATE_TRANSFORM_HPP

#include "math/matrix.hpp"
#include "math/matrix/mat_ops.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"

#include <cstddef>

#include "coordinate/space.hpp"

namespace delta::grfx::coordinate {
    namespace detail {

        [[nodiscard]] constexpr math::Vec3 semanticComponents(
            math::Vec3           vector,
            WorldSpaceConvention convention
        ) noexcept {
            math::Vec3 const right   = rightDirectionVector(convention);
            math::Vec3 const forward = axisDirectionVector(convention.kForwardAxis);
            math::Vec3 const up      = axisDirectionVector(convention.kUpAxis);
            return {
                math::dot(vector, right),
                math::dot(vector, forward),
                math::dot(vector, up),
            };
        }

        [[nodiscard]] constexpr math::Vec3 vectorFromSemanticComponents(
            math::Vec3           components,
            WorldSpaceConvention convention
        ) noexcept {
            math::Vec3 const right   = rightDirectionVector(convention);
            math::Vec3 const forward = axisDirectionVector(convention.kForwardAxis);
            math::Vec3 const up      = axisDirectionVector(convention.kUpAxis);
            return right * components.x + forward * components.y + up * components.z;
        }

        [[nodiscard]] constexpr math::Vec3 unitAxis(std::size_t axis) noexcept {
            switch (axis) {
                case 0:
                    return math::Vec3{1.0F, 0.0F, 0.0F};
                case 1:
                    return math::Vec3{0.0F, 1.0F, 0.0F};
                case 2:
                    return math::Vec3{0.0F, 0.0F, 1.0F};
            }
            return {};
        }

    } // namespace detail

    [[nodiscard]] constexpr math::Vec3 transformVector(
        math::Vec3   vector,
        WorldSpaceId source_space,
        WorldSpaceId target_space
    ) noexcept {
        math::Vec3 const semantic = detail::semanticComponents(vector, worldSpaceConvention(source_space));
        return detail::vectorFromSemanticComponents(semantic, worldSpaceConvention(target_space));
    }

    [[nodiscard]] constexpr math::Mat3x3 basisTransform3(
        WorldSpaceId source_space,
        WorldSpaceId target_space
    ) noexcept {
        math::Mat3x3 result{};
        for (std::size_t col = 0; col < 3U; ++col) {
            math::Vec3 const target_axis = transformVector(detail::unitAxis(col), source_space, target_space);
            for (std::size_t row = 0; row < 3U; ++row) {
                result(row, col) = target_axis[row];
            }
        }
        return result;
    }

    [[nodiscard]] constexpr math::Mat4x4 homogeneousTransform3(
        WorldSpaceId source_space,
        WorldSpaceId target_space
    ) noexcept {
        math::Mat3x3 const basis = basisTransform3(source_space, target_space);
        math::Mat4x4       result{math::Mat4x4::identity()};
        for (std::size_t row = 0; row < 3U; ++row) {
            for (std::size_t col = 0; col < 3U; ++col) {
                result(row, col) = basis(row, col);
            }
        }
        return result;
    }

} // namespace delta::grfx::coordinate

#endif // DELTA_GRFX_COORDINATE_TRANSFORM_HPP
