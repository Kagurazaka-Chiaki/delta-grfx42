#ifndef DELTA_GRFX_RENDER_DRAW_STATIC_MESH_DRAW_HPP
#define DELTA_GRFX_RENDER_DRAW_STATIC_MESH_DRAW_HPP

#include "core/result.hpp"
#include "render/core/debug_options.hpp"
#include "render/core/render_environment.hpp"
#include "render/ibl/prepared_ibl_environment.hpp"
#include "render/item/light_item.hpp"
#include "render/item/static_mesh_item.hpp"
#include "render/pipeline/static_mesh_primitive_pipeline.hpp"
#include "render/resource/material.hpp"
#include "render/view/render_view.hpp"
#include "rhi/uniform_buffer.hpp"
#include "shader/source.hpp"

#include <span>
#include <string>
#include <string_view>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {
    class StaticMeshGpuCache;
    struct StaticMeshGpuCacheEntry;
    class StaticMeshMaterialResolver;
    class StaticMeshTextureCache;

    struct StaticMeshDrawResources {
        StaticMeshMaterialResolver *material_resolver = nullptr;
        StaticMeshGpuCache         *mesh_cache        = nullptr;
        StaticMeshTextureCache     *texture_cache     = nullptr;

        [[nodiscard]] bool isValid() const noexcept {
            return material_resolver != nullptr && mesh_cache != nullptr && texture_cache != nullptr;
        }
    };

    class StaticMeshDraw {
      public:
        StaticMeshDraw()                                  = default;
        StaticMeshDraw(StaticMeshDraw const &)            = delete;
        StaticMeshDraw &operator=(StaticMeshDraw const &) = delete;
        StaticMeshDraw(StaticMeshDraw &&)                 = delete;
        StaticMeshDraw &operator=(StaticMeshDraw &&)      = delete;
        ~StaticMeshDraw();

        core::Status initialize(
            asset::AssetServer const &asset_server,
            shader::ShaderToolchain   shader_toolchain = shader::ShaderToolchain::Glsl,
            RenderDebugOptions        debug_options    = {}
        );
        void                       shutdown();
        [[nodiscard]] core::Status setDebugOptions(RenderDebugOptions options);
        void                       draw(
            RenderView const                     &view,
            std::span<StaticMeshRenderItem const> render_items,
            std::span<DirectionalLightItem const> directional_lights,
            std::span<PointLightItem const>       point_lights,
            RenderEnvironment const              &environment,
            PreparedIblEnvironment const         &prepared_ibl,
            StaticMeshDrawResources               resources
        );

      private:
        [[nodiscard]] MaterialDesc resolveMaterialForSlot(
            StaticMeshRenderItem const    &item,
            StaticMeshGpuCacheEntry const &mesh,
            core::usize                    material_slot_index,
            StaticMeshMaterialResolver    &material_resolver
        );

        StaticMeshPrimitivePipeline primitive_pipeline_;
        rhi::UniformBuffer          view_uniform_buffer_;
        rhi::UniformBuffer          environment_uniform_buffer_;
        rhi::UniformBuffer          primitive_uniform_buffer_;
        RenderDebugOptions          debug_options_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_DRAW_STATIC_MESH_DRAW_HPP
