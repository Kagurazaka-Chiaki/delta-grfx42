#include "command/scene/component_command_binding.hpp"

#include "feature/builtin.hpp"
#include "feature/point_light/component.hpp"
#include "feature/point_light/persist.hpp"

namespace delta::grfx::feature {
    void registerPointLightSceneFeature(scene::SceneComponentRegistryBuilder &registry);

    core::Status registerPointLightFeature(FeatureRegistrationTargets &targets) {
        registerPointLightSceneFeature(targets.scene);
        command::componentCommandBinding<scene::PointLightComponent>(targets.command, scene::SceneComponentKind::Extension)
            .schemaId("scene.point_light")
            .setComponentCommand("Edit Point Light")
            .commit();
        return scene::registerPointLightScenePersistCodec(targets.scene_persist);
    }

} // namespace delta::grfx::feature
