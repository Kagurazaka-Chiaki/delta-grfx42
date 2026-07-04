#include "editor/imgui/inspectors/property_schema_edit_controller.hpp"

#include "editor/imgui/inspectors/property_schema.hpp"
#include "editor/imgui/inspectors/property_schema_drawer_registry.hpp"
#include "scene/schema_world_adapter.hpp"
#include "scene/world.hpp"

#include <utility>

#include "schema/runtime/registry.hpp"

namespace delta::grfx::editor::imgui {
    namespace {

        struct PreviewWriteOutcome {
            bool ok      = false;
            bool changed = false;
        };

        [[nodiscard]] bool isEditing(
            std::optional<scene::EntityId> const &edit_entity,
            std::string const                    &edit_component_id,
            std::string const                    &edit_property_id,
            scene::EntityId                       entity,
            PropertyHandle const                 &handle
        ) {
            return edit_entity == entity && edit_component_id == handle.componentId() &&
                   edit_property_id == handle.propertyId();
        }

        void setCommittedPropertyEdit(
            EditorComponentEditReport &result,
            PropertyHandle const      &handle,
            schema::PropertyValue      before_value,
            schema::PropertyValue      after_value
        ) {
            result.schema_property_edit = SchemaPropertyEditPayload{
                .component_id = std::string{handle.componentId()},
                .property_id  = std::string{handle.propertyId()},
                .before_value = std::move(before_value),
                .after_value  = std::move(after_value),
            };
        }

        [[nodiscard]] PreviewWriteOutcome writePreview(
            schema::SchemaRegistry const      &registry,
            scene::ScenePropertyAccessContext &access,
            PropertyEditPayload const         &payload,
            scene::World                      &world
        ) {
            if (payload.edit_policy != schema::PropertyEditPolicy::ReadWrite ||
                payload.commit_mode == EditorPropertyCommitMode::Readonly) {
                return {};
            }

            schema::PropertyAccessContext        property_context = access.propertyContext();
            schema::SchemaOperationOutcome const write_result     = registry.writeProperty(
                payload.component_id,
                payload.property_id,
                property_context,
                payload.value
            );
            if (!core::ok(write_result.status)) {
                return {};
            }
            if (!core::ok(access.commit(world))) {
                return {};
            }
            return PreviewWriteOutcome{.ok = true, .changed = write_result.changed};
        }

    } // namespace

    void EditorPropertyEditController::apply(
        schema::SchemaRegistry const      &registry,
        scene::ScenePropertyAccessContext &access,
        PropertyHandle const              &handle,
        PropertyInteraction const         &interaction,
        scene::World                      &world,
        scene::EntityId                    entity,
        EditorComponentEditReport         &result
    ) {
        if (!interaction.handled || handle.readonly()) {
            return;
        }
        if (interaction.canceled) {
            cancel(registry, access, handle, world);
            return;
        }

        switch (handle.presentation().commit_mode) {
            case EditorPropertyCommitMode::Immediate:
            case EditorPropertyCommitMode::DropCommit:
                if (interaction.changed &&
                    commitImmediate(registry, access, handle, world, interaction.edited_value, result) &&
                    interaction.frame_static_mesh_after_commit) {
                    result.frame_static_mesh_after_commit = true;
                }
                return;
            case EditorPropertyCommitMode::DragCommit:
            case EditorPropertyCommitMode::TextCommit:
                if (interaction.activated) {
                    schema::PropertyValue before_value;
                    if (core::ok(handle.read(before_value).status)) {
                        beginEdit(entity, handle, std::move(before_value));
                    }
                }
                if (interaction.changed) {
                    if (!isEditing(edit_entity_, edit_component_id_, edit_property_id_, entity, handle)) {
                        schema::PropertyValue before_value;
                        if (core::ok(handle.read(before_value).status)) {
                            beginEdit(entity, handle, std::move(before_value));
                        }
                    }
                    (void) commitLive(registry, access, handle, world, interaction.edited_value, result);
                }
                if (interaction.deactivated_after_edit) {
                    finishEdit(registry, access, handle, world, entity, result);
                }
                return;
            case EditorPropertyCommitMode::ActionCommit:
            case EditorPropertyCommitMode::Readonly:
                return;
        }
    }

    void EditorPropertyEditController::clear() {
        edit_entity_.reset();
        edit_component_id_.clear();
        edit_property_id_.clear();
        edit_start_value_.reset();
    }

    void EditorPropertyEditController::beginEdit(
        scene::EntityId       entity,
        PropertyHandle const &handle,
        schema::PropertyValue before_value
    ) {
        if (isEditing(edit_entity_, edit_component_id_, edit_property_id_, entity, handle)) {
            return;
        }

        clear();
        edit_entity_       = entity;
        edit_component_id_ = handle.componentId();
        edit_property_id_  = handle.propertyId();
        edit_start_value_  = std::move(before_value);
    }

    void EditorPropertyEditController::finishEdit(
        schema::SchemaRegistry const      &registry,
        scene::ScenePropertyAccessContext &access,
        PropertyHandle const              &handle,
        scene::World                      &world,
        scene::EntityId                    entity,
        EditorComponentEditReport         &result
    ) {
        if (!isEditing(edit_entity_, edit_component_id_, edit_property_id_, entity, handle) || !edit_start_value_.has_value()) {
            return;
        }

        schema::PropertyValue after_value;
        if (core::ok(handle.read(after_value).status) && *edit_start_value_ != after_value) {
            (void) writePreview(registry, access, handle.makeEditPayload(*edit_start_value_), world);
            setCommittedPropertyEdit(result, handle, *edit_start_value_, std::move(after_value));
            result.changed = true;
        }
        clear();
    }

    bool EditorPropertyEditController::commitImmediate(
        schema::SchemaRegistry const      &registry,
        scene::ScenePropertyAccessContext &access,
        PropertyHandle const              &handle,
        scene::World                      &world,
        schema::PropertyValue const       &edited_value,
        EditorComponentEditReport         &result
    ) {
        schema::PropertyValue actual_before;
        if (!core::ok(handle.read(actual_before).status)) {
            actual_before = edited_value;
        }
        PreviewWriteOutcome const write_result =
            writePreview(registry, access, handle.makeEditPayload(edited_value), world);
        if (!write_result.ok) {
            return false;
        }

        schema::PropertyValue after_value;
        if (core::ok(handle.read(after_value).status) && actual_before != after_value) {
            (void) writePreview(registry, access, handle.makeEditPayload(actual_before), world);
            setCommittedPropertyEdit(result, handle, std::move(actual_before), std::move(after_value));
            result.changed = true;
        }
        return write_result.changed;
    }

    bool EditorPropertyEditController::commitLive(
        schema::SchemaRegistry const      &registry,
        scene::ScenePropertyAccessContext &access,
        PropertyHandle const              &handle,
        scene::World                      &world,
        schema::PropertyValue const       &edited_value,
        EditorComponentEditReport         &result
    ) {
        PreviewWriteOutcome const write_result =
            writePreview(registry, access, handle.makeEditPayload(edited_value), world);
        if (!write_result.ok) {
            return false;
        }

        result.changed = result.changed || write_result.changed;
        return write_result.changed;
    }

    void EditorPropertyEditController::cancel(
        schema::SchemaRegistry const      &registry,
        scene::ScenePropertyAccessContext &access,
        PropertyHandle const              &handle,
        scene::World                      &world
    ) {
        if (!edit_start_value_.has_value()) {
            return;
        }
        (void) writePreview(registry, access, handle.makeEditPayload(*edit_start_value_), world);
        clear();
    }

} // namespace delta::grfx::editor::imgui
