#include "scene/component/transform/policy.hpp"

#include "math/transform.hpp"

namespace delta::grfx::scene {

    namespace {

        [[nodiscard]] TransformComponent toTransformComponent(math::TrsDecomposition value) noexcept {
            return TransformComponent{
                .translation = value.translation,
                .rotation    = value.rotation,
                .scale       = value.scale,
            };
        }

    } // namespace

    std::optional<TransformDecomposeResult> tryDecomposeSceneTransform(
        math::Mat4x4              matrix,
        TransformDecomposeOptions options
    ) noexcept {
        std::optional<math::Affine3> const affine = math::tryAffineFromMat4(matrix, options.affine_epsilon);
        if (!affine.has_value()) {
            return std::nullopt;
        }

        std::optional<math::TrsDecomposition> const exact =
            math::tryDecomposeTrsExact(*affine, options.affine_epsilon);
        if (exact.has_value()) {
            return TransformDecomposeResult{
                .transform = toTransformComponent(*exact),
            };
        }

        if (!options.allow_polar_projection) {
            return std::nullopt;
        }

        std::optional<math::TrsProjection> const projected =
            math::projectAffineToTrsPolar(*affine, options.affine_epsilon);
        if (!projected.has_value()) {
            return std::nullopt;
        }

        if (projected->shear_error > options.shear_tolerance ||
            projected->reconstruction_error > options.reconstruction_tolerance) {
            return std::nullopt;
        }

        return TransformDecomposeResult{
            .transform            = toTransformComponent(projected->trs),
            .shear_error          = projected->shear_error,
            .reconstruction_error = projected->reconstruction_error,
            .used_projection      = true,
            .had_reflection       = projected->had_reflection,
        };
    }

} // namespace delta::grfx::scene
