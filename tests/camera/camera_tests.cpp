#include "camera/camera.hpp"
#include "camera/projection.hpp"
#include "camera/projection_policy.hpp"
#include "camera/view.hpp"
#include "geometry/frustum.hpp"
#include "math/lie/se3.hpp"
#include "math/lie/so3.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <optional>
#include <variant>

namespace delta::grfx::camera {
    namespace {

        [[nodiscard]] constexpr math::Vec3 testWorldUp() noexcept {
            return {0.0F, 0.0F, 1.0F};
        }

        TEST_CASE("Camera defaults to identity camera-to-world transform and perspective projection") {
            Camera const camera{};

            CHECK(camera.position() == math::Vec3{});
            CHECK(camera.orientation() == math::SO3::identity());
            CHECK(camera.cameraToWorld() == math::SE3::identity());
            CHECK(camera.worldToCamera() == math::SE3::identity());
            CHECK(std::holds_alternative<PerspectiveProjection>(camera.projection()));
        }

        TEST_CASE("Camera stores position and orientation independently") {
            Camera camera{};

            math::Vec3 const position{1.0F, 2.0F, 3.0F};
            math::SO3 const  orientation = math::SO3::fromAxisAngle(math::Vec3{0.0F, 1.0F, 0.0F}, math::kHalfPi);

            camera.setPosition(position);
            camera.setOrientation(orientation);

            CHECK(camera.position() == position);
            CHECK(math::isNearlyEqual(camera.orientation(), orientation));
            CHECK(math::isNearlyEqual(camera.cameraToWorld(), math::SE3::fromRotationTranslation(orientation, position)));
        }

        TEST_CASE("Camera decomposes camera-to-world transform and exposes inverse world-to-camera transform") {
            Camera camera{};

            math::SE3 const camera_to_world = math::SE3::fromRotationTranslation(
                math::SO3::fromAxisAngle(math::Vec3{0.0F, 0.0F, 1.0F}, math::kHalfPi),
                math::Vec3{1.0F, 2.0F, 3.0F}
            );

            camera.setCameraToWorld(camera_to_world);

            CHECK(camera.position() == camera_to_world.translation());
            CHECK(math::isNearlyEqual(camera.orientation(), camera_to_world.rotation()));
            CHECK(math::isNearlyEqual(camera.cameraToWorld(), camera_to_world));
            CHECK(math::isNearlyEqual(camera.worldToCamera(), camera_to_world.inverse()));
        }

        TEST_CASE("Camera look-at transform points local forward toward target") {
            math::Scalar const sqrt2 = std::sqrt(math::Scalar{2});
            math::Scalar const sqrt3 = std::sqrt(math::Scalar{3});
            math::Vec3 const   eye{math::Scalar{1}, sqrt2, sqrt3};
            math::SE3 const    camera_to_world = cameraToWorldFromLookAt(eye, math::Vec3{}, testWorldUp());

            math::Vec3 const expected_forward = math::normalized(math::Vec3{-math::Scalar{1}, -sqrt2, -sqrt3});
            math::Vec3 const camera_forward   = camera_to_world.transformVector(math::Vec3{0.0F, 0.0F, -1.0F});

            CHECK(camera_to_world.translation() == eye);
            CHECK(math::isNearlyEqual(camera_forward, expected_forward));
            CHECK(math::isNearlyEqual(math::length(camera_forward), math::Scalar{1}));
        }

        TEST_CASE("Camera look-at handles forward parallel to default world up") {
            math::SE3 const camera_to_world =
                cameraToWorldFromLookAt(math::Vec3{0.0F, 0.0F, 1.0F}, math::Vec3{}, testWorldUp());

            math::Vec3 const camera_forward = camera_to_world.transformVector(math::Vec3{0.0F, 0.0F, -1.0F});

            CHECK(math::isNearlyEqual(camera_forward, math::Vec3{0.0F, 0.0F, -1.0F}));
            CHECK(math::isNearlyEqual(math::length(camera_forward), math::Scalar{1}));
        }

        TEST_CASE("Camera stores custom perspective projection parameters") {
            Camera camera{};

            camera.setProjection(PerspectiveProjection{
                .vertical_fov_y = math::radians(60.0F),
                .aspect_ratio   = 16.0F / 9.0F,
                .near_plane     = 0.01F,
                .far_plane      = 500.0F,
            });

            auto const *projection = std::get_if<PerspectiveProjection>(&camera.projection());
            CHECK(projection != nullptr);
            if (projection == nullptr) {
                return;
            }
            CHECK(projection->vertical_fov_y == math::radians(60.0F));
            CHECK(projection->aspect_ratio == 16.0F / 9.0F);
            CHECK(projection->near_plane == 0.01F);
            CHECK(projection->far_plane == 500.0F);
        }

        TEST_CASE("Camera builds perspective frustum from projection parameters") {
            Camera camera{};
            camera.setProjection(PerspectiveProjection{
                .vertical_fov_y = math::kHalfPi,
                .aspect_ratio   = 1.0F,
                .near_plane     = 1.0F,
                .far_plane      = 2.0F,
            });

            geometry::Frustum const frustum = camera.frustum();

            CHECK(math::isNearlyEqual(frustum.corner(geometry::FrustumCorner::NearBottomLeft).coords, math::Vec3{-1.0F, -1.0F, -1.0F}));
            CHECK(math::isNearlyEqual(frustum.corner(geometry::FrustumCorner::FarTopRight).coords, math::Vec3{2.0F, 2.0F, -2.0F}));
        }

        TEST_CASE("Camera builds orthographic frustum from projection parameters") {
            Camera camera{};
            camera.setProjection(OrthographicProjection{
                .vertical_size = 4.0F,
                .aspect_ratio  = 1.5F,
                .near_plane    = 1.0F,
                .far_plane     = 3.0F,
            });

            geometry::Frustum const frustum = camera.frustum();

            CHECK(math::isNearlyEqual(frustum.corner(geometry::FrustumCorner::NearBottomLeft).coords, math::Vec3{-3.0F, -2.0F, -1.0F}));
            CHECK(math::isNearlyEqual(frustum.corner(geometry::FrustumCorner::FarTopRight).coords, math::Vec3{3.0F, 2.0F, -3.0F}));
        }

        TEST_CASE("projection edit mode query and switching preserves shared parameters") {
            Projection projection = PerspectiveProjection{
                .vertical_fov_y = math::radians(45.0F),
                .aspect_ratio   = 16.0F / 9.0F,
                .near_plane     = 0.25F,
                .far_plane      = 250.0F,
            };

            CHECK(ProjectionPolicyView{projection}.mode() == ProjectionMode::Perspective);
            CHECK(ProjectionPolicy{projection}.switchMode(ProjectionMode::Orthographic));
            CHECK(ProjectionPolicyView{projection}.mode() == ProjectionMode::Orthographic);

            auto const *orthographic = std::get_if<OrthographicProjection>(&projection);
            CHECK(orthographic != nullptr);
            if (orthographic == nullptr) {
                return;
            }
            CHECK(orthographic->vertical_size == OrthographicProjection{}.vertical_size);
            CHECK(orthographic->aspect_ratio == doctest::Approx(16.0F / 9.0F));
            CHECK(orthographic->near_plane == doctest::Approx(0.25F));
            CHECK(orthographic->far_plane == doctest::Approx(250.0F));

            CHECK(ProjectionPolicy{projection}.switchMode(ProjectionMode::Perspective));
            auto const *perspective = std::get_if<PerspectiveProjection>(&projection);
            CHECK(perspective != nullptr);
            if (perspective == nullptr) {
                return;
            }
            CHECK(perspective->vertical_fov_y == PerspectiveProjection{}.vertical_fov_y);
            CHECK(perspective->aspect_ratio == doctest::Approx(16.0F / 9.0F));
            CHECK(perspective->near_plane == doctest::Approx(0.25F));
            CHECK(perspective->far_plane == doctest::Approx(250.0F));
        }

        TEST_CASE("projection edit clamps perspective FOV and orthographic size") {
            Projection perspective = PerspectiveProjection{};

            CHECK(ProjectionPolicy{perspective}.setPerspectiveVerticalFovYClamped(math::radians(0.1F)));
            std::optional<math::Scalar> fov = ProjectionPolicyView{perspective}.perspectiveVerticalFovY();
            CHECK(fov.has_value());
            if (!fov.has_value()) {
                return;
            }
            CHECK(*fov == doctest::Approx(math::radians(1.0F)));
            CHECK(ProjectionPolicy{perspective}.perspectiveVerticalFovY() == fov);

            CHECK(ProjectionPolicy{perspective}.setPerspectiveVerticalFovYClamped(math::radians(200.0F)));
            fov = ProjectionPolicyView{perspective}.perspectiveVerticalFovY();
            CHECK(fov.has_value());
            if (!fov.has_value()) {
                return;
            }
            CHECK(*fov == doctest::Approx(math::radians(179.0F)));

            Projection orthographic = OrthographicProjection{};
            CHECK(ProjectionPolicy{orthographic}.setOrthographicVerticalSizeClamped(0.001F));
            std::optional<math::Scalar> size = ProjectionPolicyView{orthographic}.orthographicVerticalSize();
            CHECK(size.has_value());
            if (!size.has_value()) {
                return;
            }
            CHECK(*size == doctest::Approx(0.01F));
            CHECK(ProjectionPolicy{orthographic}.orthographicVerticalSize() == size);
        }

        TEST_CASE("projection edit clamps near and far plane interval") {
            Projection projection = PerspectiveProjection{
                .vertical_fov_y = math::radians(60.0F),
                .aspect_ratio   = 1.0F,
                .near_plane     = 0.1F,
                .far_plane      = 10.0F,
            };

            CHECK(ProjectionPolicy{projection}.setNearPlaneClamped(20.0F));
            CHECK(nearPlane(projection) == doctest::Approx(9.999F));
            CHECK(farPlane(projection) == doctest::Approx(10.0F));

            CHECK(ProjectionPolicy{projection}.setFarPlaneClamped(0.0001F));
            CHECK(nearPlane(projection) == doctest::Approx(0.001F));
            CHECK(farPlane(projection) == doctest::Approx(0.002F));
        }

        TEST_CASE("projection edit reports inactive alternatives") {
            Projection perspective  = PerspectiveProjection{};
            Projection orthographic = OrthographicProjection{};

            CHECK_FALSE(ProjectionPolicyView{perspective}.orthographicVerticalSize().has_value());
            CHECK_FALSE(ProjectionPolicy{perspective}.setOrthographicVerticalSizeClamped(3.0F));

            CHECK_FALSE(ProjectionPolicyView{orthographic}.perspectiveVerticalFovY().has_value());
            CHECK_FALSE(ProjectionPolicy{orthographic}.setPerspectiveVerticalFovYClamped(math::radians(75.0F)));
        }

    } // namespace
} // namespace delta::grfx::camera
