#pragma once

#include "core/result.hpp"
#include "engine/engine.hpp"      // IWYU pragma: export
#include "engine/runtime_api.hpp" // IWYU pragma: export

#include <memory>

namespace delta::grfx {

    class Application {
      public:
        explicit Application(AppConfig config = {});
        Application(Application const &)            = delete;
        Application &operator=(Application const &) = delete;
        Application(Application &&)                 = delete;
        Application &operator=(Application &&)      = delete;
        ~Application();

        core::Status initialize();
        void         shutdown();
        bool         isRunning() const;
        void         tick();
        core::Status run();
        core::Status run(runtime::RuntimeFrameCallback callback);

        bool                                        addLayer(std::unique_ptr<runtime::RuntimeLayer> layer);
        [[nodiscard]] runtime::RuntimeAccess       &runtime() noexcept;
        [[nodiscard]] runtime::RuntimeAccess const &runtime() const noexcept;
        [[nodiscard]] asset::AssetServer           &assets() noexcept;
        [[nodiscard]] asset::AssetServer const     &assets() const noexcept;
        [[nodiscard]] scene::SceneServer           &scene() noexcept;
        [[nodiscard]] scene::SceneServer const     &scene() const noexcept;
        [[nodiscard]] scene::World                 &world() noexcept;
        [[nodiscard]] scene::World const           &world() const noexcept;
        [[nodiscard]] render::RenderServer         &render() noexcept;
        [[nodiscard]] render::RenderServer const   &render() const noexcept;
        [[nodiscard]] input::InputSnapshot const   &input() const noexcept;

        int exitCode() const;

      private:
        AppConfig config_;
        Engine    engine_;
    };

} // namespace delta::grfx
