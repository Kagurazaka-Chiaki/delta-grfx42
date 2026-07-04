#include "render/core/debug_option_codec.hpp"

#include <array>
#include <utility>

namespace delta::grfx::render {
    namespace {

        template<class Values, class T>
        [[nodiscard]] bool parseNamedValue(std::string_view text, Values const &values, T &out_value) noexcept {
            for (auto const &[name, value]: values) {
                if (text == name) {
                    out_value = value;
                    return true;
                }
            }
            return false;
        }

    } // namespace

    std::string_view staticMeshShaderCliName(StaticMeshShaderVariant shader) noexcept {
        switch (shader) {
            case StaticMeshShaderVariant::Primitive:
                return "primitive";
            case StaticMeshShaderVariant::FlatLit:
                return "flat-lit";
            case StaticMeshShaderVariant::Pbr:
                return "pbr";
            case StaticMeshShaderVariant::PbrReference03:
                return "pbr-reference03";
            case StaticMeshShaderVariant::DebugNormalColor:
                return "debug-normal-color";
        }
        return "unknown";
    }

    bool parseStaticMeshShaderCliName(std::string_view text, StaticMeshShaderVariant &shader) noexcept {
        constexpr std::array values{
            std::pair{         "primitive",        StaticMeshShaderVariant::Primitive},
            std::pair{          "flat-lit",          StaticMeshShaderVariant::FlatLit},
            std::pair{          "flat_lit",          StaticMeshShaderVariant::FlatLit},
            std::pair{               "pbr",              StaticMeshShaderVariant::Pbr},
            std::pair{   "pbr-reference03",   StaticMeshShaderVariant::PbrReference03},
            std::pair{   "pbr_reference03",   StaticMeshShaderVariant::PbrReference03},
            std::pair{"debug-normal-color", StaticMeshShaderVariant::DebugNormalColor},
            std::pair{"debug_normal_color", StaticMeshShaderVariant::DebugNormalColor},
        };
        return parseNamedValue(text, values, shader);
    }

    std::string_view staticMeshShaderCaptureName(StaticMeshShaderVariant shader) noexcept {
        switch (shader) {
            case StaticMeshShaderVariant::Primitive:
                return "primitive";
            case StaticMeshShaderVariant::FlatLit:
                return "flat_lit";
            case StaticMeshShaderVariant::Pbr:
                return "pbr";
            case StaticMeshShaderVariant::PbrReference03:
                return "pbr_reference03";
            case StaticMeshShaderVariant::DebugNormalColor:
                return "debug_normal_color";
        }
        return "unknown";
    }

    bool parseStaticMeshShaderCaptureName(std::string_view text, StaticMeshShaderVariant &shader) noexcept {
        return parseStaticMeshShaderCliName(text, shader);
    }

    std::string_view pbrDebugCliName(PbrDebugMode mode) noexcept {
        switch (mode) {
            case PbrDebugMode::Final:
                return "final";
            case PbrDebugMode::DirectSpecular:
                return "direct-specular";
            case PbrDebugMode::DiffuseIbl:
                return "diffuse-ibl";
            case PbrDebugMode::PrefilteredSpecular:
                return "prefiltered-specular";
            case PbrDebugMode::SpecularBrdf:
                return "specular-brdf";
            case PbrDebugMode::SpecularIbl:
                return "specular-ibl";
            case PbrDebugMode::PrefilteredSpecularF0:
                return "prefiltered-specular-f0";
            case PbrDebugMode::SpecularWeight:
                return "specular-weight";
            case PbrDebugMode::F0:
                return "f0";
            case PbrDebugMode::MetallicRoughness:
                return "metallic-roughness";
        }
        return "unknown";
    }

    bool parsePbrDebugCliName(std::string_view text, PbrDebugMode &mode) noexcept {
        constexpr std::array values{
            std::pair{                  "final",                 PbrDebugMode::Final},
            std::pair{        "direct-specular",        PbrDebugMode::DirectSpecular},
            std::pair{        "direct_specular",        PbrDebugMode::DirectSpecular},
            std::pair{            "diffuse-ibl",            PbrDebugMode::DiffuseIbl},
            std::pair{            "diffuse_ibl",            PbrDebugMode::DiffuseIbl},
            std::pair{   "prefiltered-specular",   PbrDebugMode::PrefilteredSpecular},
            std::pair{   "prefiltered_specular",   PbrDebugMode::PrefilteredSpecular},
            std::pair{          "specular-brdf",          PbrDebugMode::SpecularBrdf},
            std::pair{          "specular_brdf",          PbrDebugMode::SpecularBrdf},
            std::pair{           "specular-ibl",           PbrDebugMode::SpecularIbl},
            std::pair{           "specular_ibl",           PbrDebugMode::SpecularIbl},
            std::pair{"prefiltered-specular-f0", PbrDebugMode::PrefilteredSpecularF0},
            std::pair{"prefiltered_specular_f0", PbrDebugMode::PrefilteredSpecularF0},
            std::pair{        "specular-weight",        PbrDebugMode::SpecularWeight},
            std::pair{        "specular_weight",        PbrDebugMode::SpecularWeight},
            std::pair{                     "f0",                    PbrDebugMode::F0},
            std::pair{     "metallic-roughness",     PbrDebugMode::MetallicRoughness},
            std::pair{     "metallic_roughness",     PbrDebugMode::MetallicRoughness},
        };
        return parseNamedValue(text, values, mode);
    }

    std::string_view pbrDebugCaptureName(PbrDebugMode mode) noexcept {
        switch (mode) {
            case PbrDebugMode::Final:
                return "final";
            case PbrDebugMode::DirectSpecular:
                return "direct_specular";
            case PbrDebugMode::DiffuseIbl:
                return "diffuse_ibl";
            case PbrDebugMode::PrefilteredSpecular:
                return "prefiltered_specular";
            case PbrDebugMode::SpecularBrdf:
                return "specular_brdf";
            case PbrDebugMode::SpecularIbl:
                return "specular_ibl";
            case PbrDebugMode::PrefilteredSpecularF0:
                return "prefiltered_specular_f0";
            case PbrDebugMode::SpecularWeight:
                return "specular_weight";
            case PbrDebugMode::F0:
                return "f0";
            case PbrDebugMode::MetallicRoughness:
                return "metallic_roughness";
        }
        return "unknown";
    }

    bool parsePbrDebugCaptureName(std::string_view text, PbrDebugMode &mode) noexcept {
        return parsePbrDebugCliName(text, mode);
    }

    bool parseIblDebugCliName(std::string_view text, PbrDebugMode &mode) noexcept {
        constexpr std::array values{
            std::pair{             "diffuse",          PbrDebugMode::DiffuseIbl},
            std::pair{         "diffuse-ibl",          PbrDebugMode::DiffuseIbl},
            std::pair{         "diffuse_ibl",          PbrDebugMode::DiffuseIbl},
            std::pair{  "specular-prefilter", PbrDebugMode::PrefilteredSpecular},
            std::pair{  "specular_prefilter", PbrDebugMode::PrefilteredSpecular},
            std::pair{"prefiltered-specular", PbrDebugMode::PrefilteredSpecular},
            std::pair{"prefiltered_specular", PbrDebugMode::PrefilteredSpecular},
        };
        return parseNamedValue(text, values, mode);
    }

    std::string_view staticMeshRasterCliName(StaticMeshRasterMode mode) noexcept {
        return staticMeshRasterCaptureName(mode);
    }

    bool parseStaticMeshRasterCliName(std::string_view text, StaticMeshRasterMode &mode) noexcept {
        return parseStaticMeshRasterCaptureName(text, mode);
    }

    std::string_view staticMeshRasterCaptureName(StaticMeshRasterMode mode) noexcept {
        switch (mode) {
            case StaticMeshRasterMode::Solid:
                return "solid";
            case StaticMeshRasterMode::Wireframe:
                return "wireframe";
        }
        return "unknown";
    }

    bool parseStaticMeshRasterCaptureName(std::string_view text, StaticMeshRasterMode &mode) noexcept {
        constexpr std::array values{
            std::pair{    "solid",     StaticMeshRasterMode::Solid},
            std::pair{"wireframe", StaticMeshRasterMode::Wireframe},
        };
        return parseNamedValue(text, values, mode);
    }

    std::string_view viewDebugCliName(ViewDebugMode mode) noexcept {
        switch (mode) {
            case ViewDebugMode::SceneCamera:
                return "scene-camera";
            case ViewDebugMode::FixedTranslate:
                return "fixed-translate";
        }
        return "unknown";
    }

    bool parseViewDebugCliName(std::string_view text, ViewDebugMode &mode) noexcept {
        constexpr std::array values{
            std::pair{   "scene-camera",    ViewDebugMode::SceneCamera},
            std::pair{   "scene_camera",    ViewDebugMode::SceneCamera},
            std::pair{"fixed-translate", ViewDebugMode::FixedTranslate},
            std::pair{"fixed_translate", ViewDebugMode::FixedTranslate},
        };
        return parseNamedValue(text, values, mode);
    }

    std::string_view viewDebugCaptureName(ViewDebugMode mode) noexcept {
        switch (mode) {
            case ViewDebugMode::SceneCamera:
                return "scene_camera";
            case ViewDebugMode::FixedTranslate:
                return "fixed_translate";
        }
        return "unknown";
    }

    bool parseViewDebugCaptureName(std::string_view text, ViewDebugMode &mode) noexcept {
        return parseViewDebugCliName(text, mode);
    }

    std::string_view projectionDebugCliName(ProjectionDebugMode mode) noexcept {
        switch (mode) {
            case ProjectionDebugMode::SceneCamera:
                return "scene-camera";
            case ProjectionDebugMode::Orthographic:
                return "orthographic";
            case ProjectionDebugMode::Identity:
                return "identity";
        }
        return "unknown";
    }

    bool parseProjectionDebugCliName(std::string_view text, ProjectionDebugMode &mode) noexcept {
        constexpr std::array values{
            std::pair{"scene-camera",  ProjectionDebugMode::SceneCamera},
            std::pair{"scene_camera",  ProjectionDebugMode::SceneCamera},
            std::pair{"orthographic", ProjectionDebugMode::Orthographic},
            std::pair{    "identity",     ProjectionDebugMode::Identity},
        };
        return parseNamedValue(text, values, mode);
    }

    std::string_view projectionDebugCaptureName(ProjectionDebugMode mode) noexcept {
        switch (mode) {
            case ProjectionDebugMode::SceneCamera:
                return "scene_camera";
            case ProjectionDebugMode::Identity:
                return "identity";
            case ProjectionDebugMode::Orthographic:
                return "orthographic";
        }
        return "unknown";
    }

    bool parseProjectionDebugCaptureName(std::string_view text, ProjectionDebugMode &mode) noexcept {
        return parseProjectionDebugCliName(text, mode);
    }

    std::string_view iblBackendCliName(IblBackend backend) noexcept {
        return iblBackendCaptureName(backend);
    }

    bool parseIblBackendCliName(std::string_view text, IblBackend &backend) noexcept {
        return parseIblBackendCaptureName(text, backend);
    }

    std::string_view iblBackendCaptureName(IblBackend backend) noexcept {
        switch (backend) {
            case IblBackend::Cpu:
                return "cpu";
            case IblBackend::Gpu:
                return "gpu";
        }
        return "unknown";
    }

    bool parseIblBackendCaptureName(std::string_view text, IblBackend &backend) noexcept {
        constexpr std::array values{
            std::pair{"cpu", IblBackend::Cpu},
            std::pair{"gpu", IblBackend::Gpu},
        };
        return parseNamedValue(text, values, backend);
    }

    std::string_view iblUpdateCliName(IblUpdateMode mode) noexcept {
        return iblUpdateCaptureName(mode);
    }

    bool parseIblUpdateCliName(std::string_view text, IblUpdateMode &mode) noexcept {
        return parseIblUpdateCaptureName(text, mode);
    }

    std::string_view iblUpdateCaptureName(IblUpdateMode mode) noexcept {
        switch (mode) {
            case IblUpdateMode::Auto:
                return "auto";
            case IblUpdateMode::Force:
                return "force";
        }
        return "unknown";
    }

    bool parseIblUpdateCaptureName(std::string_view text, IblUpdateMode &mode) noexcept {
        constexpr std::array values{
            std::pair{ "auto",  IblUpdateMode::Auto},
            std::pair{"force", IblUpdateMode::Force},
        };
        return parseNamedValue(text, values, mode);
    }

} // namespace delta::grfx::render
