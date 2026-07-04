#ifndef DELTA_GRFX_CONSOLE_CMD_ASSET_INSPECT_REPORT_HPP
#define DELTA_GRFX_CONSOLE_CMD_ASSET_INSPECT_REPORT_HPP

#include "asset/asset_server.hpp"
#include "asset/material/material_asset.hpp"
#include "asset/model/model_fact_graph.hpp"
#include "asset/model/model_product.hpp"
#include "asset/texture/texture_asset.hpp"
#include "core/types.hpp"
#include "rhi/format.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "image/pixel_format.hpp"
#include "io/json.hpp"

namespace delta::grfx::console {

    struct MaterialTextureInspectRef {
        std::string                                    usage;
        std::optional<asset::texture::TextureAssetRef> texture;
        rhi::TextureFormat                             gpu_format_hint = rhi::TextureFormat::Unknown;
    };

    struct TextureLoadInspectReport {
        std::string        usage;
        std::string        uri;
        rhi::TextureFormat gpu_format_hint = rhi::TextureFormat::Unknown;
        bool               ok              = false;
        int                width           = 0;
        int                height          = 0;
        image::PixelFormat format          = image::PixelFormat::Unknown;
        core::usize        pixel_bytes     = 0;
        std::string        error;
    };

    void appendMaterialTextureRefs(
        asset::material::MaterialAsset const   &material,
        std::vector<MaterialTextureInspectRef> &refs
    );

    [[nodiscard]] std::vector<TextureLoadInspectReport> inspectTextureLoads(
        asset::AssetServer const                     &asset_server,
        std::vector<MaterialTextureInspectRef> const &refs
    );

    void appendAssetInspectText(
        std::vector<std::string>                           &lines,
        std::string const                                  &asset_uri,
        std::filesystem::path const                        &resolved_path,
        asset::model::ModelFactGraph const                 &facts,
        std::vector<asset::model::StaticMeshProduct> const &static_mesh_products,
        std::vector<TextureLoadInspectReport> const        &texture_loads
    );

    [[nodiscard]] io::json::Value assetInspectJson(
        std::string const                                  &asset_uri,
        std::filesystem::path const                        &resolved_path,
        asset::model::ModelFactGraph const                 &facts,
        std::vector<asset::model::StaticMeshProduct> const &static_mesh_products,
        std::vector<TextureLoadInspectReport> const        &texture_loads
    );

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_CMD_ASSET_INSPECT_REPORT_HPP
