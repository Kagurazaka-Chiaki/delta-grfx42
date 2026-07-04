#ifndef DELTA_GRFX_RENDER_DEBUG_OPTIONS_HPP
#define DELTA_GRFX_RENDER_DEBUG_OPTIONS_HPP

#include "shader/source.hpp"

#include <optional>

namespace delta::grfx::render {

    enum class StaticMeshShaderVariant {
        Primitive,
        FlatLit,
        Pbr,
        PbrReference03,
        DebugNormalColor,
    };

    enum class PbrDebugMode {
        Final,
        DirectSpecular,
        DiffuseIbl,
        PrefilteredSpecular,
        SpecularBrdf,
        SpecularIbl,
        PrefilteredSpecularF0,
        SpecularWeight,
        F0,
        MetallicRoughness,
    };

    enum class StaticMeshRasterMode {
        Solid,
        Wireframe,
    };

    enum class ViewDebugMode {
        SceneCamera,
        FixedTranslate,
    };

    enum class ProjectionDebugMode {
        SceneCamera,
        Orthographic,
        Identity,
    };

    enum class IblBackend {
        Cpu,
        Gpu,
    };

    enum class IblUpdateMode {
        Auto,
        Force,
    };

    enum class DebugOverlayDepthMode {
        AlwaysVisible,
        DepthTested,
    };

    struct RenderDebugOptions {
        StaticMeshShaderVariant                static_mesh_shader = StaticMeshShaderVariant::FlatLit;
        std::optional<shader::ShaderSourceRef> static_mesh_vertex_shader;
        std::optional<shader::ShaderSourceRef> static_mesh_fragment_shader;
        StaticMeshRasterMode                   static_mesh_raster = StaticMeshRasterMode::Solid;
        PbrDebugMode                           pbr_debug_mode     = PbrDebugMode::Final;
        ViewDebugMode                          view               = ViewDebugMode::SceneCamera;
        ProjectionDebugMode                    projection         = ProjectionDebugMode::SceneCamera;
        IblBackend                             ibl_backend        = IblBackend::Gpu;
        IblUpdateMode                          ibl_update         = IblUpdateMode::Auto;

        [[nodiscard]] bool operator==(RenderDebugOptions const &) const = default;
    };

    // RenderOverlayOptions 表达额外绘制到画面上的辅助覆盖层。
    // 默认关闭，避免 headless/capture 截图被调试线条污染；editor 可显式开启。
    struct RenderOverlayOptions {
        bool                  show_world_axes   = false;
        bool                  show_ground_grid  = false;
        DebugOverlayDepthMode world_axes_depth  = DebugOverlayDepthMode::AlwaysVisible;
        DebugOverlayDepthMode ground_grid_depth = DebugOverlayDepthMode::DepthTested;

        [[nodiscard]] bool operator==(RenderOverlayOptions const &) const = default;
    };

    [[nodiscard]] constexpr char const *staticMeshShaderVariantName(StaticMeshShaderVariant variant) noexcept {
        switch (variant) {
            case StaticMeshShaderVariant::Primitive:
                return "Primitive";
            case StaticMeshShaderVariant::FlatLit:
                return "Flat Lit";
            case StaticMeshShaderVariant::Pbr:
                return "PBR";
            case StaticMeshShaderVariant::PbrReference03:
                return "PBR Reference03";
            case StaticMeshShaderVariant::DebugNormalColor:
                return "Debug Normal Color";
        }

        return "Unknown";
    }

    [[nodiscard]] constexpr bool usesPbrStaticMeshResources(StaticMeshShaderVariant variant) noexcept {
        return variant == StaticMeshShaderVariant::Pbr || variant == StaticMeshShaderVariant::PbrReference03;
    }

    [[nodiscard]] constexpr char const *pbrDebugModeName(PbrDebugMode mode) noexcept {
        switch (mode) {
            case PbrDebugMode::Final:
                return "Final";
            case PbrDebugMode::DirectSpecular:
                return "Direct Specular";
            case PbrDebugMode::DiffuseIbl:
                return "Diffuse IBL";
            case PbrDebugMode::PrefilteredSpecular:
                return "Prefiltered Specular";
            case PbrDebugMode::SpecularBrdf:
                return "Specular BRDF";
            case PbrDebugMode::SpecularIbl:
                return "Specular IBL";
            case PbrDebugMode::PrefilteredSpecularF0:
                return "Prefiltered Specular * F0";
            case PbrDebugMode::SpecularWeight:
                return "Specular Weight";
            case PbrDebugMode::F0:
                return "F0";
            case PbrDebugMode::MetallicRoughness:
                return "Metallic Roughness";
        }

        return "Unknown";
    }

    [[nodiscard]] constexpr char const *staticMeshRasterModeName(StaticMeshRasterMode mode) noexcept {
        switch (mode) {
            case StaticMeshRasterMode::Solid:
                return "Solid";
            case StaticMeshRasterMode::Wireframe:
                return "Wireframe";
        }

        return "Unknown";
    }

    [[nodiscard]] constexpr char const *viewDebugModeName(ViewDebugMode mode) noexcept {
        switch (mode) {
            case ViewDebugMode::SceneCamera:
                return "Scene Camera";
            case ViewDebugMode::FixedTranslate:
                return "Fixed Translate";
        }

        return "Unknown";
    }

    [[nodiscard]] constexpr char const *projectionDebugModeName(ProjectionDebugMode mode) noexcept {
        switch (mode) {
            case ProjectionDebugMode::SceneCamera:
                return "Scene Camera";
            case ProjectionDebugMode::Orthographic:
                return "Orthographic";
            case ProjectionDebugMode::Identity:
                return "Identity";
        }

        return "Unknown";
    }

    [[nodiscard]] constexpr char const *iblBackendName(IblBackend backend) noexcept {
        switch (backend) {
            case IblBackend::Cpu:
                return "CPU";
            case IblBackend::Gpu:
                return "GPU";
        }

        return "Unknown";
    }

    [[nodiscard]] constexpr char const *iblUpdateModeName(IblUpdateMode mode) noexcept {
        switch (mode) {
            case IblUpdateMode::Auto:
                return "Auto";
            case IblUpdateMode::Force:
                return "Force";
        }

        return "Unknown";
    }

    [[nodiscard]] constexpr char const *debugOverlayDepthModeName(DebugOverlayDepthMode mode) noexcept {
        switch (mode) {
            case DebugOverlayDepthMode::AlwaysVisible:
                return "Always Visible";
            case DebugOverlayDepthMode::DepthTested:
                return "Depth Tested";
        }

        return "Unknown";
    }

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_DEBUG_OPTIONS_HPP
