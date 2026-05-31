#include "command/scene/component_command_binding.hpp"

#include "feature/builtin.hpp"
#include "feature/skybox/component.hpp"
#include "feature/skybox/persist.hpp"

namespace delta::grfx::feature {
    void registerSkyboxSceneFeature(scene::SceneComponentRegistryBuilder &registry);

    core::Status registerSkyboxFeature(FeatureRegistrationTargets &targets) {
        registerSkyboxSceneFeature(targets.scene);
        command::componentCommandBinding<scene::SkyboxComponent>(targets.command, scene::SceneComponentKind::Extension)
            .schemaId("scene.skybox")
            .changeFlags(command::CommandChangeFlags::Skybox)
            .setComponentCommand("Edit Skybox")
            .commit();
        return scene::registerSkyboxScenePersistCodec(targets.scene_persist);
    }

} // namespace delta::grfx::feature
