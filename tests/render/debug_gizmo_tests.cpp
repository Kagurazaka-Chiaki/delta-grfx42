#include "math/scalar.hpp"
#include "math/vector.hpp"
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

        TEST_CASE("render debug options default to PBR static mesh shading") {
            RenderDebugOptions const options{};

            CHECK(options.static_mesh_shader == StaticMeshShaderVariant::Pbr);
            CHECK(options.pbr_debug_mode == PbrDebugMode::Final);
        }

        TEST_CASE("render debug option names cover editor panel combos") {
            CHECK(std::string{staticMeshShaderVariantName(StaticMeshShaderVariant::Primitive)} == "Primitive");
            CHECK(std::string{staticMeshShaderVariantName(StaticMeshShaderVariant::FlatLit)} == "Flat Lit");
            CHECK(std::string{staticMeshShaderVariantName(StaticMeshShaderVariant::Pbr)} == "PBR");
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
            CHECK(std::string{debugOverlayDepthModeName(DebugOverlayDepthMode::AlwaysVisible)} == "Always Visible");
            CHECK(std::string{debugOverlayDepthModeName(DebugOverlayDepthMode::DepthTested)} == "Depth Tested");
        }

    } // namespace
} // namespace delta::grfx::render
