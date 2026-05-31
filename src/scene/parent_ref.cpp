#include "scene/parent_ref.hpp"

#include "core/result.hpp"
#include "scene/entity_ref.hpp"
#include "scene/world.hpp"

#include <optional>
#include <string_view>

namespace delta::grfx::scene {

    bool isRootParentRef(std::string_view ref) noexcept {
        return ref == "root";
    }

    core::Result<std::optional<EntityId>> resolveParentRef(World const &world, std::string_view ref) {
        if (isRootParentRef(ref)) {
            return std::optional<EntityId>{};
        }

        core::Result<EntityId> const entity = resolveEntityRef(world, ref);
        if (!core::ok(entity)) {
            return core::fail(entity.error());
        }
        return std::optional<EntityId>{*entity};
    }

} // namespace delta::grfx::scene
