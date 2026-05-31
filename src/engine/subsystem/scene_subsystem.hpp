#ifndef DELTA_GRFX_ENGINE_SUBSYSTEM_SCENE_SUBSYSTEM_HPP
#define DELTA_GRFX_ENGINE_SUBSYSTEM_SCENE_SUBSYSTEM_HPP

#include "engine/subsystem.hpp"
#include "scene/server.hpp"
#include "scene/world.hpp"

namespace delta::grfx {

    class AssetSubsystem;

    // SceneSubsystem 负责 scene 域生命周期和跨 subsystem 依赖协调。
    // 外部场景操作通过 SceneServer 进入，底层语义状态仍由 World 保存。
    class SceneSubsystem : public Subsystem {
      public:
        using Subsystem::startup;

        SceneSubsystem();

        void startup(AssetSubsystem &asset);
        void shutdown() override;
        void update(float dt) override;

        [[nodiscard]] scene::SceneServer const &server() const noexcept;
        [[nodiscard]] scene::SceneServer       &server() noexcept;
        [[nodiscard]] scene::World const       &world() const;
        [[nodiscard]] scene::World             &world();

      private:
        AssetSubsystem    *asset_ = nullptr;
        scene::World       world_;
        scene::SceneServer server_;
    };

} // namespace delta::grfx

#endif // DELTA_GRFX_ENGINE_SUBSYSTEM_SCENE_SUBSYSTEM_HPP
