#include "command/scene/component_command_binding.hpp"

#include "feature/builtin.hpp"
#include "feature/camera/component.hpp"
#include "feature/camera/persist.hpp"

namespace delta::grfx::feature {
    void registerCameraSceneFeature(scene::SceneComponentRegistryBuilder &registry);

    core::Status registerCameraFeature(FeatureRegistrationTargets &targets) {
        registerCameraSceneFeature(targets.scene);
        command::componentCommandBinding<scene::CameraComponent>(targets.command, scene::SceneComponentKind::Extension)
            .schemaId("scene.camera")
            .changeFlags(command::CommandChangeFlags::Camera)
            .setComponentCommand("Edit Camera Projection")
            .commit();
        return scene::registerCameraScenePersistCodec(targets.scene_persist);
    }

} // namespace delta::grfx::feature
