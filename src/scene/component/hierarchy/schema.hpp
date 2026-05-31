#ifndef DELTA_GRFX_SCENE_COMPONENT_HIERARCHY_SCHEMA_HPP
#define DELTA_GRFX_SCENE_COMPONENT_HIERARCHY_SCHEMA_HPP

#include "scene/schema.hpp"

namespace delta::grfx::scene {
    class SceneComponentRegistryBuilder;
}

namespace delta::grfx::scene::detail {

    [[nodiscard]] ComponentSchema hierarchyComponentSchema() noexcept;
    void                          registerHierarchyFeature(SceneComponentRegistryBuilder &registry);

} // namespace delta::grfx::scene::detail

#endif // DELTA_GRFX_SCENE_COMPONENT_HIERARCHY_SCHEMA_HPP
