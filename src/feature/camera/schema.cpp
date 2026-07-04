#include "feature/camera/schema.hpp"

#include "camera/projection_policy.hpp"
#include "core/reflection.hpp"
#include "core/types.hpp"
#include "scene/component/registration.hpp"

#include <array>
#include <span>

#include "feature/camera/component.hpp"
#include "feature/camera/world_camera.hpp"
#include "schema/action.hpp"
#include "schema/component.hpp"
#include "schema/definition/property_builder.hpp"
#include "schema/error.hpp"
#include "schema/property.hpp"
#include "schema/property_lens.hpp"
#include "schema/value.hpp"

namespace delta::grfx::schema {

    template<>
    struct PropertyValueCodec<::delta::grfx::camera::ProjectionMode> {
        [[nodiscard]] static PropertyValue encode(::delta::grfx::camera::ProjectionMode value) {
            return EnumValue{value == ::delta::grfx::camera::ProjectionMode::Perspective ? "Perspective" : "Orthographic"};
        }

        [[nodiscard]] static ::delta::grfx::camera::ProjectionMode const *decode(PropertyValue const &value) noexcept {
            auto const *enum_value = valueAs<EnumValue>(value);
            if (enum_value == nullptr) {
                return nullptr;
            }

            if (enum_value->id == "Perspective") {
                return &kPerspectiveMode;
            }
            if (enum_value->id == "Orthographic") {
                return &kOrthographicMode;
            }
            return nullptr;
        }

      private:
        static constexpr ::delta::grfx::camera::ProjectionMode kPerspectiveMode  = ::delta::grfx::camera::ProjectionMode::Perspective;
        static constexpr ::delta::grfx::camera::ProjectionMode kOrthographicMode = ::delta::grfx::camera::ProjectionMode::Orthographic;
    };

} // namespace delta::grfx::schema

namespace delta::grfx::feature {
    namespace {

        [[nodiscard]] bool cameraComponentRemovable(
            scene::World const           &world,
            scene::EntityId               entity,
            scene::ComponentSchema const &schema
        ) noexcept {
            return schema.removable && entity != findMainCameraEntity(world);
        }

        struct CameraProjectionModeLens {
            using Value                     = ::delta::grfx::camera::ProjectionMode;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(::delta::grfx::camera::Projection const &projection) {
                return schema::propertyLensReadOk(::delta::grfx::camera::ProjectionPolicyView{projection}.mode());
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(
                ::delta::grfx::camera::Projection &projection,
                Value const                       &value
            ) {
                return schema::operationOk(::delta::grfx::camera::ProjectionPolicy{projection}.switchMode(value));
            }
        };

        struct CameraPerspectiveFovLens {
            using Value                     = core::f32;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(::delta::grfx::camera::Projection const &projection) {
                auto const value = ::delta::grfx::camera::ProjectionPolicyView{projection}.perspectiveVerticalFovY();
                if (!value.has_value()) {
                    return schema::propertyLensReadFail<Value>(
                        schema::AccessErrorCode::Unsupported,
                        "Perspective projection is not active."
                    );
                }
                return schema::propertyLensReadOk(*value);
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(
                ::delta::grfx::camera::Projection &projection,
                Value const                       &value
            ) {
                auto policy = ::delta::grfx::camera::ProjectionPolicy{projection};
                if (!policy.perspectiveVerticalFovY().has_value()) {
                    return schema::operationFail(
                        schema::AccessErrorCode::Unsupported,
                        "Perspective projection is not active."
                    );
                }
                return schema::operationOk(policy.setPerspectiveVerticalFovYClamped(value));
            }
        };

        struct CameraOrthographicSizeLens {
            using Value                     = core::f32;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(::delta::grfx::camera::Projection const &projection) {
                auto const value = ::delta::grfx::camera::ProjectionPolicyView{projection}.orthographicVerticalSize();
                if (!value.has_value()) {
                    return schema::propertyLensReadFail<Value>(
                        schema::AccessErrorCode::Unsupported,
                        "Orthographic projection is not active."
                    );
                }
                return schema::propertyLensReadOk(*value);
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(
                ::delta::grfx::camera::Projection &projection,
                Value const                       &value
            ) {
                auto policy = ::delta::grfx::camera::ProjectionPolicy{projection};
                if (!policy.orthographicVerticalSize().has_value()) {
                    return schema::operationFail(
                        schema::AccessErrorCode::Unsupported,
                        "Orthographic projection is not active."
                    );
                }
                return schema::operationOk(policy.setOrthographicVerticalSizeClamped(value));
            }
        };

        struct CameraNearPlaneLens {
            using Value                     = core::f32;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(::delta::grfx::camera::Projection const &projection) {
                return schema::propertyLensReadOk(::delta::grfx::camera::nearPlane(projection));
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(
                ::delta::grfx::camera::Projection &projection,
                Value const                       &value
            ) {
                return schema::operationOk(::delta::grfx::camera::ProjectionPolicy{projection}.setNearPlaneClamped(value));
            }
        };

        struct CameraFarPlaneLens {
            using Value                     = core::f32;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(::delta::grfx::camera::Projection const &projection) {
                return schema::propertyLensReadOk(::delta::grfx::camera::farPlane(projection));
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(
                ::delta::grfx::camera::Projection &projection,
                Value const                       &value
            ) {
                return schema::operationOk(::delta::grfx::camera::ProjectionPolicy{projection}.setFarPlaneClamped(value));
            }
        };

        struct CameraAspectRatioLens {
            using Value                     = core::f32;
            static constexpr bool kWritable = false;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(::delta::grfx::camera::Projection const &projection) {
                return schema::propertyLensReadOk(::delta::grfx::camera::aspectRatio(projection));
            }
        };

        using CameraProjectionModeBinding =
            schema::MemberPropertyLensBinding<scene::CameraComponent, &scene::CameraComponent::projection, CameraProjectionModeLens>;
        using CameraPerspectiveFovBinding =
            schema::MemberPropertyLensBinding<scene::CameraComponent, &scene::CameraComponent::projection, CameraPerspectiveFovLens>;
        using CameraOrthographicSizeBinding = schema::
            MemberPropertyLensBinding<scene::CameraComponent, &scene::CameraComponent::projection, CameraOrthographicSizeLens>;
        using CameraNearPlaneBinding =
            schema::MemberPropertyLensBinding<scene::CameraComponent, &scene::CameraComponent::projection, CameraNearPlaneLens>;
        using CameraFarPlaneBinding =
            schema::MemberPropertyLensBinding<scene::CameraComponent, &scene::CameraComponent::projection, CameraFarPlaneLens>;
        using CameraAspectRatioBinding =
            schema::MemberPropertyLensBinding<scene::CameraComponent, &scene::CameraComponent::projection, CameraAspectRatioLens>;

        constexpr std::array<schema::EnumOptionDesc, 2> kProjectionModeOptions{
            schema::EnumOptionDesc{ .id = "Perspective",  .label = "Perspective"},
            schema::EnumOptionDesc{.id = "Orthographic", .label = "Orthographic"},
        };

        constexpr std::array<schema::VisibilityConditionDesc, 1> kVisibleWhenPerspective{
            schema::VisibilityConditionDesc{.property_id = "scene.camera.projection.mode", .equals = "Perspective"},
        };

        constexpr std::array<schema::VisibilityConditionDesc, 1> kVisibleWhenOrthographic{
            schema::VisibilityConditionDesc{.property_id = "scene.camera.projection.mode", .equals = "Orthographic"},
        };

        constexpr std::array<schema::PropertySchema, 6> kCameraProperties{
            schema::withEnumOptions(
                schema::boundEnum<CameraProjectionModeBinding>(
                    "scene.camera.projection.mode",
                    schema::ui("Camera/Projection", "Projection Type", schema::PropertyUiControl::ComboBox, 0)
                ),
                std::span{kProjectionModeOptions}
            ),
            schema::withVisibleIf(
                schema::boundFloat<CameraPerspectiveFovBinding>(
                    "scene.camera.projection.fov_y",
                    schema::ui("Camera/Projection", "FOV", schema::PropertyUiControl::DragFloat, 1)
                ),
                std::span{kVisibleWhenPerspective}
            ),
            schema::withVisibleIf(
                schema::boundFloat<CameraOrthographicSizeBinding>(
                    "scene.camera.projection.orthographic_size",
                    schema::ui("Camera/Projection", "Size", schema::PropertyUiControl::DragFloat, 2)
                ),
                std::span{kVisibleWhenOrthographic}
            ),
            schema::boundFloat<CameraNearPlaneBinding>(
                "scene.camera.projection.near_plane",
                schema::ui("Camera/Clipping", "Near", schema::PropertyUiControl::DragFloat, 10)
            ),
            schema::boundFloat<CameraFarPlaneBinding>(
                "scene.camera.projection.far_plane",
                schema::ui("Camera/Clipping", "Far", schema::PropertyUiControl::DragFloat, 11)
            ),
            schema::readonlyBoundFloat<CameraAspectRatioBinding>(
                "scene.camera.projection.aspect_ratio",
                schema::ui("Camera/Clipping", "Aspect", schema::PropertyUiControl::TextValue, 12)
            ),
        };

        constexpr std::array<schema::ActionSchema, 1> kCameraActions{
            schema::commandAction(
                "scene.camera.reset",
                schema::actionUi("Camera", "Action", 100),
                "scene.camera.reset"
            ),
        };

    } // namespace

    scene::ComponentSchema cameraComponentSchema() noexcept {
        return scene::ComponentSchema{
            scene::SceneComponentKind::Extension,
            schema::ComponentSchema{
                                    "scene.camera",
                                    "Camera",
                                    core::typeInfo<scene::CameraComponent>(),
                                    std::span{kCameraProperties},
                                    std::span{kCameraActions},
                                    },
            true,
            true,
        };
    }

    void registerCameraSceneFeature(scene::SceneComponentRegistryBuilder &registry) {
        registry.add(
            scene::sceneComponentDesc<scene::CameraComponent>(
                cameraComponentSchema(),
                scene::SceneComponentRegistrationOptions{
                    .has       = scene::hasCamera,
                    .removable = cameraComponentRemovable,
                }
            )
        );
    }

} // namespace delta::grfx::feature
