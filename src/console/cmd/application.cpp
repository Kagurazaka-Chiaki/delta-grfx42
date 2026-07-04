#include "console/cmd/application.hpp"

#include "console/cmd/app_run.hpp"
#include "console/cmd/asset_inspect.hpp"
#include "console/cmd/camera_reset.hpp"
#include "console/cmd/render_shot.hpp"
#include "console/cmd/reparent.hpp"
#include "console/cmd/scene_tree.hpp"
#include "console/core/kernel.hpp"

namespace delta::grfx::console {

    void registerApplicationCommands(ConsoleKernel &kernel) {
        registerAppRunCommands(kernel);
        registerRenderShotCommand(kernel);
        registerSceneTreeCommand(kernel);
        registerReparentCommand(kernel);
        registerCameraResetCommand(kernel);
        registerAssetInspectCommand(kernel);
    }

} // namespace delta::grfx::console
