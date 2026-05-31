#ifndef DELTA_GRFX_RENDER_PIPELINE_STATIC_MESH_PRIMITIVE_PIPELINE_HPP
#define DELTA_GRFX_RENDER_PIPELINE_STATIC_MESH_PRIMITIVE_PIPELINE_HPP

#include "asset/reload_tracker.hpp"
#include "core/result.hpp"
#include "render/core/debug_options.hpp"
#include "rhi/graphics_pipeline.hpp"
#include "shader/source.hpp"

namespace delta::grfx::rhi {
    class ResourceSet;
}

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {

    // StaticMeshPrimitivePipeline 持有 primitive shader program 及其 polling reload 状态。
    class StaticMeshPrimitivePipeline {
      public:
        StaticMeshPrimitivePipeline()                                               = default;
        StaticMeshPrimitivePipeline(StaticMeshPrimitivePipeline const &)            = delete;
        StaticMeshPrimitivePipeline &operator=(StaticMeshPrimitivePipeline const &) = delete;
        StaticMeshPrimitivePipeline(StaticMeshPrimitivePipeline &&)                 = delete;
        StaticMeshPrimitivePipeline &operator=(StaticMeshPrimitivePipeline &&)      = delete;
        ~StaticMeshPrimitivePipeline();

        [[nodiscard]] core::Status initialize(
            asset::AssetServer const &asset_server,
            shader::ShaderToolchain   shader_toolchain,
            RenderDebugOptions        debug_options = {}
        );
        void                       shutdown();
        void                       reloadIfNeeded();
        [[nodiscard]] core::Status setDebugOptions(RenderDebugOptions options);

        void                       bind();
        void                       unbind();
        [[nodiscard]] core::Status bindResourceSet(rhi::ResourceSet const &resource_set) const;

        [[nodiscard]] bool isValid() const;

      private:
        void acceptReloadTimestamp();

        asset::AssetServer const *asset_server_ = nullptr;
        rhi::GraphicsPipeline     pipeline_;
        shader::ShaderToolchain   toolchain_ = shader::ShaderToolchain::Glsl;
        RenderDebugOptions        debug_options_;
        shader::ShaderSourceRef   vertex_shader_;
        shader::ShaderSourceRef   fragment_shader_;
        asset::AssetReloadTracker vertex_tracker_;
        asset::AssetReloadTracker fragment_tracker_;
        bool                      reload_failure_logged_ = false;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_PIPELINE_STATIC_MESH_PRIMITIVE_PIPELINE_HPP
