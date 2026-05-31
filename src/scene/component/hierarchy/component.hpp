#ifndef DELTA_GRFX_SCENE_COMPONENT_HIERARCHY_COMPONENT_HPP
#define DELTA_GRFX_SCENE_COMPONENT_HIERARCHY_COMPONENT_HPP

#include "scene/entity.hpp"

#include <optional>

namespace delta::grfx::scene {

    // HierarchyComponent 只保存实体的直接 parent；children 由查询快照临时构建。
    // 没有该组件，或 parent == nullopt，都表示实体位于场景树 root。
    struct HierarchyComponent {
        std::optional<EntityId> parent;

        [[nodiscard]] bool operator==(HierarchyComponent const &) const noexcept = default;
    };

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_COMPONENT_HIERARCHY_COMPONENT_HPP
