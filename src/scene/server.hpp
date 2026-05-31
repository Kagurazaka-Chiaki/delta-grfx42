#ifndef DELTA_GRFX_SCENE_SERVER_HPP
#define DELTA_GRFX_SCENE_SERVER_HPP

#include "scene/component/registry.hpp"
#include "scene/entity.hpp"
#include "scene/entity_preset.hpp"
#include "scene/world.hpp"

#include <cassert>
#include <utility>

namespace delta::grfx::scene {

    // SceneServer 是 scene 域的运行时服务入口，隐藏 component registry 装配细节。
    // World 仍是底层语义状态容器，保留显式 registry API 给引擎内部和测试使用。
    class SceneServer {
      public:
        SceneServer(World &world, SceneComponentRegistry const &registry) noexcept
            : world_(&world)
            , registry_(&registry) {
        }

        [[nodiscard]] EntityId spawn(EntityPreset preset) {
            assert(world_ != nullptr);
            assert(registry_ != nullptr);
            return world_->spawn(*registry_, std::move(preset));
        }

        [[nodiscard]] EntityId spawn(EntityPresetBuilder &builder) {
            assert(world_ != nullptr);
            assert(registry_ != nullptr);
            return world_->spawn(*registry_, builder);
        }

        [[nodiscard]] EntityId spawn(EntityPresetBuilder &&builder) {
            assert(world_ != nullptr);
            assert(registry_ != nullptr);
            return world_->spawn(*registry_, std::move(builder));
        }

        [[nodiscard]] World &world() noexcept {
            assert(world_ != nullptr);
            return *world_;
        }

        [[nodiscard]] World const &world() const noexcept {
            assert(world_ != nullptr);
            return *world_;
        }

      private:
        World                        *world_    = nullptr;
        SceneComponentRegistry const *registry_ = nullptr;
    };

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_SERVER_HPP
