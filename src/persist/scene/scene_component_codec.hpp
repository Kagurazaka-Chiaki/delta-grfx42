#ifndef DELTA_GRFX_PERSIST_SCENE_SCENE_COMPONENT_CODEC_HPP
#define DELTA_GRFX_PERSIST_SCENE_SCENE_COMPONENT_CODEC_HPP

#include "core/result.hpp"
#include "scene/entity.hpp"

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "io/json.hpp"

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::persist::scene {

    struct PendingParentLink {
        grfx::scene::EntityGuid child;
        grfx::scene::EntityGuid parent;
    };

    class SceneReadContext {
      public:
        void                           setPath(std::string path);
        [[nodiscard]] std::string_view path() const noexcept;

        void                                               bindEntity(grfx::scene::EntityGuid guid, grfx::scene::EntityId entity);
        [[nodiscard]] std::optional<grfx::scene::EntityId> entityFromGuid(
            grfx::scene::EntityGuid guid
        ) const noexcept;

        void                                             addPendingParent(grfx::scene::EntityGuid child, grfx::scene::EntityGuid parent);
        [[nodiscard]] std::span<PendingParentLink const> pendingParentLinks() const noexcept;

      private:
        std::string                                                            path_;
        std::vector<std::pair<grfx::scene::EntityGuid, grfx::scene::EntityId>> entities_;
        std::vector<PendingParentLink>                                         pending_parent_links_;
    };

    class SceneWriteContext {
      public:
        void                           setPath(std::string path);
        [[nodiscard]] std::string_view path() const noexcept;

      private:
        std::string path_;
    };

    class SceneComponentCodec {
      public:
        virtual ~SceneComponentCodec() = default;

        [[nodiscard]] virtual std::string_view componentId() const noexcept = 0;

        [[nodiscard]] virtual bool hasComponent(
            grfx::scene::World const &world,
            grfx::scene::EntityId     entity
        ) const = 0;

        [[nodiscard]] virtual core::Result<io::json::Value> writeJson(
            grfx::scene::World const &world,
            grfx::scene::EntityId     entity,
            SceneWriteContext        &context
        ) const = 0;

        [[nodiscard]] virtual core::Status readJsonAndApply(
            grfx::scene::World    &world,
            grfx::scene::EntityId  entity,
            io::json::Value const &json,
            SceneReadContext      &context
        ) const = 0;
    };

} // namespace delta::grfx::persist::scene

#endif // DELTA_GRFX_PERSIST_SCENE_SCENE_COMPONENT_CODEC_HPP
