#include "math/scalar.hpp"
#include "math/vector.hpp"
#include "render/core/debug_option_codec.hpp"
#include "render/core/debug_options.hpp"
#include "render/debug/gizmo.hpp"
#include "render/debug/line.hpp"
#include "render/debug/palette.hpp"

#include <doctest/doctest.h>

#include <array>
#include <string>

namespace delta::grfx::render {
    namespace {

        TEST_CASE("world axis gizmo builds three colored axes") {
            std::array<DebugLineItem, 3> const lines = buildWorldAxisGizmoLines(1.5F);

            CHECK(lines.size() == 3U);

            CHECK(lines[0].segment.a.coords == math::Vec3{0.0F, 0.0F, 0.0F});
            CHECK(lines[0].segment.b.coords == math::Vec3{1.5F, 0.0F, 0.0F});
            CHECK(lines[0].color == kAxisXColor);

            CHECK(lines[1].segment.a.coords == math::Vec3{0.0F, 0.0F, 0.0F});
            CHECK(lines[1].segment.b.coords == math::Vec3{0.0F, 1.5F, 0.0F});
            CHECK(lines[1].color == kAxisYColor);

            CHECK(lines[2].segment.a.coords == math::Vec3{0.0F, 0.0F, 0.0F});
            CHECK(lines[2].segment.b.coords == math::Vec3{0.0F, 0.0F, 1.5F});
            CHECK(lines[2].color == kAxisZColor);
        }

        TEST_CASE("world axis gizmo uses requested axis length") {
            std::array<DebugLineItem, 3> const lines = buildWorldAxisGizmoLines(4.0F);

            CHECK(lines[0].segment.b.coords == math::Vec3{4.0F, 0.0F, 0.0F});
            CHECK(lines[1].segment.b.coords == math::Vec3{0.0F, 4.0F, 0.0F});
            CHECK(lines[2].segment.b.coords == math::Vec3{0.0F, 0.0F, 4.0F});
        }

        TEST_CASE("render overlay options are disabled for capture-safe defaults") {
            RenderOverlayOptions const options{};

            CHECK_FALSE(options.show_world_axes);
            CHECK_FALSE(options.show_ground_grid);
            CHECK(options.world_axes_depth == DebugOverlayDepthMode::AlwaysVisible);
            CHECK(options.ground_grid_depth == DebugOverlayDepthMode::DepthTested);
        }

        TEST_CASE("render debug options default to flat lit static mesh shading") {
            RenderDebugOptions const options{};

            CHECK(options.static_mesh_shader == StaticMeshShaderVariant::FlatLit);
            CHECK(options.pbr_debug_mode == PbrDebugMode::Final);
            CHECK(options.ibl_backend == IblBackend::Gpu);
            CHECK(options.ibl_update == IblUpdateMode::Auto);
        }

        TEST_CASE("render debug option names cover editor panel combos") {
            CHECK(std::string{staticMeshShaderVariantName(StaticMeshShaderVariant::Primitive)} == "Primitive");
            CHECK(std::string{staticMeshShaderVariantName(StaticMeshShaderVariant::FlatLit)} == "Flat Lit");
            CHECK(std::string{staticMeshShaderVariantName(StaticMeshShaderVariant::Pbr)} == "PBR");
            CHECK(
                std::string{staticMeshShaderVariantName(StaticMeshShaderVariant::PbrReference03)} ==
                "PBR Reference03"
            );
            CHECK(
                std::string{staticMeshShaderVariantName(StaticMeshShaderVariant::DebugNormalColor)} ==
                "Debug Normal Color"
            );
            CHECK(std::string{pbrDebugModeName(PbrDebugMode::Final)} == "Final");
            CHECK(std::string{pbrDebugModeName(PbrDebugMode::DirectSpecular)} == "Direct Specular");
            CHECK(std::string{pbrDebugModeName(PbrDebugMode::DiffuseIbl)} == "Diffuse IBL");
            CHECK(std::string{pbrDebugModeName(PbrDebugMode::PrefilteredSpecular)} == "Prefiltered Specular");
            CHECK(std::string{pbrDebugModeName(PbrDebugMode::SpecularBrdf)} == "Specular BRDF");
            CHECK(std::string{pbrDebugModeName(PbrDebugMode::SpecularIbl)} == "Specular IBL");
            CHECK(std::string{pbrDebugModeName(PbrDebugMode::PrefilteredSpecularF0)} == "Prefiltered Specular * F0");
            CHECK(std::string{pbrDebugModeName(PbrDebugMode::SpecularWeight)} == "Specular Weight");
            CHECK(std::string{pbrDebugModeName(PbrDebugMode::F0)} == "F0");
            CHECK(std::string{pbrDebugModeName(PbrDebugMode::MetallicRoughness)} == "Metallic Roughness");
            CHECK(std::string{staticMeshRasterModeName(StaticMeshRasterMode::Solid)} == "Solid");
            CHECK(std::string{staticMeshRasterModeName(StaticMeshRasterMode::Wireframe)} == "Wireframe");
            CHECK(std::string{viewDebugModeName(ViewDebugMode::SceneCamera)} == "Scene Camera");
            CHECK(std::string{viewDebugModeName(ViewDebugMode::FixedTranslate)} == "Fixed Translate");
            CHECK(std::string{projectionDebugModeName(ProjectionDebugMode::SceneCamera)} == "Scene Camera");
            CHECK(std::string{projectionDebugModeName(ProjectionDebugMode::Orthographic)} == "Orthographic");
            CHECK(std::string{projectionDebugModeName(ProjectionDebugMode::Identity)} == "Identity");
            CHECK(std::string{iblBackendName(IblBackend::Cpu)} == "CPU");
            CHECK(std::string{iblBackendName(IblBackend::Gpu)} == "GPU");
            CHECK(std::string{iblUpdateModeName(IblUpdateMode::Auto)} == "Auto");
            CHECK(std::string{iblUpdateModeName(IblUpdateMode::Force)} == "Force");
            CHECK(std::string{debugOverlayDepthModeName(DebugOverlayDepthMode::AlwaysVisible)} == "Always Visible");
            CHECK(std::string{debugOverlayDepthModeName(DebugOverlayDepthMode::DepthTested)} == "Depth Tested");
        }

        TEST_CASE("render debug option codec keeps CLI and capture names stable") {
            StaticMeshShaderVariant shader = StaticMeshShaderVariant::Primitive;
            CHECK(parseStaticMeshShaderCliName("pbr-reference03", shader));
            CHECK(shader == StaticMeshShaderVariant::PbrReference03);
            CHECK(std::string{staticMeshShaderCliName(shader)} == "pbr-reference03");
            CHECK(std::string{staticMeshShaderCaptureName(shader)} == "pbr_reference03");
            CHECK(parseStaticMeshShaderCaptureName("pbr_reference03", shader));
            CHECK(shader == StaticMeshShaderVariant::PbrReference03);

            PbrDebugMode pbr_debug = PbrDebugMode::Final;
            CHECK(parsePbrDebugCliName("direct-specular", pbr_debug));
            CHECK(pbr_debug == PbrDebugMode::DirectSpecular);
            CHECK(std::string{pbrDebugCliName(pbr_debug)} == "direct-specular");
            CHECK(std::string{pbrDebugCaptureName(pbr_debug)} == "direct_specular");
            CHECK(parsePbrDebugCaptureName("direct_specular", pbr_debug));
            CHECK(pbr_debug == PbrDebugMode::DirectSpecular);
            CHECK(parseIblDebugCliName("specular-prefilter", pbr_debug));
            CHECK(pbr_debug == PbrDebugMode::PrefilteredSpecular);

            ViewDebugMode view = ViewDebugMode::FixedTranslate;
            CHECK(parseViewDebugCliName("scene-camera", view));
            CHECK(view == ViewDebugMode::SceneCamera);
            CHECK(std::string{viewDebugCliName(view)} == "scene-camera");
            CHECK(std::string{viewDebugCaptureName(view)} == "scene_camera");
            CHECK(parseViewDebugCaptureName("scene_camera", view));
            CHECK(view == ViewDebugMode::SceneCamera);

            ProjectionDebugMode projection = ProjectionDebugMode::Identity;
            CHECK(parseProjectionDebugCliName("scene-camera", projection));
            CHECK(projection == ProjectionDebugMode::SceneCamera);
            CHECK(std::string{projectionDebugCliName(projection)} == "scene-camera");
            CHECK(std::string{projectionDebugCaptureName(projection)} == "scene_camera");
            CHECK(parseProjectionDebugCaptureName("scene_camera", projection));
            CHECK(projection == ProjectionDebugMode::SceneCamera);

            IblBackend backend = IblBackend::Cpu;
            CHECK(parseIblBackendCliName("gpu", backend));
            CHECK(backend == IblBackend::Gpu);
            CHECK(std::string{iblBackendCliName(backend)} == "gpu");
            CHECK(std::string{iblBackendCaptureName(backend)} == "gpu");

            IblUpdateMode update = IblUpdateMode::Auto;
            CHECK(parseIblUpdateCliName("force", update));
            CHECK(update == IblUpdateMode::Force);
            CHECK(std::string{iblUpdateCliName(update)} == "force");
            CHECK(std::string{iblUpdateCaptureName(update)} == "force");

            StaticMeshRasterMode raster = StaticMeshRasterMode::Solid;
            CHECK(parseStaticMeshRasterCliName("wireframe", raster));
            CHECK(raster == StaticMeshRasterMode::Wireframe);
            CHECK(std::string{staticMeshRasterCliName(raster)} == "wireframe");
            CHECK(std::string{staticMeshRasterCaptureName(raster)} == "wireframe");

            shader = StaticMeshShaderVariant::FlatLit;
            CHECK_FALSE(parseStaticMeshShaderCliName("bad", shader));
            CHECK(shader == StaticMeshShaderVariant::FlatLit);
        }

    } // namespace
} // namespace delta::grfx::render
