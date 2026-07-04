#include "editor/editor_command_host.hpp"

#include "camera/camera.hpp"
#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "command/property/schema_set_property.hpp"
#include "command/scene/reparent.hpp"
#include "editor/editor_selection.hpp"
#include "scene/entity.hpp"
#include "scene/validation.hpp"
#include "scene/world.hpp"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "feature/builtin.hpp"
#include "feature/camera/commands.hpp"
#include "feature/camera/world_camera.hpp"
#include "schema/runtime/registry.hpp"

namespace delta::grfx::editor {

    EditorCommandHost::EditorCommandHost() {
        registerCommandActions();
    }

    command::CommandChangeFlags EditorCommandHost::executeCommand(
        scene::World                     &world,
        EditorSelection                  &selection,
        std::unique_ptr<command::Command> command
    ) {
        if (selection.hasSelection() && !core::ok(scene::validateEntityAlive(world, selection.entity))) {
            clearSelection(selection);
            return command::CommandChangeFlags::None;
        }

        return executor_.executeCommand(world, selection, std::move(command)).flags;
    }

    command::CommandChangeFlags EditorCommandHost::executeAction(
        scene::World    &world,
        EditorSelection &selection,
        std::string_view action_id
    ) {
        if (selection.hasSelection() && !core::ok(scene::validateEntityAlive(world, selection.entity))) {
            clearSelection(selection);
            return command::CommandChangeFlags::None;
        }

        return executor_.executeAction(world, selection, action_id).flags;
    }

    command::CommandChangeFlags EditorCommandHost::resetCamera(
        scene::World    &world,
        EditorSelection &selection,
        scene::EntityId  target_entity
    ) {
        auto const &catalog        = feature::builtinFeatureCatalog();
        auto const &scene_registry = catalog.sceneComponentRegistry();
        if (!core::ok(scene::validateHasComponent(world, target_entity, scene_registry, "scene.camera"))) {
            return command::CommandChangeFlags::None;
        }

        return executeCommand(
            world,
            selection,
            std::make_unique<command::ResetCameraCommand>(
                scene_registry,
                target_entity,
                scene::camera(world, target_entity),
                selection,
                world.settings().world_up
            )
        );
    }

    command::CommandChangeFlags EditorCommandHost::resetCameraPose(
        scene::World    &world,
        EditorSelection &selection,
        scene::EntityId  target_entity
    ) {
        auto const &catalog        = feature::builtinFeatureCatalog();
        auto const &scene_registry = catalog.sceneComponentRegistry();
        if (!core::ok(scene::validateHasComponent(world, target_entity, scene_registry, "scene.camera"))) {
            return command::CommandChangeFlags::None;
        }

        camera::Camera after_camera = scene::camera(world, target_entity);
        after_camera.setCameraToWorld(scene::defaultCameraToWorld(world));
        return executeCommand(
            world,
            selection,
            std::make_unique<command::SetCameraCommand>(
                "Reset Camera",
                scene_registry,
                target_entity,
                scene::camera(world, target_entity),
                std::move(after_camera)
            )
        );
    }

    command::CommandChangeFlags EditorCommandHost::reparentEntity(
        scene::World                  &world,
        EditorSelection               &selection,
        scene::EntityId                entity,
        std::optional<scene::EntityId> parent
    ) {
        return reparentEntityWithMode(world, selection, entity, parent, scene::ReparentMode::KeepWorld);
    }

    command::CommandChangeFlags EditorCommandHost::reparentEntityWithMode(
        scene::World                  &world,
        EditorSelection               &selection,
        scene::EntityId                entity,
        std::optional<scene::EntityId> parent,
        scene::ReparentMode            mode
    ) {
        command::CommandChangeFlags const flags = executeCommand(
            world,
            selection,
            std::make_unique<command::ReparentEntityCommand>(entity, parent, mode)
        );
        if (command::hasAny(flags)) {
            selection.entity = entity;
        }
        return flags;
    }

    command::CommandChangeFlags EditorCommandHost::setSchemaProperty(
        scene::World                 &world,
        EditorSelection              &selection,
        schema::SchemaRegistry const &registry,
        scene::EntityId               entity,
        std::string                   component_id,
        std::string                   property_id,
        schema::PropertyValue         before_value,
        schema::PropertyValue         after_value
    ) {
        auto const &catalog                    = feature::builtinFeatureCatalog();
        auto const &scene_registry             = catalog.sceneComponentRegistry();
        auto        component_command_bindings = catalog.componentCommandBindings();
        return executeCommand(
            world,
            selection,
            std::make_unique<command::SchemaSetPropertyCommand>(
                registry,
                scene_registry,
                component_command_bindings,
                entity,
                std::move(component_id),
                std::move(property_id),
                std::move(before_value),
                std::move(after_value)
            )
        );
    }

    bool EditorCommandHost::canUndo() const noexcept {
        return executor_.canUndo();
    }

    bool EditorCommandHost::canRedo() const noexcept {
        return executor_.canRedo();
    }

    std::string_view EditorCommandHost::undoName() const noexcept {
        return executor_.undoName();
    }

    std::string_view EditorCommandHost::redoName() const noexcept {
        return executor_.redoName();
    }

    std::string_view EditorCommandHost::actionName(std::string_view action_id) const {
        return executor_.actionName(action_id);
    }

    void EditorCommandHost::registerCommandActions() {
        (void) executor_.registerAction(
            {
                .id           = "camera.reset",
                .display_name = "Reset Camera",
                .callback =
                    [this](command::CommandContext &context) {
                        return resetCamera(context.world, context.selection, scene::findMainCameraEntity(context.world));
                    },
            }
        );
        (void) executor_.registerAction(
            {
                .id           = "scene.camera.reset",
                .display_name = "Reset Camera",
                .callback =
                    [this](command::CommandContext &context) {
                        if (!context.selection.hasSelection()) {
                            return command::CommandChangeFlags::None;
                        }
                        return resetCamera(context.world, context.selection, context.selection.entity);
                    },
            }
        );
    }

} // namespace delta::grfx::editor
