#ifndef DELTA_GRFX_HEADLESS_SCENE_SESSION_HPP
#define DELTA_GRFX_HEADLESS_SCENE_SESSION_HPP

#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "command/scene/executor.hpp"
#include "command/text/scene_command_request.hpp"
#include "core/result.hpp"
#include "scene/hierarchy.hpp"
#include "scene/world.hpp"

#include <filesystem>
#include <string_view>
#include <vector>

namespace delta::grfx::headless {

    struct HeadlessCommandResult {
        core::Status                status;
        std::vector<std::string>    stdout_lines;
        command::CommandChangeFlags flags = command::CommandChangeFlags::None;
        bool                        dirty = false;

        [[nodiscard]] bool succeeded() const noexcept {
            return core::ok(status);
        }
    };

    class SceneCommandSession {
      public:
        [[nodiscard]] core::Status loadScene(std::filesystem::path const &path);
        [[nodiscard]] core::Status saveScene(std::filesystem::path const &path);

        [[nodiscard]] HeadlessCommandResult sceneTree() const;
        [[nodiscard]] HeadlessCommandResult select(std::string_view entity_ref);
        [[nodiscard]] HeadlessCommandResult reparent(
            std::string_view    child_ref,
            std::string_view    parent_ref,
            scene::ReparentMode mode
        );
        [[nodiscard]] HeadlessCommandResult execute(command::text::SceneCommandRequest const &request);

        [[nodiscard]] bool dirty() const noexcept;

      private:
        scene::World                  world_;
        command::SelectionState       selection_;
        command::SceneCommandExecutor executor_;
        std::filesystem::path         scene_path_;
        bool                          dirty_ = false;
    };

} // namespace delta::grfx::headless

#endif // DELTA_GRFX_HEADLESS_SCENE_SESSION_HPP
