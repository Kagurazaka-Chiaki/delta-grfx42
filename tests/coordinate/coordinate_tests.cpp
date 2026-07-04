#include "math/matrix.hpp"
#include "math/matrix/mat_ops.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"

#include <doctest/doctest.h>

#include <string>
#include <type_traits>

#include "coordinate/canvas.hpp"
#include "coordinate/ndc.hpp"
#include "coordinate/space.hpp"
#include "coordinate/texture.hpp"
#include "coordinate/transform.hpp"

namespace delta::grfx::coordinate {
    namespace {

        TEST_CASE("CoordinateSpace3 defines world conventions") {
            CHECK(BlenderWorldSpace::kHandedness == CoordinateHandedness::RightHanded);
            CHECK(BlenderWorldSpace::kUpAxis == math::AxisDirection3{math::Axis3::Z, math::Sign::Positive});
            CHECK(BlenderWorldSpace::kForwardAxis == math::AxisDirection3{math::Axis3::Y, math::Sign::Positive});

            CHECK(GltfWorldSpace::kHandedness == CoordinateHandedness::RightHanded);
            CHECK(GltfWorldSpace::kUpAxis == math::AxisDirection3{math::Axis3::Y, math::Sign::Positive});
            CHECK(GltfWorldSpace::kForwardAxis == math::AxisDirection3{math::Axis3::Z, math::Sign::Positive});

            CHECK(UnrealWorldSpace::kHandedness == CoordinateHandedness::LeftHanded);
            CHECK(UnrealWorldSpace::kUpAxis == math::AxisDirection3{math::Axis3::Z, math::Sign::Positive});
            CHECK(UnrealWorldSpace::kForwardAxis == math::AxisDirection3{math::Axis3::X, math::Sign::Positive});

            CHECK(UnityWorldSpace::kHandedness == CoordinateHandedness::LeftHanded);
            CHECK(UnityWorldSpace::kUpAxis == math::AxisDirection3{math::Axis3::Y, math::Sign::Positive});
            CHECK(UnityWorldSpace::kForwardAxis == math::AxisDirection3{math::Axis3::Z, math::Sign::Positive});

            CHECK(GodotWorldSpace::kHandedness == CoordinateHandedness::RightHanded);
            CHECK(GodotWorldSpace::kUpAxis == math::AxisDirection3{math::Axis3::Y, math::Sign::Positive});
            CHECK(GodotWorldSpace::kForwardAxis == math::AxisDirection3{math::Axis3::Z, math::Sign::Negative});

            CHECK(ObjYUpWorldSpace::kHandedness == CoordinateHandedness::RightHanded);
            CHECK(ObjYUpWorldSpace::kUpAxis == math::AxisDirection3{math::Axis3::Y, math::Sign::Positive});
            CHECK(ObjYUpWorldSpace::kForwardAxis == math::AxisDirection3{math::Axis3::Z, math::Sign::Negative});
        }

        TEST_CASE("CoordinateSpace3 aliases are distinct") {
            static_assert(!std::is_same_v<BlenderWorldSpace, GltfWorldSpace>);
            static_assert(!std::is_same_v<BlenderWorldSpace, UnrealWorldSpace>);
            static_assert(!std::is_same_v<BlenderWorldSpace, UnityWorldSpace>);
            static_assert(!std::is_same_v<BlenderWorldSpace, GodotWorldSpace>);
            static_assert(!std::is_same_v<GltfWorldSpace, UnrealWorldSpace>);
            static_assert(!std::is_same_v<GltfWorldSpace, UnityWorldSpace>);
            static_assert(!std::is_same_v<GltfWorldSpace, GodotWorldSpace>);
            static_assert(!std::is_same_v<UnrealWorldSpace, UnityWorldSpace>);
            static_assert(!std::is_same_v<UnrealWorldSpace, GodotWorldSpace>);
            static_assert(!std::is_same_v<UnityWorldSpace, GodotWorldSpace>);
            static_assert(std::is_same_v<DefaultWorldSpace, BlenderWorldSpace>);
        }

        TEST_CASE("CoordinateSpace2 defines canvas conventions") {
            CHECK(CanvasTopLeftSpace::kXAxis == math::AxisDirection2{math::Axis2::X, math::Sign::Positive});
            CHECK(CanvasTopLeftSpace::kYAxis == math::AxisDirection2{math::Axis2::Y, math::Sign::Positive});
            CHECK(CanvasTopLeftSpace::kOrigin == CoordinateOrigin2::TopLeft);

            CHECK(CanvasBottomLeftSpace::kXAxis == math::AxisDirection2{math::Axis2::X, math::Sign::Positive});
            CHECK(CanvasBottomLeftSpace::kYAxis == math::AxisDirection2{math::Axis2::Y, math::Sign::Positive});
            CHECK(CanvasBottomLeftSpace::kOrigin == CoordinateOrigin2::BottomLeft);

            CHECK(CenteredCanvasSpace::kXAxis == math::AxisDirection2{math::Axis2::X, math::Sign::Positive});
            CHECK(CenteredCanvasSpace::kYAxis == math::AxisDirection2{math::Axis2::Y, math::Sign::Positive});
            CHECK(CenteredCanvasSpace::kOrigin == CoordinateOrigin2::Center);
        }

        TEST_CASE("WorldSpaceId maps to named conventions") {
            CHECK(std::string{worldSpaceName(WorldSpaceId::DefaultWorld)} == "default_world");
            CHECK(std::string{worldSpaceName(WorldSpaceId::GltfWorld)} == "gltf_world");
            CHECK(std::string{worldSpaceName(WorldSpaceId::ObjYUpWorld)} == "obj_y_up_world");
            CHECK(std::string{worldSpaceName(WorldSpaceId::GodotWorld)} == "godot_world");
            CHECK(parseWorldSpaceId("blender") == WorldSpaceId::BlenderWorld);
            CHECK(parseWorldSpaceId("opengl") == WorldSpaceId::GodotWorld);
            CHECK_FALSE(parseWorldSpaceId("vulkan").has_value());
            CHECK(worldSpaceConvention(WorldSpaceId::DefaultWorld).kUpAxis == DefaultWorldSpace::kUpAxis);
            CHECK(worldSpaceConvention(WorldSpaceId::GltfWorld).kForwardAxis == GltfWorldSpace::kForwardAxis);
            CHECK(worldSpaceConvention(WorldSpaceId::ObjYUpWorld).kForwardAxis == ObjYUpWorldSpace::kForwardAxis);
            CHECK(worldSpaceConvention(WorldSpaceId::GodotWorld).kForwardAxis == GodotWorldSpace::kForwardAxis);
        }

        TEST_CASE("default world up comes from default world convention") {
            CHECK(worldUp(worldSpaceConvention(WorldSpaceId::DefaultWorld)) == math::Vec3{0.0F, 0.0F, 1.0F});
            CHECK(defaultWorldUp() == worldUp(worldSpaceConvention(WorldSpaceId::DefaultWorld)));
        }

        TEST_CASE("basis transform converts OBJ Y-up world to default world") {
            math::Mat3x3 const transform = basisTransform3(WorldSpaceId::ObjYUpWorld, WorldSpaceId::DefaultWorld);
            CHECK(transformVector(math::Vec3{1.0F, 2.0F, 3.0F}, WorldSpaceId::ObjYUpWorld, WorldSpaceId::DefaultWorld) == math::Vec3{1.0F, -3.0F, 2.0F});

            math::Mat3x3 expected{};
            expected(0, 0) = 1.0F;
            expected(1, 2) = -1.0F;
            expected(2, 1) = 1.0F;
            CHECK(transform == expected);
        }

        TEST_CASE("identity space pair produces identity transforms") {
            CHECK(basisTransform3(WorldSpaceId::DefaultWorld, WorldSpaceId::DefaultWorld) == math::Mat3x3::identity());
            CHECK(
                homogeneousTransform3(WorldSpaceId::DefaultWorld, WorldSpaceId::DefaultWorld) ==
                math::Mat4x4::identity()
            );
        }

        TEST_CASE("Texture V origin parses and controls row flips") {
            CHECK(parseTextureVOrigin("top") == TextureVOrigin::Top);
            CHECK(parseTextureVOrigin("bottom") == TextureVOrigin::Bottom);
            CHECK_FALSE(parseTextureVOrigin("center").has_value());

            CHECK(std::string{textureVOriginName(TextureVOrigin::Top)} == "top");
            CHECK(std::string{textureVOriginName(TextureVOrigin::Bottom)} == "bottom");
            CHECK_FALSE(shouldFlipDecodedRows(TextureVOrigin::Top, TextureVOrigin::Top));
            CHECK(shouldFlipDecodedRows(TextureVOrigin::Top, TextureVOrigin::Bottom));
        }

        TEST_CASE("canvas UV rect flips bottom-left texture for top-left canvas") {
            UvRect const rect = fullTextureUvRect<CanvasBottomLeftSpace, CanvasTopLeftSpace>();
            CHECK(rect.minimum == math::Vec2{0.0F, 1.0F});
            CHECK(rect.maximum == math::Vec2{1.0F, 0.0F});
        }

        TEST_CASE("Ndc defines graphics API convention types") {
            static_assert(std::is_same_v<OpenGLNdc::DepthRange, NdcDepthRange<-1, 1>>);
            static_assert(std::is_same_v<Direct3DNdc::DepthRange, NdcDepthRange<0, 1>>);
            static_assert(std::is_same_v<VulkanNdc::DepthRange, NdcDepthRange<0, 1>>);
            static_assert(!std::is_same_v<OpenGLNdc, Direct3DNdc>);
            static_assert(!std::is_same_v<Direct3DNdc, VulkanNdc>);

            CHECK(OpenGLNdc::kYAxis == NdcYAxis::Up);
            CHECK(Direct3DNdc::kYAxis == NdcYAxis::Up);
            CHECK(VulkanNdc::kYAxis == NdcYAxis::Down);
        }

    } // namespace
} // namespace delta::grfx::coordinate
