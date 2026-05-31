#ifndef DELTA_GRFX_SCENE_QUERY_HPP
#define DELTA_GRFX_SCENE_QUERY_HPP

#include "core/type_id.hpp"
#include "scene/entity.hpp"
#include "scene/schema.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace delta::grfx::scene {

    class World;
    class SceneComponentRegistry;

    struct EntitySummary {
        EntityId    entity;
        EntityGuid  guid;
        std::string display_name;
        bool        alive = false;
    };

    // ComponentSummary 是 query/UI 层针对实体当前 component 状态生成的轻量快照。
    // 它服务展示和选择，不拥有 schema 事实；需要权威定义时回到 SceneComponentDesc/registry。
    struct ComponentSummary {
        SceneComponentKind kind;
        std::string_view   schema_id;
        core::TypeId       type_id;
        std::string_view   display_name;
        bool               editable  = false;
        bool               removable = false;
    };

    [[nodiscard]] std::vector<EntitySummary>    queryEntities(World const &world);
    [[nodiscard]] std::optional<EntitySummary>  queryEntity(World const &world, EntityId entity);
    [[nodiscard]] std::vector<ComponentSummary> queryComponents(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry
    );

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_QUERY_HPP
