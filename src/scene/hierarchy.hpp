#ifndef DELTA_GRFX_SCENE_HIERARCHY_HPP
#define DELTA_GRFX_SCENE_HIERARCHY_HPP

#include "math/matrix.hpp"
#include "scene/entity.hpp"
#include "scene/query.hpp"
#include "scene/validation.hpp"

#include <cstddef>
#include <optional>
#include <unordered_map>
#include <vector>

namespace delta::grfx::scene {

    class World;

    struct EntityIdHash {
        [[nodiscard]] std::size_t operator()(EntityId entity) const noexcept;
    };

    struct SceneTreeNodeView {
        EntitySummary           summary;
        std::optional<EntityId> parent;
        std::vector<EntityId>   children;
    };

    struct SceneTreeSnapshot {
        std::vector<EntityId>                                         roots;
        std::unordered_map<EntityId, SceneTreeNodeView, EntityIdHash> nodes;
    };

    enum class ReparentMode {
        KeepLocal,
        KeepWorld,
    };

    [[nodiscard]] std::optional<EntityId> parentOf(World const &world, EntityId entity) noexcept;
    [[nodiscard]] SceneTreeSnapshot       buildSceneTreeSnapshot(World const &world);
    [[nodiscard]] ValidationStatus        validateHierarchy(World const &world);
    [[nodiscard]] ValidationStatus        canSetParent(
        World const            &world,
        EntityId                child,
        std::optional<EntityId> parent
    );
    [[nodiscard]] std::optional<math::Mat4x4> localToWorldMatrix(World const &world, EntityId entity);
    [[nodiscard]] ValidationStatus            setParent(
        World                  &world,
        EntityId                child,
        std::optional<EntityId> parent,
        ReparentMode            mode
    );

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_HIERARCHY_HPP
