#ifndef DELTA_GRFX_ENGINE_SUBSYSTEM_RENDER_SUBSYSTEM_HPP
#define DELTA_GRFX_ENGINE_SUBSYSTEM_RENDER_SUBSYSTEM_HPP

#include "core/result.hpp"
#include "engine/subsystem.hpp"
#include "render/core/debug_options.hpp"
#include "render/core/frame_id.hpp"
#include "render/server/render_server.hpp"
#include "shader/source.hpp"

namespace delta::grfx {

    class AssetSubsystem;
    class Window;
    class WindowSubsystem;

    namespace scene {
        class World;
    }

    enum class RenderBackend {
        OpenGL,
        Soft,
        Vulkan,
    };

    struct RenderSubsystemDesc {
        RenderBackend                backend          = RenderBackend::OpenGL;
        shader::ShaderToolchain      shader_toolchain = shader::ShaderToolchain::Glsl;
        render::RenderDebugOptions   debug            = {};
        render::RenderOverlayOptions overlay          = {};
        int                          swap_interval    = 1;
    };

    // RenderSubsystem 负责渲染能力的生命周期和跨 subsystem 依赖协调。
    // 渲染资源、视口请求和提交状态的权威职责由 RenderServer 承担。
    class RenderSubsystem : public Subsystem {
      public:
        using Subsystem::startup;

        core::Status startup(RenderSubsystemDesc desc, WindowSubsystem &window, AssetSubsystem &asset);
        void         shutdown() override;
        void         beginFrame() override;
        void         render(scene::World const &world);
        void         endFrame() override;

        [[nodiscard]] Window                     &window();
        [[nodiscard]] render::RenderServer       &server() noexcept;
        [[nodiscard]] render::RenderServer const &server() const noexcept;

      private:
        WindowSubsystem     *window_ = nullptr;
        render::RenderServer server_;
        render::FrameId      next_frame_id_ = 1;
        bool                 initialized_   = false;
    };

} // namespace delta::grfx

#endif // DELTA_GRFX_ENGINE_SUBSYSTEM_RENDER_SUBSYSTEM_HPP
