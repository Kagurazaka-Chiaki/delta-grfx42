#include "render/draw/skybox_draw.hpp"

#include "asset/asset_server.hpp"
#include "math/matrix.hpp"
#include "render/ibl/prepared_ibl_environment.hpp"
#include "render/view/render_view.hpp"
#include "rhi/resource_set.hpp"
#include "rhi/types.hpp"
#include "shader/binding_layout.hpp"

#include <array>
#include <cstddef>
#include <span>
#include <utility>

namespace delta::grfx::render {
    namespace {

        inline constexpr char const *kSkyboxVertexShaderUri   = "shader://skybox.vert.glsl";
        inline constexpr char const *kSkyboxFragmentShaderUri = "shader://skybox.frag.glsl";
        inline constexpr char const *kSkyboxTextureResource   = "skybox_texture";

        struct SkyboxVertex {
            math::Vec3 position;
        };

        [[nodiscard]] math::Mat4x4 viewProjectionWithoutTranslation(RenderView const &view) noexcept {
            math::Mat4x4 view_without_translation = view.view();
            view_without_translation(0, 3)        = 0.0F;
            view_without_translation(1, 3)        = 0.0F;
            view_without_translation(2, 3)        = 0.0F;
            return view.projection() * view_without_translation;
        }

        // clang-format off
        constexpr std::array<SkyboxVertex, 8> kCubeVertices{
            SkyboxVertex{{-1.0F, -1.0F, -1.0F}},
            SkyboxVertex{{ 1.0F, -1.0F, -1.0F}},
            SkyboxVertex{{ 1.0F,  1.0F, -1.0F}},
            SkyboxVertex{{-1.0F,  1.0F, -1.0F}},
            SkyboxVertex{{-1.0F, -1.0F,  1.0F}},
            SkyboxVertex{{ 1.0F, -1.0F,  1.0F}},
            SkyboxVertex{{ 1.0F,  1.0F,  1.0F}},
            SkyboxVertex{{-1.0F,  1.0F,  1.0F}},
        };

        constexpr std::array<core::u32, 36> kCubeIndices{
            0, 1, 2, 2, 3, 0,
            1, 5, 6, 6, 2, 1,
            5, 4, 7, 7, 6, 5,
            4, 0, 3, 3, 7, 4,
            3, 2, 6, 6, 7, 3,
            4, 5, 1, 1, 0, 4,
        };
        // clang-format on

        constexpr std::array<rhi::VertexAttributeDesc, 1> kVertexAttributes{
            rhi::VertexAttributeDesc{
                                     .location = 0,
                                     .format   = rhi::VertexFormat::Float3,
                                     .offset   = offsetof(SkyboxVertex, position),
                                     },
        };

    } // namespace

    SkyboxDraw::~SkyboxDraw() {
        shutdown();
    }

    core::Status SkyboxDraw::initialize(asset::AssetServer const &asset_server) {
        if (pipeline_.isValid() && cube_mesh_.isValid()) {
            return {};
        }

        core::Status pipeline_status = createPipeline(asset_server);
        if (!core::ok(pipeline_status)) {
            shutdown();
            return core::fail(std::move(pipeline_status.error()));
        }

        core::Status cube_mesh_status = createCubeMesh();
        if (!core::ok(cube_mesh_status)) {
            shutdown();
            return core::fail(std::move(cube_mesh_status.error()));
        }

        return {};
    }

    void SkyboxDraw::shutdown() {
        cube_mesh_.destroy();
        pipeline_.destroy();
    }

    void SkyboxDraw::draw(RenderView const &view, PreparedIblEnvironment const &environment) {
        if (!environment.has_background || environment.background_cubemap == nullptr || !pipeline_.isValid() ||
            !cube_mesh_.isValid()) {
            return;
        }

        rhi::TextureCubeBinding const texture_binding{
            .resource_name = kSkyboxTextureResource,
            .texture       = environment.background_cubemap,
        };
        rhi::ResourceSet const resource_set{
            {
             .uniform_buffers = {},
             .textures_2d     = {},
             .texture_cubes   = std::span{&texture_binding, 1U},
             }
        };

        pipeline_.bind();
        pipeline_.setMat4("u_view_projection_without_translation", viewProjectionWithoutTranslation(view));
        if (!core::ok(pipeline_.bindResourceSet(resource_set))) {
            pipeline_.unbind();
            return;
        }
        cube_mesh_.drawIndexed();
        pipeline_.unbind();
    }

    core::Status SkyboxDraw::createPipeline(asset::AssetServer const &asset_server) {
        asset::AssetTextLoadResult vertex_source = asset_server.loadTextAsset(kSkyboxVertexShaderUri);
        if (!core::ok(vertex_source)) {
            return core::fail(vertex_source.error());
        }

        asset::AssetTextLoadResult fragment_source = asset_server.loadTextAsset(kSkyboxFragmentShaderUri);
        if (!core::ok(fragment_source)) {
            return core::fail(fragment_source.error());
        }

        core::Status pipeline_status = pipeline_.create(
            {
                .vertex_source   = vertex_source->text.c_str(),
                .fragment_source = fragment_source->text.c_str(),
                .topology        = rhi::PrimitiveTopology::TriangleList,
                .depth_state     = {
                                    .test_enabled  = true,
                                    .write_enabled = false,
                                    .compare_op    = rhi::DepthCompareOp::LessEqual,
                                    },
                .raster_state       = {},
                .opengl_binding_map = &shader::kSkyboxOpenGLBindingMap,
        }
        );
        if (!core::ok(pipeline_status)) {
            return core::fail(std::move(pipeline_status.error()));
        }

        return {};
    }

    core::Status SkyboxDraw::createCubeMesh() {
        return cube_mesh_.create(
            {
                .vertices          = kCubeVertices.data(),
                .vertex_size_bytes = sizeof(SkyboxVertex) * kCubeVertices.size(),
                .vertex_stride     = sizeof(SkyboxVertex),
                .vertex_attributes = kVertexAttributes,
                .indices           = kCubeIndices.data(),
                .index_size_bytes  = sizeof(core::u32) * kCubeIndices.size(),
                .index_count       = kCubeIndices.size(),
            }
        );
    }

} // namespace delta::grfx::render
