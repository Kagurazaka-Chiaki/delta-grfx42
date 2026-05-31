#ifndef DELTA_GRFX_SCENE_COMPONENT_TRANSFORM_SCHEMA_HPP
#define DELTA_GRFX_SCENE_COMPONENT_TRANSFORM_SCHEMA_HPP

#include "scene/schema.hpp"

namespace delta::grfx::scene {
    class SceneComponentRegistryBuilder;
}

namespace delta::grfx::scene::detail {

    [[nodiscard]] ComponentSchema transformComponentSchema() noexcept;
    void                          registerTransformFeature(SceneComponentRegistryBuilder &registry);

} // namespace delta::grfx::scene::detail

#endif // DELTA_GRFX_SCENE_COMPONENT_TRANSFORM_SCHEMA_HPP
