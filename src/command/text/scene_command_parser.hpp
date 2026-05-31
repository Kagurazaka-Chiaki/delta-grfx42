#ifndef DELTA_GRFX_COMMAND_TEXT_SCENE_COMMAND_PARSER_HPP
#define DELTA_GRFX_COMMAND_TEXT_SCENE_COMMAND_PARSER_HPP

#include "command/text/scene_command_request.hpp"
#include "core/result.hpp"

#include <string_view>

#include "console/core/invocation.hpp"

namespace delta::grfx::command::text {

    // 解析 CLI、editor console、future REPL 共用的 scene command body。
    // 这里只检查命令形状与枚举值，不访问 World；--scene / --output 由 CLI adapter 单独校验。
    [[nodiscard]] core::Result<SceneCommandRequest> parseSceneCommand(console::CommandInvocation const &invocation);

    [[nodiscard]] core::Result<scene::ReparentMode> parseReparentMode(std::string_view text);

} // namespace delta::grfx::command::text

#endif // DELTA_GRFX_COMMAND_TEXT_SCENE_COMMAND_PARSER_HPP
