#ifndef DELTA_GRFX_RENDER_SERVER_RENDER_SERVER_HPP
#define DELTA_GRFX_RENDER_SERVER_RENDER_SERVER_HPP

#include "asset/model/model_product_cache.hpp"
#include "core/result.hpp"
#include "core/types.hpp"
#include "render/cache/ibl_cache.hpp"
#include "render/cache/static_mesh_gpu_cache.hpp"
#include "render/cache/static_mesh_texture_cache.hpp"
#include "render/core/debug_options.hpp"
#include "render/core/prepared_render_frame.hpp"
#include "render/core/render_submission.hpp"
#include "render/debug/debug_texture_view_request.hpp"
#include "render/debug/frame_debug_registry.hpp"
#include "render/debug/frame_debug_snapshot.hpp"
#include "render/draw/debug_grid_draw.hpp"
#include "render/draw/debug_line_draw.hpp"
#include "render/draw/debug_texture_view_draw.hpp"
#include "render/draw/skybox_draw.hpp"
#include "render/draw/static_mesh_draw.hpp"
#include "render/draw/tone_map_draw.hpp"
#include "render/material/static_mesh_material_resolver.hpp"
#include "render/resource/material.hpp"
#include "render/resource/pipeline.hpp"
#include "render/resource/render_resource_registry.hpp"
#include "render/resource/shader.hpp"
#include "render/server/viewport_render_target.hpp"
#include "render/view/view_family.hpp"
#include "shader/source.hpp"

#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {

    struct ViewportRenderTargetDesc {
        char const *viewport_name = "";
        int         width         = 1;
        int         height        = 1;
    };

    struct ViewportRenderTargetState {
        core::u32 texture_id = 0;
        bool      available  = false;
    };

    // RenderServer 是 render 域的后端权威，拥有渲染请求、视口目标和提交状态。
    // 主路径只消费 RenderSubmission，不读取场景 World。
    class RenderServer {
      public:
        RenderServer()                                = default;
        RenderServer(RenderServer const &)            = delete;
        RenderServer &operator=(RenderServer const &) = delete;
        RenderServer(RenderServer &&)                 = delete;
        RenderServer &operator=(RenderServer &&)      = delete;
        ~RenderServer();

        core::Status initialize(
            asset::AssetServer const &asset_server,
            shader::ShaderToolchain   shader_toolchain,
            RenderDebugOptions        debug_options   = {},
            RenderOverlayOptions      overlay_options = {}
        );
        void shutdown();
        void beginFrame();
        void render(RenderSubmission const &submission);

        [[nodiscard]] ShaderModuleHandle     createShaderModule(ShaderModuleDesc const &desc);
        [[nodiscard]] GraphicsPipelineHandle createGraphicsPipeline(GraphicsPipelineDesc const &desc);
        [[nodiscard]] MaterialHandle         createMaterial(MaterialDesc const &desc);

        [[nodiscard]] ViewportRenderTargetState          prepareViewportRenderTarget(ViewportRenderTargetDesc const &desc);
        void                                             submitPreparedViewportRequest(RenderViewportRequest request);
        bool                                             presentViewportToDefaultFramebuffer(char const *viewport_name, FramebufferSize destination_size) const;
        [[nodiscard]] core::Result<RenderTargetReadback> readViewportColorRgba8(char const *viewport_name) const;
        void                                             setMaterialOverride(std::string canonical_uri, MaterialDesc const &desc);
        void                                             clearMaterialOverride(std::string_view canonical_uri);
        [[nodiscard]] core::Status                       setDebugOptions(RenderDebugOptions options);
        void                                             setOverlayOptions(RenderOverlayOptions options) noexcept;
        void                                             setDebugTextureViewRequest(std::optional<DebugTextureViewRequest> request) noexcept;

        [[nodiscard]] RenderDebugOptions const              &debugOptions() const noexcept;
        [[nodiscard]] RenderOverlayOptions const            &overlayOptions() const noexcept;
        [[nodiscard]] std::optional<DebugTextureViewRequest> debugTextureViewRequest() const noexcept;
        [[nodiscard]] ViewFamily const                      &viewFamily() const noexcept;
        [[nodiscard]] ViewFamily const                      &lastCompletedViewFamily() const noexcept;
        [[nodiscard]] FrameDebugSnapshot const              &lastCompletedFrameDebugSnapshot() const noexcept;
        [[nodiscard]] std::span<RenderViewportRequest const> pendingViewportRequests() const noexcept;

      private:
        struct ViewportSurface {
            std::string          viewport_name;
            ViewportRenderTarget render_target;
        };

        [[nodiscard]] ViewportSurface       *findViewportSurface(char const *viewport_name) noexcept;
        [[nodiscard]] ViewportSurface const *findViewportSurface(char const *viewport_name) const noexcept;
        [[nodiscard]] ViewportSurface       *findOrCreateViewportSurface(char const *viewport_name);
        [[nodiscard]] static bool            isValidViewportTargetSize(int width, int height) noexcept;
        [[nodiscard]] PreparedRenderFrame    prepareFrame(RenderFrameData const &frame_data);
        void                                 appendModelStaticMeshItems(RenderFrameData &frame_data);

        StaticMeshDraw                                static_mesh_draw_;
        StaticMeshMaterialResolver                    static_mesh_material_resolver_;
        asset::model::ModelProductCache               model_product_cache_;
        StaticMeshGpuCache                            static_mesh_gpu_cache_;
        StaticMeshTextureCache                        static_mesh_texture_cache_;
        SkyboxDraw                                    skybox_draw_;
        DebugGridDraw                                 debug_grid_draw_;
        DebugLineDraw                                 debug_line_draw_;
        DebugTextureViewDraw                          debug_texture_view_draw_;
        ToneMapDraw                                   tone_map_draw_;
        IblCache                                      ibl_cache_;
        RenderDebugOptions                            debug_options_;
        RenderOverlayOptions                          overlay_options_;
        std::optional<DebugTextureViewRequest>        debug_texture_view_request_;
        RenderResourceRegistry                        resources_;
        FrameDebugRegistry                            frame_debug_registry_;
        FrameDebugSnapshot                            last_completed_frame_debug_snapshot_;
        ViewFamily                                    view_family_;
        ViewFamily                                    last_completed_view_family_;
        std::vector<RenderViewportRequest>            viewport_requests_;
        std::vector<std::unique_ptr<ViewportSurface>> viewport_surfaces_;
        bool                                          initialized_ = false;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_SERVER_RENDER_SERVER_HPP
