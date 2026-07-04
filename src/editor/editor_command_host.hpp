#ifndef DELTA_GRFX_EDITOR_EDITOR_COMMAND_HOST_HPP
#define DELTA_GRFX_EDITOR_EDITOR_COMMAND_HOST_HPP

#include "command/scene/executor.hpp"
#include "editor/editor_selection.hpp"
#include "scene/entity.hpp"
#include "scene/hierarchy.hpp"

#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "schema/value.hpp"

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::schema {
    class SchemaRegistry;
}

namespace delta::grfx::editor {

    // EditorCommandHost 是 editor 侧 command 入口，集中管理 action、history 和 context 构造。
    // 它不是 subsystem；生命周期仍由持有它的 editor layer 管理。
    class EditorCommandHost {
      public:
        EditorCommandHost();

        [[nodiscard]] command::CommandChangeFlags executeAction(
            scene::World    &world,
            EditorSelection &selection,
            std::string_view action_id
        );
        [[nodiscard]] command::CommandChangeFlags resetCamera(
            scene::World    &world,
            EditorSelection &selection,
            scene::EntityId  target_entity
        );
        [[nodiscard]] command::CommandChangeFlags resetCameraPose(
            scene::World    &world,
            EditorSelection &selection,
            scene::EntityId  target_entity
        );
        [[nodiscard]] command::CommandChangeFlags reparentEntity(
            scene::World                  &world,
            EditorSelection               &selection,
            scene::EntityId                entity,
            std::optional<scene::EntityId> parent
        );
        [[nodiscard]] command::CommandChangeFlags reparentEntityWithMode(
            scene::World                  &world,
            EditorSelection               &selection,
            scene::EntityId                entity,
            std::optional<scene::EntityId> parent,
            scene::ReparentMode            mode
        );
        [[nodiscard]] command::CommandChangeFlags setSchemaProperty(
            scene::World                 &world,
            EditorSelection              &selection,
            schema::SchemaRegistry const &registry,
            scene::EntityId               entity,
            std::string                   component_id,
            std::string                   property_id,
            schema::PropertyValue         before_value,
            schema::PropertyValue         after_value
        );

        [[nodiscard]] bool             canUndo() const noexcept;
        [[nodiscard]] bool             canRedo() const noexcept;
        [[nodiscard]] std::string_view undoName() const noexcept;
        [[nodiscard]] std::string_view redoName() const noexcept;
        [[nodiscard]] std::string_view actionName(std::string_view action_id) const;

      private:
        [[nodiscard]] command::CommandChangeFlags executeCommand(
            scene::World                     &world,
            EditorSelection                  &selection,
            std::unique_ptr<command::Command> command
        );

        void registerCommandActions();

        command::SceneCommandExecutor executor_;
    };

} // namespace delta::grfx::editor

#endif // DELTA_GRFX_EDITOR_EDITOR_COMMAND_HOST_HPP
