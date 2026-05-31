#include "geometry/frustum.hpp"
#include "geometry/plane.hpp"
#include "geometry/plane_ops.hpp"
#include "geometry/point.hpp"
#include "math/lie/se3.hpp"
#include "math/lie/so3.hpp"
#include "math/vector.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::geometry {
    namespace {

        PerspectiveFrustumDesc testPerspectiveDesc() {
            PerspectiveFrustumDesc desc{};
            desc.vertical_fov_y = math::kHalfPi;
            desc.aspect_ratio   = 1.0F;
            desc.near_plane     = 1.0F;
            desc.far_plane      = 2.0F;
            return desc;
        }

        void checkPoint(Point3 point, math::Vec3 expected) {
            CHECK(math::isNearlyEqual(point.coords, expected));
        }

        TEST_CASE("Frustum builds perspective corners in local space") {
            Frustum const frustum = Frustum::fromPerspective(testPerspectiveDesc());

            checkPoint(frustum.corner(FrustumCorner::NearBottomLeft), math::Vec3{-1.0F, -1.0F, -1.0F});
            checkPoint(frustum.corner(FrustumCorner::NearBottomRight), math::Vec3{1.0F, -1.0F, -1.0F});
            checkPoint(frustum.corner(FrustumCorner::NearTopRight), math::Vec3{1.0F, 1.0F, -1.0F});
            checkPoint(frustum.corner(FrustumCorner::NearTopLeft), math::Vec3{-1.0F, 1.0F, -1.0F});
            checkPoint(frustum.corner(FrustumCorner::FarBottomLeft), math::Vec3{-2.0F, -2.0F, -2.0F});
            checkPoint(frustum.corner(FrustumCorner::FarBottomRight), math::Vec3{2.0F, -2.0F, -2.0F});
            checkPoint(frustum.corner(FrustumCorner::FarTopRight), math::Vec3{2.0F, 2.0F, -2.0F});
            checkPoint(frustum.corner(FrustumCorner::FarTopLeft), math::Vec3{-2.0F, 2.0F, -2.0F});
        }

        TEST_CASE("Frustum planes are normalized and face inward") {
            Frustum const frustum = Frustum::fromPerspective(testPerspectiveDesc());

            Point3 const inside{0.0F, 0.0F, -1.5F};
            for (Plane3 const &plane: frustum.planes()) {
                CHECK(math::length(plane.normal) == doctest::Approx(1.0F));
                CHECK(signedDistance(plane, inside) >= 0.0F);
            }
        }

        TEST_CASE("Frustum near plane excludes points outside local forward half-space") {
            Frustum const frustum = Frustum::fromPerspective(testPerspectiveDesc());
            Point3 const  outside_near{0.0F, 0.0F, 1.0F};

            CHECK(signedDistance(frustum.plane(FrustumPlane::Near), outside_near) < 0.0F);
        }

        TEST_CASE("Frustum follows local-to-world transform") {
            math::Vec3 const translation{1.0F, 2.0F, 3.0F};

            PerspectiveFrustumDesc desc = testPerspectiveDesc();
            desc.local_to_world         = math::SE3::fromRotationTranslation(math::SO3::identity(), translation);

            Frustum const    frustum     = Frustum::fromPerspective(desc);
            math::Vec3 const near_center = (frustum.corner(FrustumCorner::NearBottomLeft).coords +
                                            frustum.corner(FrustumCorner::NearBottomRight).coords +
                                            frustum.corner(FrustumCorner::NearTopRight).coords +
                                            frustum.corner(FrustumCorner::NearTopLeft).coords) /
                                           math::Scalar{4};

            CHECK(math::isNearlyEqual(near_center, translation + math::Vec3{0.0F, 0.0F, -1.0F}));
        }

    } // namespace
} // namespace delta::grfx::geometry
