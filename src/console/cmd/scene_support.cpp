#include "console/cmd/scene_support.hpp"

#include "core/result.hpp"

#include <string>

#include "console/cmd/command_support.hpp"

namespace delta::grfx::console {

    CommandResult loadHeadlessSession(
        CommandInvocation const     &invocation,
        HeadlessSceneCommandAdapter &session
    ) {
        std::string const *scene_path = optionValue(invocation, "scene");
        if (scene_path == nullptr || scene_path->empty()) {
            return failureResult(2, "--scene is required.", "schema");
        }

        core::Status const status = session.loadScene(*scene_path);
        if (!core::ok(status)) {
            return failureResult(1, "Scene load failed: " + status.error().message, "io");
        }
        return {};
    }

} // namespace delta::grfx::console
