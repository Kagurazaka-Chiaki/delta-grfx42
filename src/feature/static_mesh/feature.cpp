#include "command/scene/component_command_binding.hpp"

#include "feature/builtin.hpp"
#include "feature/static_mesh/component.hpp"
#include "feature/static_mesh/persist.hpp"

namespace delta::grfx::feature {
    void registerStaticMeshSceneFeature(scene::SceneComponentRegistryBuilder &registry);

    core::Status registerStaticMeshFeature(FeatureRegistrationTargets &targets) {
        registerStaticMeshSceneFeature(targets.scene);
        command::componentCommandBinding<scene::StaticMeshComponent>(targets.command, scene::SceneComponentKind::Extension)
            .schemaId("scene.static_mesh")
            .changeFlags(command::CommandChangeFlags::StaticMesh)
            .setComponentCommand("Edit Static Mesh")
            .commit();
        return scene::registerStaticMeshScenePersistCodec(targets.scene_persist);
    }

} // namespace delta::grfx::feature
