#ifndef DELTA_GRFX_CONSOLE_CMD_SCENE_SUPPORT_HPP
#define DELTA_GRFX_CONSOLE_CMD_SCENE_SUPPORT_HPP

#include "console/adapter/headless/scene.hpp"
#include "console/core/invocation.hpp"
#include "console/core/result.hpp"

namespace delta::grfx::console {

    [[nodiscard]] CommandResult loadHeadlessSession(
        CommandInvocation const     &invocation,
        HeadlessSceneCommandAdapter &session
    );

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_CMD_SCENE_SUPPORT_HPP
