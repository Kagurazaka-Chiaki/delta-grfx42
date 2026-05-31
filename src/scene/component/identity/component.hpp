#ifndef DELTA_GRFX_SCENE_COMPONENT_IDENTITY_COMPONENT_HPP
#define DELTA_GRFX_SCENE_COMPONENT_IDENTITY_COMPONENT_HPP

#include "scene/entity.hpp"

#include <string>

namespace delta::grfx::scene {

    // IdentityComponent 是世界状态的一部分，保存实体面向工具、AI 和序列化的身份信息。
    struct IdentityComponent {
        EntityGuid  guid;
        std::string name;
        std::string stable_path;

        [[nodiscard]] bool operator==(IdentityComponent const &) const noexcept = default;
    };

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_COMPONENT_IDENTITY_COMPONENT_HPP
