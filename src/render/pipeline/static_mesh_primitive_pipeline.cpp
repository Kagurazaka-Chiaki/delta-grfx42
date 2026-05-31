#include "render/pipeline/static_mesh_primitive_pipeline.hpp"

#include "asset/asset_server.hpp"
#include "core/logger.hpp"
#include "render/pipeline/static_mesh_program.hpp"
#include "render/pipeline/static_mesh_shaders.hpp"
#include "rhi/graphics_pipeline.hpp"
#include "rhi/resource_set.hpp"

#include <utility>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] rhi::RasterState primitiveRasterState(RenderDebugOptions const &debug_options) noexcept {
            return rhi::RasterState{
                .fill_mode  = debug_options.static_mesh_raster == StaticMeshRasterMode::Wireframe
                                ? rhi::RasterFillMode::Wireframe
                                : rhi::RasterFillMode::Solid,
                .cull_mode  = rhi::CullMode::None,
                .front_face = rhi::FrontFace::CounterClockwise,
            };
        }

        [[nodiscard]] bool primitiveShaderNeedsReload(asset::AssetReloadState state) noexcept {
            return state == asset::AssetReloadState::Changed || state == asset::AssetReloadState::Missing;
        }

    } // namespace

    StaticMeshPrimitivePipeline::~StaticMeshPrimitivePipeline() {
        shutdown();
    }

    core::Status StaticMeshPrimitivePipeline::initialize(
        asset::AssetServer const &asset_server,
        shader::ShaderToolchain   shader_toolchain,
        RenderDebugOptions        debug_options
    ) {
        StaticMeshShaderSourcesResult const sources = resolveStaticMeshShaderSources(asset_server, shader_toolchain, debug_options);
        if (!core::ok(sources)) {
            return core::fail(sources.error());
        }

        rhi::GraphicsPipeline pipeline;
        core::Status const    create_status =
            createStaticMeshPipelineProgram(*sources, pipeline, primitiveRasterState(debug_options));
        if (!core::ok(create_status)) {
            return core::fail(create_status.error());
        }

        asset::AssetReloadTracker vertex_tracker;
        core::Status const        vertex_track_status = vertex_tracker.track(
            asset_server,
            sources->vertex_shader.canonical_uri
        );
        if (!core::ok(vertex_track_status)) {
            return core::fail(
                vertex_track_status.error().code,
                "Failed to track primitive vertex shader reload state '" +
                    sources->vertex_shader.canonical_uri + "': " + vertex_track_status.error().message
            );
        }

        asset::AssetReloadTracker fragment_tracker;
        core::Status const        fragment_track_status = fragment_tracker.track(
            asset_server,
            sources->fragment_shader.canonical_uri
        );
        if (!core::ok(fragment_track_status)) {
            return core::fail(
                fragment_track_status.error().code,
                "Failed to track primitive fragment shader reload state '" +
                    sources->fragment_shader.canonical_uri + "': " + fragment_track_status.error().message
            );
        }

        pipeline_.swap(pipeline);
        asset_server_          = &asset_server;
        toolchain_             = shader_toolchain;
        debug_options_         = std::move(debug_options);
        vertex_shader_         = sources->vertex_shader;
        fragment_shader_       = sources->fragment_shader;
        vertex_tracker_        = std::move(vertex_tracker);
        fragment_tracker_      = std::move(fragment_tracker);
        reload_failure_logged_ = false;
        return {};
    }

    void StaticMeshPrimitivePipeline::shutdown() {
        pipeline_.destroy();
        asset_server_          = nullptr;
        toolchain_             = shader::ShaderToolchain::Glsl;
        debug_options_         = {};
        vertex_shader_         = {};
        fragment_shader_       = {};
        vertex_tracker_        = {};
        fragment_tracker_      = {};
        reload_failure_logged_ = false;
    }

    void StaticMeshPrimitivePipeline::reloadIfNeeded() {
        if (asset_server_ == nullptr || !pipeline_.isValid()) {
            return;
        }

        asset::AssetReloadState const vertex_state   = vertex_tracker_.poll();
        asset::AssetReloadState const fragment_state = fragment_tracker_.poll();
        if (vertex_state == asset::AssetReloadState::Missing ||
            fragment_state == asset::AssetReloadState::Missing) {
            if (!reload_failure_logged_) {
                DELTA_GRFX_LOG_ERROR(
                    "Cannot reload primitive shader pipeline because a shader file is missing. vertex='{}', fragment='{}'",
                    vertex_shader_.canonical_uri,
                    fragment_shader_.canonical_uri
                );
                reload_failure_logged_ = true;
            }
            return;
        }

        if (!primitiveShaderNeedsReload(vertex_state) && !primitiveShaderNeedsReload(fragment_state)) {
            return;
        }

        reload_failure_logged_                      = false;
        StaticMeshShaderSourcesResult const sources = resolveStaticMeshShaderSources(*asset_server_, toolchain_, debug_options_);
        if (!core::ok(sources)) {
            acceptReloadTimestamp();
            if (!reload_failure_logged_) {
                DELTA_GRFX_LOG_ERROR(
                    "Failed to resolve primitive shader pipeline during reload. vertex='{}', fragment='{}': {}",
                    vertex_shader_.canonical_uri,
                    fragment_shader_.canonical_uri,
                    sources.error().message
                );
                reload_failure_logged_ = true;
            }
            return;
        }

        rhi::GraphicsPipeline reloaded_pipeline;
        core::Status const    create_status =
            createStaticMeshPipelineProgram(*sources, reloaded_pipeline, primitiveRasterState(debug_options_));
        if (!core::ok(create_status)) {
            acceptReloadTimestamp();
            if (!reload_failure_logged_) {
                DELTA_GRFX_LOG_ERROR(
                    "Failed to reload primitive shader pipeline. vertex='{}', fragment='{}': {}",
                    vertex_shader_.canonical_uri,
                    fragment_shader_.canonical_uri,
                    create_status.error().message
                );
                reload_failure_logged_ = true;
            }
            return;
        }

        pipeline_.swap(reloaded_pipeline);
        vertex_shader_         = sources->vertex_shader;
        fragment_shader_       = sources->fragment_shader;
        reload_failure_logged_ = false;
        acceptReloadTimestamp();
        DELTA_GRFX_LOG_INFO(
            "Reloaded primitive shader pipeline. vertex='{}', fragment='{}'",
            vertex_shader_.canonical_uri,
            fragment_shader_.canonical_uri
        );
    }

    core::Status StaticMeshPrimitivePipeline::setDebugOptions(RenderDebugOptions options) {
        if (asset_server_ == nullptr || !pipeline_.isValid()) {
            debug_options_ = std::move(options);
            return {};
        }

        StaticMeshShaderSourcesResult const sources = resolveStaticMeshShaderSources(*asset_server_, toolchain_, options);
        if (!core::ok(sources)) {
            return core::fail(sources.error());
        }

        rhi::GraphicsPipeline pipeline;
        core::Status const    create_status =
            createStaticMeshPipelineProgram(*sources, pipeline, primitiveRasterState(options));
        if (!core::ok(create_status)) {
            return core::fail(create_status.error());
        }

        asset::AssetReloadTracker vertex_tracker;
        core::Status const        vertex_track_status = vertex_tracker.track(
            *asset_server_,
            sources->vertex_shader.canonical_uri
        );
        if (!core::ok(vertex_track_status)) {
            return core::fail(
                vertex_track_status.error().code,
                "Failed to track primitive vertex shader reload state '" +
                    sources->vertex_shader.canonical_uri + "': " + vertex_track_status.error().message
            );
        }

        asset::AssetReloadTracker fragment_tracker;
        core::Status const        fragment_track_status = fragment_tracker.track(
            *asset_server_,
            sources->fragment_shader.canonical_uri
        );
        if (!core::ok(fragment_track_status)) {
            return core::fail(
                fragment_track_status.error().code,
                "Failed to track primitive fragment shader reload state '" +
                    sources->fragment_shader.canonical_uri + "': " + fragment_track_status.error().message
            );
        }

        pipeline_.swap(pipeline);
        debug_options_         = std::move(options);
        vertex_shader_         = sources->vertex_shader;
        fragment_shader_       = sources->fragment_shader;
        vertex_tracker_        = std::move(vertex_tracker);
        fragment_tracker_      = std::move(fragment_tracker);
        reload_failure_logged_ = false;
        return {};
    }

    void StaticMeshPrimitivePipeline::bind() {
        pipeline_.bind();
    }

    void StaticMeshPrimitivePipeline::unbind() {
        pipeline_.unbind();
    }

    core::Status StaticMeshPrimitivePipeline::bindResourceSet(rhi::ResourceSet const &resource_set) const {
        return pipeline_.bindResourceSet(resource_set);
    }

    bool StaticMeshPrimitivePipeline::isValid() const {
        return pipeline_.isValid();
    }

    void StaticMeshPrimitivePipeline::acceptReloadTimestamp() {
        vertex_tracker_.acceptCurrentTimestamp();
        fragment_tracker_.acceptCurrentTimestamp();
    }

} // namespace delta::grfx::render
