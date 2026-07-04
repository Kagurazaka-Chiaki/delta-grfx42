#include "render/server/render_server.hpp"

#include "asset/asset_server.hpp"
#include "asset/model/model_product.hpp"
#include "render/debug/gizmo.hpp"
#include "render/debug/line.hpp"
#include "render/graph/render_graph.hpp"
#include "render/server/viewport_debug_resources.hpp"
#include "render/server/viewport_graph_builder.hpp"
#include "render/view/debug_view_override.hpp"
#include "render/view/render_view.hpp"
#include "render/view/view_family.hpp"

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

namespace delta::grfx::render {

    RenderServer::~RenderServer() {
        shutdown();
    }

    core::Status RenderServer::initialize(
        asset::AssetServer const &asset_server,
        shader::ShaderToolchain   shader_toolchain,
        RenderDebugOptions        debug_options,
        RenderOverlayOptions      overlay_options
    ) {
        if (initialized_) {
            return {};
        }

        static_mesh_material_resolver_.initialize(asset_server);
        model_product_cache_.initialize(asset_server);
        static_mesh_gpu_cache_.initialize(asset_server, model_product_cache_);
        static_mesh_texture_cache_.initialize(asset_server);

        core::Status status = static_mesh_draw_.initialize(asset_server, shader_toolchain, debug_options);
        if (!core::ok(status)) {
            shutdown();
            return core::fail(std::move(status.error()));
        }

        status = skybox_draw_.initialize(asset_server);
        if (!core::ok(status)) {
            shutdown();
            return core::fail(std::move(status.error()));
        }

        status = debug_line_draw_.initialize(asset_server);
        if (!core::ok(status)) {
            shutdown();
            return core::fail(std::move(status.error()));
        }

        status = debug_grid_draw_.initialize(asset_server);
        if (!core::ok(status)) {
            shutdown();
            return core::fail(std::move(status.error()));
        }

        status = debug_texture_view_draw_.initialize(asset_server);
        if (!core::ok(status)) {
            shutdown();
            return core::fail(std::move(status.error()));
        }

        status = tone_map_draw_.initialize(asset_server);
        if (!core::ok(status)) {
            shutdown();
            return core::fail(std::move(status.error()));
        }

        status = ibl_cache_.initialize(asset_server);
        if (!core::ok(status)) {
            shutdown();
            return core::fail(std::move(status.error()));
        }

        debug_options_   = debug_options;
        overlay_options_ = overlay_options;
        initialized_     = true;
        return {};
    }

    void RenderServer::shutdown() {
        viewport_surfaces_.clear();
        viewport_requests_.clear();
        view_family_.clear();
        last_completed_view_family_.clear();
        resources_.clear();
        ibl_cache_.shutdown();
        tone_map_draw_.shutdown();
        debug_texture_view_draw_.shutdown();
        debug_grid_draw_.shutdown();
        debug_line_draw_.shutdown();
        skybox_draw_.shutdown();
        static_mesh_texture_cache_.shutdown();
        static_mesh_gpu_cache_.shutdown();
        model_product_cache_.shutdown();
        static_mesh_material_resolver_.shutdown();
        static_mesh_draw_.shutdown();
        debug_options_   = {};
        overlay_options_ = {};
        debug_texture_view_request_.reset();
        initialized_ = false;
    }

    void RenderServer::beginFrame() {
        viewport_requests_.clear();
        view_family_.clear();
    }

    void RenderServer::render(RenderSubmission const &submission) {
        if (!initialized_) {
            return;
        }

        if (!core::ok(static_mesh_draw_.setDebugOptions(submission.debug_options))) {
            return;
        }
        debug_options_              = submission.debug_options;
        overlay_options_            = submission.overlay_options;
        debug_texture_view_request_ = submission.debug_texture_view_request;

        RenderFrameData graph_frame_data = submission.frame_data;
        appendModelStaticMeshItems(graph_frame_data);

        frame_debug_registry_.beginFrame(submission.frame_id);
        PreparedRenderFrame const  prepared_frame = prepareFrame(graph_frame_data);
        std::vector<DebugLineItem> debug_lines;
        if (submission.overlay_options.show_world_axes) {
            auto const world_axis_lines = buildWorldAxisGizmoLines();
            debug_lines.insert(debug_lines.end(), world_axis_lines.begin(), world_axis_lines.end());
        }

        for (RenderViewportRequest const &request: submission.viewport_requests) {
            ViewportSurface *surface = findViewportSurface(request.viewport_name.c_str());
            if (surface == nullptr) {
                continue;
            }

            RegisteredViewportDebugResources const debug_resources = registerViewportDebugResources(
                frame_debug_registry_,
                {
                    .viewport_name = surface->viewport_name,
                    .target_size   = surface->render_target.size(),
                    .color_texture = surface->render_target.sceneColorTextureView(),
                    .depth_texture = surface->render_target.depthTextureView(),
                }
            );

            RenderView const view = applyDebugViewOverride(request.view, request.viewport, submission.debug_options);
            view_family_.addView(
                ViewFamilyEntry{
                    .view       = view,
                    .viewport   = request.viewport,
                    .debug_name = request.viewport_name,
                }
            );

            RenderGraph graph;
            graph.reset();
            submitViewportGraph(
                graph,
                {
                    .frame_data                 = graph_frame_data,
                    .overlay_options            = submission.overlay_options,
                    .debug_texture_view_request = submission.debug_texture_view_request.has_value()
                                                    ? &*submission.debug_texture_view_request
                                                    : nullptr,
                    .prepared_frame             = prepared_frame,
                    .viewport_resources         = debug_resources.viewport_resources,
                    .viewport                   = request.viewport,
                    .debug_lines                = debug_lines,
                    .debug_registry             = frame_debug_registry_,
                }
            );

            surface->render_target.begin();
            graph.execute(
                view,
                skybox_draw_,
                static_mesh_draw_,
                StaticMeshDrawResources{
                    .material_resolver = &static_mesh_material_resolver_,
                    .mesh_cache        = &static_mesh_gpu_cache_,
                    .texture_cache     = &static_mesh_texture_cache_,
                },
                debug_grid_draw_,
                debug_line_draw_,
                debug_texture_view_draw_
            );
            surface->render_target.end();
            surface->render_target.resolveToDisplay(tone_map_draw_);
        }

        last_completed_view_family_          = view_family_;
        last_completed_frame_debug_snapshot_ = frame_debug_registry_.snapshot();
    }

    ShaderModuleHandle RenderServer::createShaderModule(ShaderModuleDesc const &desc) {
        return resources_.createShaderModule(desc);
    }

    GraphicsPipelineHandle RenderServer::createGraphicsPipeline(GraphicsPipelineDesc const &desc) {
        return resources_.createGraphicsPipeline(desc);
    }

    MaterialHandle RenderServer::createMaterial(MaterialDesc const &desc) {
        return resources_.createMaterial(desc);
    }

    ViewportRenderTargetState RenderServer::prepareViewportRenderTarget(ViewportRenderTargetDesc const &desc) {
        if (!initialized_ || !isValidViewportTargetSize(desc.width, desc.height)) {
            return {};
        }

        ViewportSurface *surface = findOrCreateViewportSurface(desc.viewport_name);
        if (surface == nullptr || !surface->render_target.resize(desc.width, desc.height)) {
            return {};
        }

        return {
            .texture_id = surface->render_target.textureId(),
            .available  = true,
        };
    }

    void RenderServer::submitPreparedViewportRequest(RenderViewportRequest request) {
        if (!isValidViewportTargetSize(request.viewport.width, request.viewport.height)) {
            return;
        }

        ViewportSurface *surface = findViewportSurface(request.viewport_name.c_str());
        if (surface == nullptr) {
            return;
        }

        request.viewport_name       = surface->viewport_name;
        auto const existing_request = std::ranges::find_if(
            viewport_requests_,
            [&request](RenderViewportRequest const &viewport_request) {
                return viewport_request.viewport_name == request.viewport_name;
            }
        );
        if (existing_request != viewport_requests_.end()) {
            *existing_request = std::move(request);
            return;
        }

        viewport_requests_.push_back(std::move(request));
    }

    bool RenderServer::presentViewportToDefaultFramebuffer(
        char const     *viewport_name,
        FramebufferSize destination_size
    ) const {
        if (!isValidViewportTargetSize(destination_size.width, destination_size.height)) {
            return false;
        }

        ViewportSurface const *surface = findViewportSurface(viewport_name);
        if (surface == nullptr) {
            return false;
        }

        surface->render_target.presentToDefaultFramebuffer(destination_size);
        return true;
    }

    core::Result<RenderTargetReadback> RenderServer::readViewportColorRgba8(char const *viewport_name) const {
        ViewportSurface const *surface = findViewportSurface(viewport_name);
        if (surface == nullptr) {
            return core::fail(core::ErrorCode::RuntimeError, "Viewport render target is not available for readback.");
        }

        return surface->render_target.readColorRgba8();
    }

    void RenderServer::setMaterialOverride(std::string canonical_uri, MaterialDesc const &desc) {
        static_mesh_material_resolver_.setOverride(std::move(canonical_uri), desc);
    }

    void RenderServer::clearMaterialOverride(std::string_view canonical_uri) {
        static_mesh_material_resolver_.clearOverride(canonical_uri);
    }

    core::Status RenderServer::setDebugOptions(RenderDebugOptions options) {
        if (!initialized_) {
            debug_options_ = std::move(options);
            return {};
        }

        core::Status const status = static_mesh_draw_.setDebugOptions(options);
        if (!core::ok(status)) {
            return core::fail(status.error());
        }

        debug_options_ = std::move(options);
        return {};
    }

    void RenderServer::setOverlayOptions(RenderOverlayOptions options) noexcept {
        overlay_options_ = std::move(options);
    }

    void RenderServer::setDebugTextureViewRequest(std::optional<DebugTextureViewRequest> request) noexcept {
        debug_texture_view_request_ = std::move(request);
    }

    RenderDebugOptions const &RenderServer::debugOptions() const noexcept {
        return debug_options_;
    }

    RenderOverlayOptions const &RenderServer::overlayOptions() const noexcept {
        return overlay_options_;
    }

    std::optional<DebugTextureViewRequest> RenderServer::debugTextureViewRequest() const noexcept {
        return debug_texture_view_request_;
    }

    ViewFamily const &RenderServer::viewFamily() const noexcept {
        return view_family_;
    }

    ViewFamily const &RenderServer::lastCompletedViewFamily() const noexcept {
        return last_completed_view_family_;
    }

    FrameDebugSnapshot const &RenderServer::lastCompletedFrameDebugSnapshot() const noexcept {
        return last_completed_frame_debug_snapshot_;
    }

    std::span<RenderViewportRequest const> RenderServer::pendingViewportRequests() const noexcept {
        return viewport_requests_;
    }

    RenderServer::ViewportSurface *RenderServer::findViewportSurface(char const *viewport_name) noexcept {
        std::string const requested_name = viewport_name != nullptr ? viewport_name : "";
        for (std::unique_ptr<ViewportSurface> const &surface: viewport_surfaces_) {
            if (surface->viewport_name == requested_name) {
                return surface.get();
            }
        }

        return nullptr;
    }

    RenderServer::ViewportSurface const *RenderServer::findViewportSurface(char const *viewport_name) const noexcept {
        std::string const requested_name = viewport_name != nullptr ? viewport_name : "";
        for (std::unique_ptr<ViewportSurface> const &surface: viewport_surfaces_) {
            if (surface->viewport_name == requested_name) {
                return surface.get();
            }
        }

        return nullptr;
    }

    RenderServer::ViewportSurface *RenderServer::findOrCreateViewportSurface(char const *viewport_name) {
        if (ViewportSurface *surface = findViewportSurface(viewport_name); surface != nullptr) {
            return surface;
        }

        auto surface           = std::make_unique<ViewportSurface>();
        surface->viewport_name = viewport_name != nullptr ? viewport_name : "";
        if (!core::ok(surface->render_target.create(1, 1))) {
            return nullptr;
        }

        ViewportSurface *result = surface.get();
        viewport_surfaces_.push_back(std::move(surface));
        return result;
    }

    bool RenderServer::isValidViewportTargetSize(int width, int height) noexcept {
        return width > 0 && height > 0;
    }

    PreparedRenderFrame RenderServer::prepareFrame(RenderFrameData const &frame_data) {
        PreparedRenderFrame prepared_frame;
        bool const          prepare_pbr_ibl = usesPbrStaticMeshResources(debug_options_.static_mesh_shader);
        prepared_frame.ibl                  = ibl_cache_.prepare(frame_data, frame_debug_registry_, debug_options_, prepare_pbr_ibl);
        return prepared_frame;
    }

    void RenderServer::appendModelStaticMeshItems(RenderFrameData &frame_data) {
        for (ModelRenderItem const &model_item: frame_data.models) {
            asset::model::ModelCookProducts const *products = model_product_cache_.resolveModel(model_item.model);
            if (products == nullptr) {
                continue;
            }

            for (asset::model::StaticMeshProduct const &product: products->static_meshes) {
                frame_data.static_meshes.push_back(StaticMeshRenderItem{
                    .local_to_world  = model_item.local_to_world,
                    .geometry_source = StaticMeshGeometrySourceKind::ModelStaticMeshProduct,
                    .mesh            = asset::mesh::builtinCubeStaticMeshAssetRef(),
                    .mesh_product    = asset::model::StaticMeshProductRef{
                                                                          .model_uri   = model_item.model.canonical_uri,
                                                                          .product_uri = product.product_uri,
                                                                          },
                    .material           = asset::material::builtinDefaultMaterialAssetRef(),
                    .material_overrides = {  },
                });
            }
        }
    }

} // namespace delta::grfx::render
