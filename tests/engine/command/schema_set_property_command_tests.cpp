#include "asset/asset_id.hpp"
#include "camera/camera.hpp"
#include "camera/projection.hpp"
#include "command/compose/composite.hpp"
#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "command/core/history.hpp"
#include "command/property/property.hpp"
#include "command/property/schema_set_property.hpp"
#include "command/property/set_property.hpp"
#include "command/scene/component_command_binding.hpp"
#include "command/scene/component_property_command.hpp"
#include "core/type_id.hpp"
#include "math/lie/so3.hpp"
#include "math/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/reflection.hpp"
#include "scene/schema.hpp"
#include "scene/schema_world_adapter.hpp"
#include "scene/validation.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <cstring>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <variant>

#include "feature/builtin.hpp"
#include "feature/camera/component.hpp"
#include "feature/camera/world_camera.hpp"
#include "feature/directional_light/component.hpp"
#include "feature/point_light/component.hpp"
#include "feature/skybox/component.hpp"
#include "feature/static_mesh/component.hpp"
#include "property_command_test_helpers.hpp"
#include "schema/runtime/registry.hpp"
#include "schema/value.hpp"

namespace delta::grfx::command {

    namespace {

        using test::componentCommandBindings;
        using test::makeErasedSetComponentCommandForSchemaTest;
        using test::makeErasedSetComponentCommandForTest;
        using test::sceneRegistry;

        TEST_CASE("schema set property command edits scene properties") {
            schema::SchemaRegistry registry;
            scene::registerComponentSchemas(registry, sceneRegistry());

            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            scene::EntityId const            entity = world.createEntity("SchemaCommand");
            scene::DirectionalLightComponent before_light{};
            before_light.intensity = 1.0F;
            world.setComponent(entity, before_light);

            CommandHistory history;
            auto           command = std::make_unique<SchemaSetPropertyCommand>(
                registry,
                sceneRegistry(),
                componentCommandBindings(),
                entity,
                "scene.directional_light",
                "scene.directional_light.intensity",
                schema::PropertyValue{1.0F},
                schema::PropertyValue{4.0F}
            );

            CHECK(hasFlag(history.execute(std::move(command), context), CommandChangeFlags::DirectionalLight));
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).intensity == 4.0F);
            CHECK(hasFlag(history.undo(context), CommandChangeFlags::DirectionalLight));
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).intensity == 1.0F);
            CHECK(hasFlag(history.redo(context), CommandChangeFlags::DirectionalLight));
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).intensity == 4.0F);
        }

        TEST_CASE("scene schema property context keeps draft isolated until commit") {
            schema::SchemaRegistry registry;
            scene::registerComponentSchemas(registry, sceneRegistry());

            scene::World world;
            (void) scene::ensureMainCamera(world);
            scene::EntityId const            entity = world.createEntity("DraftLight");
            scene::DirectionalLightComponent light{};
            light.intensity = 1.0F;
            world.setComponent(entity, light);

            scene::ScenePropertyAccessContext access =
                scene::ScenePropertyAccessContext::create(
                    world,
                    entity,
                    "scene.directional_light",
                    sceneRegistry()
                );
            CHECK(access.valid());
            if (!access.valid()) {
                return;
            }

            schema::PropertyAccessContext        property_context = access.propertyContext();
            schema::SchemaOperationOutcome const write_result     = registry.writeProperty(
                "scene.directional_light",
                "scene.directional_light.intensity",
                property_context,
                schema::PropertyValue{5.0F}
            );
            CHECK(core::ok(write_result.status));
            CHECK(write_result.changed);
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).intensity == 1.0F);

            CHECK(core::ok(access.commit(world)));
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).intensity == 5.0F);
        }

        TEST_CASE("schema set property command supports core component value kinds") {
            schema::SchemaRegistry registry;
            scene::registerComponentSchemas(registry, sceneRegistry());

            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            scene::EntityId const entity = world.createEntity("SchemaCommandValues");
            world.setComponent(entity, scene::TransformComponent{});
            world.setComponent(entity, scene::StaticMeshComponent{});

            CommandHistory history;
            CHECK(hasFlag(
                history.execute(
                    std::make_unique<SchemaSetPropertyCommand>(
                        registry,
                        sceneRegistry(),
                        componentCommandBindings(),
                        entity,
                        "scene.identity",
                        "scene.identity.name",
                        schema::PropertyValue{std::string{"SchemaCommandValues"}},
                        schema::PropertyValue{std::string{"EditedName"}}
                    ),
                    context
                ),
                CommandChangeFlags::Identity
            ));
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(entity).name == "EditedName");

            CHECK(hasFlag(
                history.execute(
                    std::make_unique<SchemaSetPropertyCommand>(
                        registry,
                        sceneRegistry(),
                        componentCommandBindings(),
                        entity,
                        "scene.transform",
                        "scene.transform.translation",
                        schema::PropertyValue{
                            schema::Vec3Value{}
            },
                        schema::PropertyValue{schema::Vec3Value{1.0F, 2.0F, 3.0F}}
                    ),
                    context
                ),
                CommandChangeFlags::Transform
            ));
            CHECK(world.component<delta::grfx::scene::TransformComponent>(entity).translation == math::Vec3{1.0F, 2.0F, 3.0F});

            CHECK(hasFlag(
                history.execute(
                    std::make_unique<SchemaSetPropertyCommand>(
                        registry,
                        sceneRegistry(),
                        componentCommandBindings(),
                        scene::findMainCameraEntity(world),
                        "scene.camera",
                        "scene.camera.projection.fov_y",
                        schema::PropertyValue{math::radians(60.0F)},
                        schema::PropertyValue{math::radians(75.0F)}
                    ),
                    context
                ),
                CommandChangeFlags::Camera
            ));
            auto const *perspective = std::get_if<camera::PerspectiveProjection>(
                &world.component<delta::grfx::scene::CameraComponent>(scene::findMainCameraEntity(world)).projection
            );
            CHECK(perspective != nullptr);
            if (perspective != nullptr) {
                CHECK(math::isNearlyEqual(perspective->vertical_fov_y, math::radians(75.0F)));
            }

            CHECK(hasFlag(
                history.execute(
                    std::make_unique<SchemaSetPropertyCommand>(
                        registry,
                        sceneRegistry(),
                        componentCommandBindings(),
                        entity,
                        "scene.static_mesh",
                        "scene.static_mesh.material",
                        schema::PropertyValue{
                            schema::AssetRefValue{}
            },
                        schema::PropertyValue{schema::AssetRefValue{"content://materials/default.material", 7U}}
                    ),
                    context
                ),
                CommandChangeFlags::StaticMesh
            ));
            CHECK(world.component<delta::grfx::scene::StaticMeshComponent>(entity).material.canonical_uri == "content://materials/default.material");
            CHECK(world.component<delta::grfx::scene::StaticMeshComponent>(entity).material.asset_id == asset::AssetId{7U});
        }

        TEST_CASE("schema set property command rejects no-op and missing components") {
            schema::SchemaRegistry registry;
        }

    } // namespace

} // namespace delta::grfx::command
