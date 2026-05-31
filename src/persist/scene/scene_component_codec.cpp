#include "persist/scene/scene_component_codec.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace delta::grfx::persist::scene {

    void SceneReadContext::setPath(std::string path) {
        path_ = std::move(path);
    }

    std::string_view SceneReadContext::path() const noexcept {
        return path_;
    }

    void SceneReadContext::bindEntity(grfx::scene::EntityGuid guid, grfx::scene::EntityId entity) {
        for (auto &[bound_guid, bound_entity]: entities_) {
            if (bound_guid == guid) {
                bound_entity = entity;
                return;
            }
        }
        entities_.push_back(std::pair{guid, entity});
    }

    std::optional<grfx::scene::EntityId> SceneReadContext::entityFromGuid(
        grfx::scene::EntityGuid guid
    ) const noexcept {
        for (auto const &[bound_guid, entity]: entities_) {
            if (bound_guid == guid) {
                return entity;
            }
        }
        return std::nullopt;
    }

    void SceneReadContext::addPendingParent(grfx::scene::EntityGuid child, grfx::scene::EntityGuid parent) {
        pending_parent_links_.push_back(PendingParentLink{
            .child  = child,
            .parent = parent,
        });
    }

    std::span<PendingParentLink const> SceneReadContext::pendingParentLinks() const noexcept {
        return pending_parent_links_;
    }

    void SceneWriteContext::setPath(std::string path) {
        path_ = std::move(path);
    }

    std::string_view SceneWriteContext::path() const noexcept {
        return path_;
    }

} // namespace delta::grfx::persist::scene
