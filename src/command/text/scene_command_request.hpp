#ifndef DELTA_GRFX_COMMAND_TEXT_SCENE_COMMAND_REQUEST_HPP
#define DELTA_GRFX_COMMAND_TEXT_SCENE_COMMAND_REQUEST_HPP

#include "scene/hierarchy.hpp"

#include <optional>
#include <string>
#include <variant>

namespace delta::grfx::command::text {

    struct SceneTreeRequest {};

    struct SelectRequest {
        std::string entity_ref;
    };

    // ReparentRequest 只保存用户输入的文本引用；child_ref / parent_ref 会在具体 session 中结合当前 World 解析。
    struct ReparentRequest {
        std::string         child_ref;
        std::string         parent_ref;
        scene::ReparentMode mode = scene::ReparentMode::KeepWorld;
    };

    struct CameraResetRequest {
        std::optional<std::string> entity_ref;
    };

    struct UndoRequest {};

    struct RedoRequest {};

    // SceneCommandRequest 是文本命令的 typed request，接近轻量 AST；它不是执行结果，也不持有 EntityId。
    using SceneCommandRequest =
        std::variant<SceneTreeRequest, SelectRequest, ReparentRequest, CameraResetRequest, UndoRequest, RedoRequest>;

} // namespace delta::grfx::command::text

#endif // DELTA_GRFX_COMMAND_TEXT_SCENE_COMMAND_REQUEST_HPP
