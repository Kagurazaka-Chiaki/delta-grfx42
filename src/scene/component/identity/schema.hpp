#ifndef DELTA_GRFX_SCENE_COMPONENT_IDENTITY_SCHEMA_HPP
#define DELTA_GRFX_SCENE_COMPONENT_IDENTITY_SCHEMA_HPP

#include "scene/schema.hpp"

namespace delta::grfx::scene {
    class SceneComponentRegistryBuilder;
}

namespace delta::grfx::scene::detail {

    [[nodiscard]] ComponentSchema identityComponentSchema() noexcept;
    void                          registerIdentityFeature(SceneComponentRegistryBuilder &registry);

} // namespace delta::grfx::scene::detail

#endif // DELTA_GRFX_SCENE_COMPONENT_IDENTITY_SCHEMA_HPP
