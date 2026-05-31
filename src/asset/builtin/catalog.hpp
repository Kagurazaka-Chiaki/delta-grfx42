#ifndef DELTA_GRFX_ASSET_BUILTIN_CATALOG_HPP
#define DELTA_GRFX_ASSET_BUILTIN_CATALOG_HPP

#include <string_view>

namespace delta::grfx::asset::builtin {

    inline constexpr std::string_view kCubeMeshUri                = "builtin://meshes/cube";
    inline constexpr std::string_view kDefaultMaterialUri         = "builtin://materials/default";
    inline constexpr std::string_view kPrimitiveVertexShaderUri   = "builtin://shaders/primitive.vert.glsl";
    inline constexpr std::string_view kPrimitiveFragmentShaderUri = "builtin://shaders/primitive.frag.glsl";
    inline constexpr std::string_view kPrimitiveShaderUri         = kPrimitiveVertexShaderUri;

} // namespace delta::grfx::asset::builtin

#endif // DELTA_GRFX_ASSET_BUILTIN_CATALOG_HPP
