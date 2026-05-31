#ifndef DELTA_GRFX_SCENE_TRANSFORM_COMPONENT_HPP
#define DELTA_GRFX_SCENE_TRANSFORM_COMPONENT_HPP

#include "math/lie.hpp"
#include "math/matrix.hpp"
#include "math/vector.hpp"

#include <cstddef>

namespace delta::grfx::scene {

    struct TransformComponent {
        math::Vec3 translation{0.0F, 0.0F, 0.0F};
        math::SO3  rotation = math::SO3::identity();
        math::Vec3 scale{1.0F, 1.0F, 1.0F};

        [[nodiscard]] math::SE3 rigidLocalToWorld() const noexcept {
            return math::SE3::fromRotationTranslation(rotation, translation);
        }

        [[nodiscard]] math::Mat4x4 localToWorldMatrix() const noexcept {
            math::Mat4x4       result          = math::Mat4x4::identity();
            math::Mat3x3 const rotation_matrix = rotation.toMat3();

            for (std::size_t row = 0; row < 3; ++row) {
                for (std::size_t col = 0; col < 3; ++col) {
                    result(row, col) = rotation_matrix(row, col) * scale[col];
                }
            }

            result(0, 3) = translation.x;
            result(1, 3) = translation.y;
            result(2, 3) = translation.z;
            return result;
        }

        [[nodiscard]] bool operator==(TransformComponent const &) const noexcept = default;
    };

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_TRANSFORM_COMPONENT_HPP
