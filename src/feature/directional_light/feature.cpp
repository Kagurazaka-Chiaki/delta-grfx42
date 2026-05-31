#include "command/scene/component_command_binding.hpp"

#include "feature/builtin.hpp"
#include "feature/directional_light/component.hpp"
#include "feature/directional_light/persist.hpp"

namespace delta::grfx::feature {
    void registerDirectionalLightSceneFeature(scene::SceneComponentRegistryBuilder &registry);

    core::Status registerDirectionalLightFeature(FeatureRegistrationTargets &targets) {
        registerDirectionalLightSceneFeature(targets.scene);
        command::componentCommandBinding<scene::DirectionalLightComponent>(targets.command, scene::SceneComponentKind::Extension)
            .schemaId("scene.directional_light")
            .changeFlags(command::CommandChangeFlags::DirectionalLight)
            .setComponentCommand("Edit Directional Light")
            .commit();
        return scene::registerDirectionalLightScenePersistCodec(targets.scene_persist);
    }

} // namespace delta::grfx::feature
