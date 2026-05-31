#include "command/scene/executor.hpp"

#include "command/core/context.hpp"
#include "scene/world.hpp"

#include <memory>
#include <string_view>
#include <utility>

namespace delta::grfx::command {

    SceneCommandExecutor::SceneCommandExecutor() {
        registerCommonActions();
    }

    bool SceneCommandExecutor::registerAction(CommandRegistry::ActionDesc desc) {
        return dispatcher_.registerAction(std::move(desc));
    }

    SceneCommandResult SceneCommandExecutor::executeCommand(
        scene::World            &world,
        SelectionState          &selection,
        std::unique_ptr<Command> command
    ) {
        CommandContext context{
            .world     = world,
            .selection = selection,
        };
        return SceneCommandResult{.flags = dispatcher_.executeCommand(std::move(command), context)};
    }

    SceneCommandResult SceneCommandExecutor::executeAction(
        scene::World    &world,
        SelectionState  &selection,
        std::string_view action_id
    ) {
        CommandContext context{
            .world     = world,
            .selection = selection,
        };
        return SceneCommandResult{.flags = dispatcher_.executeAction(action_id, context)};
    }

    SceneCommandResult SceneCommandExecutor::undo(scene::World &world, SelectionState &selection) {
        CommandContext context{
            .world     = world,
            .selection = selection,
        };
        return SceneCommandResult{.flags = dispatcher_.undo(context)};
    }

    SceneCommandResult SceneCommandExecutor::redo(scene::World &world, SelectionState &selection) {
        CommandContext context{
            .world     = world,
            .selection = selection,
        };
        return SceneCommandResult{.flags = dispatcher_.redo(context)};
    }

    bool SceneCommandExecutor::canUndo() const noexcept {
        return dispatcher_.canUndo();
    }

    bool SceneCommandExecutor::canRedo() const noexcept {
        return dispatcher_.canRedo();
    }

    std::string_view SceneCommandExecutor::undoName() const noexcept {
        return dispatcher_.undoName();
    }

    std::string_view SceneCommandExecutor::redoName() const noexcept {
        return dispatcher_.redoName();
    }

    std::string_view SceneCommandExecutor::actionName(std::string_view action_id) const {
        return dispatcher_.actionName(action_id);
    }

    void SceneCommandExecutor::clear() noexcept {
        dispatcher_.clear();
    }

    void SceneCommandExecutor::registerCommonActions() {
        (void) dispatcher_.registerAction(
            {
                .id           = "edit.undo",
                .display_name = "Undo",
                .callback =
                    [this](CommandContext &context) {
                        return dispatcher_.undo(context);
                    },
            }
        );
        (void) dispatcher_.registerAction(
            {
                .id           = "edit.redo",
                .display_name = "Redo",
                .callback =
                    [this](CommandContext &context) {
                        return dispatcher_.redo(context);
                    },
            }
        );
    }

} // namespace delta::grfx::command
