#ifndef DELTA_GRFX_COORDINATE_SPACE_HPP
#define DELTA_GRFX_COORDINATE_SPACE_HPP

#include "math/axis.hpp"
#include "math/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec3_ops.hpp"

#include <optional>
#include <string_view>

namespace delta::grfx::coordinate {

    [[nodiscard]] constexpr math::Scalar signValue(math::Sign sign) noexcept {
        return sign == math::Sign::Positive ? math::Scalar{1} : math::Scalar{-1};
    }

    [[nodiscard]] constexpr math::Vec3 axisDirectionVector(math::AxisDirection3 direction) noexcept {
        math::Scalar const sign = signValue(direction.sign);
        switch (direction.axis) {
            case math::Axis3::X:
                return math::Vec3{sign, 0.0F, 0.0F};
            case math::Axis3::Y:
                return math::Vec3{0.0F, sign, 0.0F};
            case math::Axis3::Z:
                return math::Vec3{0.0F, 0.0F, sign};
        }
        return math::Vec3{};
    }

    enum class CoordinateHandedness {
        RightHanded,
        LeftHanded,
    };

    enum class CoordinateOrigin2 {
        TopLeft,
        BottomLeft,
        Center,
    };

    enum class WorldSpaceId {
        DefaultWorld,
        GltfWorld,
        ObjYUpWorld,
        BlenderWorld,
        UnrealWorld,
        UnityWorld,
        GodotWorld,
    };

    template<math::AxisDirection2 XAxis, math::AxisDirection2 YAxis, CoordinateOrigin2 Origin>
    struct CoordinateSpace2 {
        static constexpr math::AxisDirection2 kXAxis  = XAxis;
        static constexpr math::AxisDirection2 kYAxis  = YAxis;
        static constexpr CoordinateOrigin2    kOrigin = Origin;
    };

    template<CoordinateHandedness Handedness, math::AxisDirection3 UpAxis, math::AxisDirection3 ForwardAxis>
    struct CoordinateSpace3 {
        static constexpr CoordinateHandedness kHandedness  = Handedness;
        static constexpr math::AxisDirection3 kUpAxis      = UpAxis;
        static constexpr math::AxisDirection3 kForwardAxis = ForwardAxis;
    };

    // 顶左原点的 2D 画布坐标，匹配常见 UI / 图片行序。
    using CanvasTopLeftSpace = CoordinateSpace2<
        math::AxisDirection2{math::Axis2::X, math::Sign::Positive},
        math::AxisDirection2{math::Axis2::Y, math::Sign::Positive},
        CoordinateOrigin2::TopLeft>;

    // 底左原点的 2D 纹理坐标，匹配 OpenGL 风格 UV 约定。
    using CanvasBottomLeftSpace = CoordinateSpace2<
        math::AxisDirection2{math::Axis2::X, math::Sign::Positive},
        math::AxisDirection2{math::Axis2::Y, math::Sign::Positive},
        CoordinateOrigin2::BottomLeft>;

    // 中心原点的 2D 坐标，适合 NDC 或以中心为基准的几何计算。
    using CenteredCanvasSpace = CoordinateSpace2<
        math::AxisDirection2{math::Axis2::X, math::Sign::Positive},
        math::AxisDirection2{math::Axis2::Y, math::Sign::Positive},
        CoordinateOrigin2::Center>;

    // Blender / 项目默认世界：右手系，+Z 向上，+Y 是资产前方。
    using BlenderWorldSpace = CoordinateSpace3<
        CoordinateHandedness::RightHanded,
        math::AxisDirection3{math::Axis3::Z, math::Sign::Positive},
        math::AxisDirection3{math::Axis3::Y, math::Sign::Positive}>;

    // glTF 2.0 资产世界：右手系，+Y 向上，资产 front 面向 +Z。
    using GltfWorldSpace = CoordinateSpace3<
        CoordinateHandedness::RightHanded,
        math::AxisDirection3{math::Axis3::Y, math::Sign::Positive},
        math::AxisDirection3{math::Axis3::Z, math::Sign::Positive}>;

    // Unreal 世界：左手系，+Z 向上，+X 是前方。
    using UnrealWorldSpace = CoordinateSpace3<
        CoordinateHandedness::LeftHanded,
        math::AxisDirection3{math::Axis3::Z, math::Sign::Positive},
        math::AxisDirection3{math::Axis3::X, math::Sign::Positive}>;

    // Unity 世界：左手系，+Y 向上，+Z 是前方。
    using UnityWorldSpace = CoordinateSpace3<
        CoordinateHandedness::LeftHanded,
        math::AxisDirection3{math::Axis3::Y, math::Sign::Positive},
        math::AxisDirection3{math::Axis3::Z, math::Sign::Positive}>;

    // Godot 世界：右手系，+Y 向上，-Z 是前方。
    using GodotWorldSpace = CoordinateSpace3<
        CoordinateHandedness::RightHanded,
        math::AxisDirection3{math::Axis3::Y, math::Sign::Positive},
        math::AxisDirection3{math::Axis3::Z, math::Sign::Negative}>;

    // OBJ 常见导入世界：沿用 +Y 向上、-Z 前方的传统约定。
    using ObjYUpWorldSpace = GodotWorldSpace;

    // 项目内部默认世界：当前等同 Blender 的 Z-up 右手世界。
    using DefaultWorldSpace = BlenderWorldSpace;

    struct WorldSpaceConvention {
        CoordinateHandedness kHandedness  = CoordinateHandedness::RightHanded;
        math::AxisDirection3 kUpAxis      = {math::Axis3::Z, math::Sign::Positive};
        math::AxisDirection3 kForwardAxis = {math::Axis3::Y, math::Sign::Positive};
    };

    [[nodiscard]] constexpr WorldSpaceConvention worldSpaceConvention(WorldSpaceId space) noexcept {
        switch (space) {
            case WorldSpaceId::DefaultWorld:
            case WorldSpaceId::BlenderWorld:
                return {
                    .kHandedness  = BlenderWorldSpace::kHandedness,
                    .kUpAxis      = BlenderWorldSpace::kUpAxis,
                    .kForwardAxis = BlenderWorldSpace::kForwardAxis,
                };
            case WorldSpaceId::GltfWorld:
                return {
                    .kHandedness  = GltfWorldSpace::kHandedness,
                    .kUpAxis      = GltfWorldSpace::kUpAxis,
                    .kForwardAxis = GltfWorldSpace::kForwardAxis,
                };
            case WorldSpaceId::UnrealWorld:
                return {
                    .kHandedness  = UnrealWorldSpace::kHandedness,
                    .kUpAxis      = UnrealWorldSpace::kUpAxis,
                    .kForwardAxis = UnrealWorldSpace::kForwardAxis,
                };
            case WorldSpaceId::UnityWorld:
                return {
                    .kHandedness  = UnityWorldSpace::kHandedness,
                    .kUpAxis      = UnityWorldSpace::kUpAxis,
                    .kForwardAxis = UnityWorldSpace::kForwardAxis,
                };
            case WorldSpaceId::ObjYUpWorld:
            case WorldSpaceId::GodotWorld:
                return {
                    .kHandedness  = GodotWorldSpace::kHandedness,
                    .kUpAxis      = GodotWorldSpace::kUpAxis,
                    .kForwardAxis = GodotWorldSpace::kForwardAxis,
                };
        }

        return {};
    }

    [[nodiscard]] constexpr math::Vec3 worldUp(WorldSpaceConvention convention) noexcept {
        return axisDirectionVector(convention.kUpAxis);
    }

    [[nodiscard]] constexpr math::Vec3 defaultWorldUp() noexcept {
        return worldUp(worldSpaceConvention(WorldSpaceId::DefaultWorld));
    }

    [[nodiscard]] constexpr char const *worldSpaceName(WorldSpaceId space) noexcept {
        switch (space) {
            case WorldSpaceId::DefaultWorld:
                return "default_world";
            case WorldSpaceId::GltfWorld:
                return "gltf_world";
            case WorldSpaceId::ObjYUpWorld:
                return "obj_y_up_world";
            case WorldSpaceId::BlenderWorld:
                return "blender_world";
            case WorldSpaceId::UnrealWorld:
                return "unreal_world";
            case WorldSpaceId::UnityWorld:
                return "unity_world";
            case WorldSpaceId::GodotWorld:
                return "godot_world";
        }

        return "unknown";
    }

    [[nodiscard]] constexpr std::optional<WorldSpaceId> parseWorldSpaceId(std::string_view name) noexcept {
        if (name == "default_world" || name == "default") {
            return WorldSpaceId::DefaultWorld;
        }
        if (name == "gltf_world" || name == "gltf") {
            return WorldSpaceId::GltfWorld;
        }
        if (name == "obj_y_up_world" || name == "obj_y_up") {
            return WorldSpaceId::ObjYUpWorld;
        }
        if (name == "blender_world" || name == "blender") {
            return WorldSpaceId::BlenderWorld;
        }
        if (name == "unreal_world" || name == "unreal") {
            return WorldSpaceId::UnrealWorld;
        }
        if (name == "unity_world" || name == "unity") {
            return WorldSpaceId::UnityWorld;
        }
        if (name == "godot_world" || name == "godot" || name == "opengl_world" || name == "opengl") {
            return WorldSpaceId::GodotWorld;
        }
        return std::nullopt;
    }

    [[nodiscard]] constexpr math::Vec3 rightDirectionVector(WorldSpaceConvention convention) noexcept {
        math::Vec3 const up      = axisDirectionVector(convention.kUpAxis);
        math::Vec3 const forward = axisDirectionVector(convention.kForwardAxis);
        if (convention.kHandedness == CoordinateHandedness::RightHanded) {
            return math::cross(forward, up);
        }
        return math::cross(up, forward);
    }

} // namespace delta::grfx::coordinate

#endif // DELTA_GRFX_COORDINATE_SPACE_HPP
