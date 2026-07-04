#include "scene/component/transform/schema.hpp"

#include "core/reflection.hpp"
#include "math/lie/so3.hpp"
#include "math/vector.hpp"
#include "scene/component/registration.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/reflection.hpp"

#include <array>
#include <span>

#include "schema/action.hpp"
#include "schema/component.hpp"
#include "schema/definition/property_builder.hpp"
#include "schema/property.hpp"
#include "schema/property_lens.hpp"
#include "schema/value.hpp"

namespace delta::grfx::scene::detail {
    namespace {

        struct TransformRotationVectorLens {
            using Value                     = schema::Vec3Value;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(math::SO3 const &rotation) {
                math::Vec3 const value = rotation.log();
                return schema::propertyLensReadOk(Value{value.x, value.y, value.z});
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(math::SO3 &rotation, Value const &value) {
                math::SO3 const before = rotation;
                rotation               = math::SO3::exp(math::Vec3{value.x, value.y, value.z});
                return schema::operationOk(before != rotation);
            }
        };

        using TransformRotationVectorBinding = schema::
            MemberPropertyLensBinding<TransformComponent, &TransformComponent::rotation, TransformRotationVectorLens>;

        constexpr std::array<schema::ActionSchema, 0> kNoActions{};

        constexpr std::array<schema::PropertySchema, 3> kTransformProperties{
            schema::reflectedVec3(
                "scene.transform.translation",
                "translation",
                schema::ui("Transform", "Translation", schema::PropertyUiControl::DragVec3, 0)
            ),
            schema::field<TransformRotationVectorBinding>("scene.transform.rotation_vector")
                .ui("Transform", "Rotation Vector", 1)
                .derived()
                .build(),
            schema::reflectedVec3(
                "scene.transform.scale",
                "scale",
                schema::ui("Transform", "Scale", schema::PropertyUiControl::DragVec3, 2)
            ),
        };

    } // namespace

    ComponentSchema transformComponentSchema() noexcept {
        return ComponentSchema{
            SceneComponentKind::Transform,
            schema::ComponentSchema{
                                    "scene.transform",
                                    "Transform",
                                    core::typeInfo<TransformComponent>(),
                                    std::span{kTransformProperties},
                                    std::span{kNoActions},
                                    },
            true,
            false,
        };
    }

    void registerTransformFeature(SceneComponentRegistryBuilder &registry) {
        registry.add(sceneComponentDesc<TransformComponent>(transformComponentSchema()));
    }

} // namespace delta::grfx::scene::detail
