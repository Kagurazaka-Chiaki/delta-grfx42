#ifndef DELTA_GRFX_RUNTIME_ACCESS_HPP
#define DELTA_GRFX_RUNTIME_ACCESS_HPP

namespace delta::grfx {

    class AssetSubsystem;
    class InputSubsystem;
    class RenderSubsystem;
    class SceneSubsystem;

    namespace asset {
        class AssetServer;
    }

    namespace input {
        struct InputSnapshot;
    }

    namespace render {
        class RenderServer;
    }

    namespace scene {
        class SceneServer;
        class World;
    } // namespace scene

} // namespace delta::grfx

namespace delta::grfx::runtime {

    // RuntimeAccess 是外部 runtime 代码访问引擎能力的受控视图。
    // 它不拥有 subsystem，也不把 server / subsystem 伪装成同一种 service。
    class RuntimeAccess {
      public:
        RuntimeAccess(
            AssetSubsystem  &asset,
            SceneSubsystem  &scene,
            RenderSubsystem &render,
            InputSubsystem  &input
        ) noexcept;

        [[nodiscard]] asset::AssetServer       &assets() noexcept;
        [[nodiscard]] asset::AssetServer const &assets() const noexcept;

        [[nodiscard]] scene::SceneServer       &scene() noexcept;
        [[nodiscard]] scene::SceneServer const &scene() const noexcept;

        [[nodiscard]] scene::World       &world() noexcept;
        [[nodiscard]] scene::World const &world() const noexcept;

        [[nodiscard]] render::RenderServer       &render() noexcept;
        [[nodiscard]] render::RenderServer const &render() const noexcept;

        [[nodiscard]] input::InputSnapshot const &input() const noexcept;

      private:
        AssetSubsystem  *asset_  = nullptr;
        SceneSubsystem  *scene_  = nullptr;
        RenderSubsystem *render_ = nullptr;
        InputSubsystem  *input_  = nullptr;
    };

} // namespace delta::grfx::runtime

#endif // DELTA_GRFX_RUNTIME_ACCESS_HPP
