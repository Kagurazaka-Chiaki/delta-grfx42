#ifndef DELTA_GRFX_SCENE_PARENT_REF_HPP
#define DELTA_GRFX_SCENE_PARENT_REF_HPP

#include "core/result.hpp"
#include "scene/entity.hpp"

#include <optional>
#include <string_view>

namespace delta::grfx::scene {

    class World;

    // "root" 是文本命令公开的父节点引用，表示将实体 detach 到场景根。
    [[nodiscard]] bool isRootParentRef(std::string_view ref) noexcept;

    // Parent ref 解析需要当前 World，因此放在 scene 层；command/text parser 不能执行这一步。
    [[nodiscard]] core::Result<std::optional<EntityId>> resolveParentRef(World const &world, std::string_view ref);

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_PARENT_REF_HPP
