#include "command/scene/component_command_binding.hpp"

#include "feature/builtin.hpp"
#include "feature/model/component.hpp"
#include "feature/model/persist.hpp"

namespace delta::grfx::feature {
    void registerModelSceneFeature(scene::SceneComponentRegistryBuilder &registry);

    core::Status registerModelFeature(FeatureRegistrationTargets &targets) {
        registerModelSceneFeature(targets.scene);
        command::componentCommandBinding<scene::ModelComponent>(targets.command, scene::SceneComponentKind::Extension)
            .schemaId("scene.model")
            .changeFlags(command::CommandChangeFlags::StaticMesh)
            .setComponentCommand("Edit Model")
            .commit();
        return scene::registerModelScenePersistCodec(targets.scene_persist);
    }

} // namespace delta::grfx::feature
