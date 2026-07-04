#ifndef DELTA_GRFX_SCENE_COMPONENT_TRANSFORM_POLICY_HPP
#define DELTA_GRFX_SCENE_COMPONENT_TRANSFORM_POLICY_HPP

#include "math/matrix.hpp"
#include "math/scalar.hpp"
#include "scene/component/transform/component.hpp"

#include <optional>

namespace delta::grfx::scene {

    // 场景 TransformComponent 对矩阵分解结果的接纳规则。
    struct TransformDecomposeOptions {
        math::Scalar affine_epsilon           = math::kEpsilon;
        math::Scalar shear_tolerance          = math::Scalar{1.0e-5F};
        math::Scalar reconstruction_tolerance = math::Scalar{1.0e-5F};
        bool         allow_polar_projection   = false;
    };

    // 记录矩阵写回 TransformComponent 时是否发生了有损投影。
    struct TransformDecomposeReport {
        TransformComponent transform{};
        math::Scalar       shear_error          = {};
        math::Scalar       reconstruction_error = {};
        bool               used_projection      = false;
        bool               had_reflection       = false;
    };

    [[nodiscard]] std::optional<TransformDecomposeReport> tryDecomposeSceneTransform(
        math::Mat4x4              matrix,
        TransformDecomposeOptions options = {}
    ) noexcept;

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_COMPONENT_TRANSFORM_POLICY_HPP
