#ifndef DELTA_GRFX_RENDER_DEBUG_OPTION_CODEC_HPP
#define DELTA_GRFX_RENDER_DEBUG_OPTION_CODEC_HPP

#include "render/core/debug_options.hpp"

#include <string_view>

namespace delta::grfx::render {

    [[nodiscard]] std::string_view staticMeshShaderCliName(StaticMeshShaderVariant shader) noexcept;
    [[nodiscard]] bool             parseStaticMeshShaderCliName(std::string_view text, StaticMeshShaderVariant &shader) noexcept;
    [[nodiscard]] std::string_view staticMeshShaderCaptureName(StaticMeshShaderVariant shader) noexcept;
    [[nodiscard]] bool             parseStaticMeshShaderCaptureName(std::string_view text, StaticMeshShaderVariant &shader) noexcept;

    [[nodiscard]] std::string_view pbrDebugCliName(PbrDebugMode mode) noexcept;
    [[nodiscard]] bool             parsePbrDebugCliName(std::string_view text, PbrDebugMode &mode) noexcept;
    [[nodiscard]] std::string_view pbrDebugCaptureName(PbrDebugMode mode) noexcept;
    [[nodiscard]] bool             parsePbrDebugCaptureName(std::string_view text, PbrDebugMode &mode) noexcept;
    [[nodiscard]] bool             parseIblDebugCliName(std::string_view text, PbrDebugMode &mode) noexcept;

    [[nodiscard]] std::string_view staticMeshRasterCliName(StaticMeshRasterMode mode) noexcept;
    [[nodiscard]] bool             parseStaticMeshRasterCliName(std::string_view text, StaticMeshRasterMode &mode) noexcept;
    [[nodiscard]] std::string_view staticMeshRasterCaptureName(StaticMeshRasterMode mode) noexcept;
    [[nodiscard]] bool             parseStaticMeshRasterCaptureName(std::string_view text, StaticMeshRasterMode &mode) noexcept;

    [[nodiscard]] std::string_view viewDebugCliName(ViewDebugMode mode) noexcept;
    [[nodiscard]] bool             parseViewDebugCliName(std::string_view text, ViewDebugMode &mode) noexcept;
    [[nodiscard]] std::string_view viewDebugCaptureName(ViewDebugMode mode) noexcept;
    [[nodiscard]] bool             parseViewDebugCaptureName(std::string_view text, ViewDebugMode &mode) noexcept;

    [[nodiscard]] std::string_view projectionDebugCliName(ProjectionDebugMode mode) noexcept;
    [[nodiscard]] bool             parseProjectionDebugCliName(std::string_view text, ProjectionDebugMode &mode) noexcept;
    [[nodiscard]] std::string_view projectionDebugCaptureName(ProjectionDebugMode mode) noexcept;
    [[nodiscard]] bool             parseProjectionDebugCaptureName(std::string_view text, ProjectionDebugMode &mode) noexcept;

    [[nodiscard]] std::string_view iblBackendCliName(IblBackend backend) noexcept;
    [[nodiscard]] bool             parseIblBackendCliName(std::string_view text, IblBackend &backend) noexcept;
    [[nodiscard]] std::string_view iblBackendCaptureName(IblBackend backend) noexcept;
    [[nodiscard]] bool             parseIblBackendCaptureName(std::string_view text, IblBackend &backend) noexcept;

    [[nodiscard]] std::string_view iblUpdateCliName(IblUpdateMode mode) noexcept;
    [[nodiscard]] bool             parseIblUpdateCliName(std::string_view text, IblUpdateMode &mode) noexcept;
    [[nodiscard]] std::string_view iblUpdateCaptureName(IblUpdateMode mode) noexcept;
    [[nodiscard]] bool             parseIblUpdateCaptureName(std::string_view text, IblUpdateMode &mode) noexcept;

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_DEBUG_OPTION_CODEC_HPP
