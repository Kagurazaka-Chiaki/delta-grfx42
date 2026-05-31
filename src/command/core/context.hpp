#ifndef DELTA_GRFX_COMMAND_CONTEXT_HPP
#define DELTA_GRFX_COMMAND_CONTEXT_HPP

#include "scene/entity.hpp"

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::command {

    struct SelectionState {
        scene::EntityId entity;

        [[nodiscard]] constexpr bool hasSelection() const noexcept {
            return entity.isValid();
        }
    };

    // CommandContext 汇集命令执行所需的当前语义状态。
    // 它不是全局服务定位器，新增字段应代表明确、可验证的 mutation 边界。
    struct CommandContext {
        scene::World   &world;
        SelectionState &selection;
    };

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_CONTEXT_HPP
