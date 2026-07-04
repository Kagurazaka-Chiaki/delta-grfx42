#include "console/cmd/asset_inspect_report.hpp"

#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/model/model_diagnostic.hpp"
#include "asset/model/model_fact.hpp"
#include "asset/texture/texture_loader.hpp"
#include "math/vector.hpp"

#include <string>

namespace delta::grfx::console {
    namespace {

        [[nodiscard]] char const *alphaModeName(asset::material::MaterialAlphaMode mode) noexcept {
            switch (mode) {
                case asset::material::MaterialAlphaMode::Opaque:
                    return "opaque";
                case asset::material::MaterialAlphaMode::Masked:
                    return "masked";
                case asset::material::MaterialAlphaMode::Blend:
                    return "blend";
            }
            return "opaque";
        }

        [[nodiscard]] char const *modelAlphaModeName(asset::model::ModelAlphaMode mode) noexcept {
            switch (mode) {
                case asset::model::ModelAlphaMode::Opaque:
                    return "opaque";
                case asset::model::ModelAlphaMode::Mask:
                    return "mask";
                case asset::model::ModelAlphaMode::Blend:
                    return "blend";
            }
            return "opaque";
        }

        [[nodiscard]] char const *modelDiagnosticSeverityName(asset::model::ModelDiagnosticSeverity severity) noexcept {
            switch (severity) {
                case asset::model::ModelDiagnosticSeverity::Info:
                    return "info";
                case asset::model::ModelDiagnosticSeverity::Warning:
                    return "warning";
                case asset::model::ModelDiagnosticSeverity::Error:
                    return "error";
                case asset::model::ModelDiagnosticSeverity::Fatal:
                    return "fatal";
            }
            return "info";
        }

        [[nodiscard]] std::string textureUri(std::optional<asset::texture::TextureAssetRef> const &texture) {
            return texture.has_value() ? texture->canonical_uri : std::string{"<none>"};
        }

        [[nodiscard]] io::json::Value optionalIndexJson(std::optional<core::u32> value) {
            return value.has_value() ? io::json::Value(static_cast<core::u64>(*value)) : io::json::Value{};
        }

        [[nodiscard]] std::string vec3Text(math::Vec3 const &value) {
            return "[" + std::to_string(value.x) + ", " + std::to_string(value.y) + ", " + std::to_string(value.z) + "]";
        }

        [[nodiscard]] std::string vec4Text(math::Vec4 const &value) {
            return "[" + std::to_string(value.x) + ", " + std::to_string(value.y) + ", " + std::to_string(value.z) +
                   ", " + std::to_string(value.w) + "]";
        }

    } // namespace

    void appendMaterialTextureRefs(
        asset::material::MaterialAsset const   &material,
        std::vector<MaterialTextureInspectRef> &refs
    ) {
        refs.push_back(MaterialTextureInspectRef{
            .usage           = "base_color",
            .texture         = material.base_color_texture,
            .gpu_format_hint = rhi::TextureFormat::R8G8B8A8Srgb,
        });
        refs.push_back(MaterialTextureInspectRef{
            .usage           = "metallic_roughness",
            .texture         = material.metallic_roughness_texture,
            .gpu_format_hint = rhi::TextureFormat::R8G8B8A8Unorm,
        });
        refs.push_back(MaterialTextureInspectRef{
            .usage           = "normal",
            .texture         = material.normal_texture,
            .gpu_format_hint = rhi::TextureFormat::R8G8B8A8Unorm,
        });
        refs.push_back(MaterialTextureInspectRef{
            .usage           = "occlusion",
            .texture         = material.occlusion_texture,
            .gpu_format_hint = rhi::TextureFormat::R8G8B8A8Unorm,
        });
        refs.push_back(MaterialTextureInspectRef{
            .usage           = "emissive",
            .texture         = material.emissive_texture,
            .gpu_format_hint = rhi::TextureFormat::R8G8B8A8Srgb,
        });
    }

    std::vector<TextureLoadInspectReport> inspectTextureLoads(
        asset::AssetServer const                     &asset_server,
        std::vector<MaterialTextureInspectRef> const &refs
    ) {
        asset::texture::TextureAssetLoader    loader{asset_server};
        std::vector<TextureLoadInspectReport> results;
        for (MaterialTextureInspectRef const &ref: refs) {
            if (!ref.texture.has_value()) {
                continue;
            }
            TextureLoadInspectReport result{
                .usage           = ref.usage,
                .uri             = ref.texture->canonical_uri,
                .gpu_format_hint = ref.gpu_format_hint,
                .error           = {},
            };
            asset::texture::TextureAssetLoadResult const load = loader.load(*ref.texture);
            if (core::ok(load)) {
                result.ok          = true;
                result.width       = load->width;
                result.height      = load->height;
                result.format      = load->format;
                result.pixel_bytes = load->pixels.size();
            } else {
                result.error = load.error().message;
            }
            results.push_back(std::move(result));
        }
        return results;
    }

    void appendAssetInspectText(
        std::vector<std::string>                           &lines,
        std::string const                                  &asset_uri,
        std::filesystem::path const                        &resolved_path,
        asset::model::ModelFactGraph const                 &facts,
        std::vector<asset::model::StaticMeshProduct> const &static_mesh_products,
        std::vector<TextureLoadInspectReport> const        &texture_loads
    ) {
        lines.push_back("asset: " + asset_uri);
        lines.push_back("resolved: " + resolved_path.string());
        lines.push_back(
            "facts: scenes=" + std::to_string(facts.scenes.size()) +
            " nodes=" + std::to_string(facts.nodes.size()) +
            " meshes=" + std::to_string(facts.meshes.size()) +
            " primitives=" + std::to_string(facts.primitives.size()) +
            " materials=" + std::to_string(facts.materials.size()) +
            " textures=" + std::to_string(facts.textures.size()) +
            " images=" + std::to_string(facts.images.size()) +
            " samplers=" + std::to_string(facts.samplers.size()) +
            " diagnostics=" + std::to_string(facts.diagnostics.size())
        );

        for (asset::model::ModelDiagnostic const &diagnostic: facts.diagnostics) {
            lines.push_back(
                "diagnostic " + std::string{modelDiagnosticSeverityName(diagnostic.severity)} +
                " target=" + diagnostic.target.value + " message=" + diagnostic.message
            );
        }

        for (core::usize index = 0; index < facts.materials.size(); ++index) {
            asset::model::ModelMaterialFact const &material = facts.materials[index];
            lines.push_back(
                "material[" + std::to_string(index) + "] name=" + material.name +
                " base_color_factor=" + vec4Text(material.base_color) +
                " metallic_factor=" + std::to_string(material.metallic_factor) +
                " roughness_factor=" + std::to_string(material.roughness_factor) +
                " base_color_texture=" +
                (material.base_color_texture.has_value() ? std::to_string(*material.base_color_texture) : "<none>") +
                " metallic_roughness_texture=" +
                (material.metallic_roughness_texture.has_value() ? std::to_string(*material.metallic_roughness_texture) : "<none>") +
                " normal_texture=" +
                (material.normal_texture.has_value() ? std::to_string(*material.normal_texture) : "<none>") +
                " occlusion_texture=" +
                (material.occlusion_texture.has_value() ? std::to_string(*material.occlusion_texture) : "<none>") +
                " emissive_texture=" +
                (material.emissive_texture.has_value() ? std::to_string(*material.emissive_texture) : "<none>") +
                " emissive_factor=" + vec3Text(material.emissive_factor) +
                " alpha_mode=" + modelAlphaModeName(material.alpha_mode)
            );
        }

        for (core::usize index = 0; index < facts.textures.size(); ++index) {
            asset::model::ModelTextureFact const &texture = facts.textures[index];
            lines.push_back(
                "texture[" + std::to_string(index) + "] image=" +
                (texture.image.has_value() ? std::to_string(*texture.image) : "<none>") +
                " sampler=" + (texture.sampler.has_value() ? std::to_string(*texture.sampler) : "<none>")
            );
        }

        lines.push_back("products: static_meshes=" + std::to_string(static_mesh_products.size()));
        for (asset::model::StaticMeshProduct const &product: static_mesh_products) {
            lines.push_back(
                "product: " + product.product_uri +
                " material_slots=" + std::to_string(product.asset.material_slots.size())
            );
            for (core::usize slot_index = 0; slot_index < product.asset.material_slots.size(); ++slot_index) {
                asset::material::MaterialAsset const &material =
                    product.asset.material_slots[slot_index].default_material;
                lines.push_back(
                    "material_slot[" + std::to_string(slot_index) + "] name=" + material.name +
                    " base_color_factor=" + vec4Text(material.base_color) +
                    " metallic_factor=" + std::to_string(material.metallic_factor) +
                    " roughness_factor=" + std::to_string(material.roughness_factor) +
                    " base_color_texture=" + textureUri(material.base_color_texture) +
                    " metallic_roughness_texture=" + textureUri(material.metallic_roughness_texture) +
                    " normal_texture=" + textureUri(material.normal_texture) +
                    " occlusion_texture=" + textureUri(material.occlusion_texture) +
                    " emissive_texture=" + textureUri(material.emissive_texture) +
                    " normal_scale=" + std::to_string(material.normal_scale) +
                    " occlusion_strength=" + std::to_string(material.occlusion_strength) +
                    " emissive_factor=" + vec3Text(material.emissive_factor) +
                    " alpha_mode=" + alphaModeName(material.alpha_mode)
                );
            }
        }

        for (TextureLoadInspectReport const &load: texture_loads) {
            std::string line =
                "texture_load[" + load.usage + "] uri=" + load.uri + " ok=" + (load.ok ? "true" : "false");
            if (load.ok) {
                line += " width=" + std::to_string(load.width);
                line += " height=" + std::to_string(load.height);
                line += " format=" + std::string{image::pixelFormatName(load.format)};
                line += " gpu_format_hint=" + std::string{rhi::textureFormatName(load.gpu_format_hint)};
                line += " pixel_bytes=" + std::to_string(load.pixel_bytes);
            } else {
                line += " error=" + load.error;
            }
            lines.push_back(std::move(line));
        }
    }

    io::json::Value assetInspectJson(
        std::string const                                  &asset_uri,
        std::filesystem::path const                        &resolved_path,
        asset::model::ModelFactGraph const                 &facts,
        std::vector<asset::model::StaticMeshProduct> const &static_mesh_products,
        std::vector<TextureLoadInspectReport> const        &texture_loads
    ) {
        io::json::Value root  = io::json::Value::object();
        root["asset"]         = asset_uri;
        root["resolved_path"] = resolved_path.string();
        root["counts"]        = {
            {     "scenes",      facts.scenes.size()},
            {      "nodes",       facts.nodes.size()},
            {     "meshes",      facts.meshes.size()},
            { "primitives",  facts.primitives.size()},
            {  "materials",   facts.materials.size()},
            {   "textures",    facts.textures.size()},
            {     "images",      facts.images.size()},
            {   "samplers",    facts.samplers.size()},
            {"diagnostics", facts.diagnostics.size()},
        };

        root["diagnostics"] = io::json::Value::array();
        for (asset::model::ModelDiagnostic const &diagnostic: facts.diagnostics) {
            root["diagnostics"].push_back(
                {
                    {"severity", modelDiagnosticSeverityName(diagnostic.severity)},
                    {  "target",                          diagnostic.target.value},
                    { "message",                               diagnostic.message},
            }
            );
        }

        root["materials"] = io::json::Value::array();
        for (asset::model::ModelMaterialFact const &material: facts.materials) {
            root["materials"].push_back(
                {
                    {                   "address",                                                                       material.address.value},
                    {                      "name",                                                                                material.name},
                    {         "base_color_factor", {material.base_color.x, material.base_color.y, material.base_color.z, material.base_color.w}},
                    {           "metallic_factor",                                                                     material.metallic_factor},
                    {          "roughness_factor",                                                                    material.roughness_factor},
                    {        "base_color_texture",                                               optionalIndexJson(material.base_color_texture)},
                    {"metallic_roughness_texture",                                       optionalIndexJson(material.metallic_roughness_texture)},
                    {            "normal_texture",                                                   optionalIndexJson(material.normal_texture)},
                    {         "occlusion_texture",                                                optionalIndexJson(material.occlusion_texture)},
                    {          "emissive_texture",                                                 optionalIndexJson(material.emissive_texture)},
                    {           "emissive_factor",         {material.emissive_factor.x, material.emissive_factor.y, material.emissive_factor.z}},
                    {                "alpha_mode",                                                      modelAlphaModeName(material.alpha_mode)},
                    {              "alpha_cutoff",                                                                        material.alpha_cutoff},
                    {              "double_sided",                                                                        material.double_sided},
            }
            );
        }

        root["textures"] = io::json::Value::array();
        for (asset::model::ModelTextureFact const &texture: facts.textures) {
            root["textures"].push_back(
                {
                    {"address",              texture.address.value},
                    {   "name",                       texture.name},
                    {  "image",   optionalIndexJson(texture.image)},
                    {"sampler", optionalIndexJson(texture.sampler)},
            }
            );
        }

        root["images"] = io::json::Value::array();
        for (asset::model::ModelImageFact const &image: facts.images) {
            root["images"].push_back(
                {
                    {  "address",                  image.address.value},
                    {     "name",                           image.name},
                    {"mime_type",                      image.mime_type},
                    {    "width",                          image.width},
                    {   "height",                         image.height},
                    {   "format", image::pixelFormatName(image.format)},
            }
            );
        }

        root["products"]                  = io::json::Value::object();
        root["products"]["static_meshes"] = io::json::Value::array();
        for (asset::model::StaticMeshProduct const &product: static_mesh_products) {
            io::json::Value product_json   = io::json::Value::object();
            product_json["product_uri"]    = product.product_uri;
            product_json["material_slots"] = io::json::Value::array();
            for (asset::mesh::StaticMeshMaterialSlot const &slot: product.asset.material_slots) {
                asset::material::MaterialAsset const &material = slot.default_material;
                product_json["material_slots"].push_back(
                    {
                        {                      "name",                                                                                material.name},
                        {         "base_color_factor", {material.base_color.x, material.base_color.y, material.base_color.z, material.base_color.w}},
                        {           "metallic_factor",                                                                     material.metallic_factor},
                        {          "roughness_factor",                                                                    material.roughness_factor},
                        {        "base_color_texture",                                                      textureUri(material.base_color_texture)},
                        {"metallic_roughness_texture",                                              textureUri(material.metallic_roughness_texture)},
                        {            "normal_texture",                                                          textureUri(material.normal_texture)},
                        {         "occlusion_texture",                                                       textureUri(material.occlusion_texture)},
                        {          "emissive_texture",                                                        textureUri(material.emissive_texture)},
                        {              "normal_scale",                                                                        material.normal_scale},
                        {        "occlusion_strength",                                                                  material.occlusion_strength},
                        {           "emissive_factor",         {material.emissive_factor.x, material.emissive_factor.y, material.emissive_factor.z}},
                        {                "alpha_mode",                                                           alphaModeName(material.alpha_mode)},
                        {              "alpha_cutoff",                                                                        material.alpha_cutoff},
                        {              "double_sided",                                                                        material.double_sided},
                }
                );
            }
            root["products"]["static_meshes"].push_back(std::move(product_json));
        }

        root["texture_loads"] = io::json::Value::array();
        for (TextureLoadInspectReport const &load: texture_loads) {
            root["texture_loads"].push_back(
                {
                    {          "usage",                                   load.usage},
                    {            "uri",                                     load.uri},
                    {             "ok",                                      load.ok},
                    {          "width",                                   load.width},
                    {         "height",                                  load.height},
                    {         "format",          image::pixelFormatName(load.format)},
                    {"gpu_format_hint", rhi::textureFormatName(load.gpu_format_hint)},
                    {    "pixel_bytes",                             load.pixel_bytes},
                    {          "error",                                   load.error},
            }
            );
        }
        return root;
    }

} // namespace delta::grfx::console
