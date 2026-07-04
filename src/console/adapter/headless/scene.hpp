#ifndef DELTA_GRFX_CONSOLE_ADAPTER_HEADLESS_SCENE_HPP
#define DELTA_GRFX_CONSOLE_ADAPTER_HEADLESS_SCENE_HPP

#include "command/text/scene_command_request.hpp"
#include "core/result.hpp"
#include "scene/hierarchy.hpp"

#include <filesystem>
#include <string_view>

#include "console/core/result.hpp"
#include "headless/scene_session.hpp"

namespace delta::grfx::console {

    // HeadlessSceneCommandAdapter 只负责把中性 headless session 结果转换成 console frontend 结果。
    // 它不拥有 World，也不实现 scene mutation；真正的执行语义在 headless::SceneCommandSession。
    class HeadlessSceneCommandAdapter {
      public:
        [[nodiscard]] core::Status loadScene(std::filesystem::path const &path);
        [[nodiscard]] core::Status saveScene(std::filesystem::path const &path);

        [[nodiscard]] CommandReport sceneTree() const;
        [[nodiscard]] CommandReport select(std::string_view entity_ref);
        [[nodiscard]] CommandReport reparent(
            std::string_view    child_ref,
            std::string_view    parent_ref,
            scene::ReparentMode mode
        );
        [[nodiscard]] CommandReport resetCamera(std::string_view entity_ref);
        [[nodiscard]] CommandReport execute(command::text::SceneCommandRequest const &request);

        [[nodiscard]] bool dirty() const noexcept;

      private:
        headless::SceneCommandSession session_;
    };

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_ADAPTER_HEADLESS_SCENE_HPP
