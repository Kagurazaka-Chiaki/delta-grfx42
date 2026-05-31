#include "console/cmd/asset_inspect.hpp"

#include "asset/asset_server.hpp"
#include "asset/gltf/gltf_document.hpp"
#include "asset/gltf/gltf_fact_importer.hpp"
#include "asset/gltf/static_mesh/cook.hpp"
#include "asset/model/model_fact_graph.hpp"
#include "asset/model/model_product.hpp"
#include "core/result.hpp"
#include "engine/subsystem/asset_subsystem.hpp"

#include <string>
#include <vector>

#include "console/cmd/asset_inspect_report.hpp"
#include "console/cmd/command_support.hpp"
#include "console/core/invocation.hpp"
#include "console/core/result.hpp"
#include "console/core/spec.hpp"
#include "io/json.hpp"

namespace delta::grfx::console {
    namespace {

        [[nodiscard]] CommandResult assetInspectCommand(CommandInvocation const &invocation) {
            std::string const *asset_uri = optionValue(invocation, "asset");
            if (asset_uri == nullptr || asset_uri->empty()) {
                return failureResult(2, "--asset is required.", "schema");
            }

            std::string format = "text";
            if (std::string const *format_option = optionValue(invocation, "format"); format_option != nullptr) {
                format = *format_option;
            }
            if (format != "text" && format != "json") {
                return failureResult(2, "Invalid --format value. Expected text or json.", "schema");
            }

            AssetSubsystem assets;
            core::Status   startup_status = assets.startup(AssetSubsystemConfig{});
            if (!core::ok(startup_status)) {
                return failureResult(1, "asset startup failed: " + startup_status.error().message, "runtime");
            }

            asset::AssetResolveResult const resolve_result = assets.server().resolveUri(*asset_uri);
            if (!core::ok(resolve_result)) {
                assets.shutdown();
                return failureResult(1, "asset resolve failed: " + resolve_result.error().message, "io");
            }

            core::Result<asset::gltf::GltfDocument> document = asset::gltf::loadGltfDocument(
                resolve_result->resolved_path,
                resolve_result->uri.canonical_uri
            );
            if (!core::ok(document)) {
                assets.shutdown();
                return failureResult(1, "gltf load failed: " + document.error().message, "io");
            }

            asset::gltf::GltfFactImportResult facts = asset::gltf::importGltfFacts(*document);
            if (!core::ok(facts)) {
                assets.shutdown();
                return failureResult(1, "gltf fact import failed: " + facts.error().message, "runtime");
            }

            asset::gltf::GltfStaticMeshCookResult static_mesh_products = asset::gltf::cookStaticMeshProductsFromGltf(
                *document,
                asset::gltf::GltfStaticMeshCookOptions{.source_canonical_uri = resolve_result->uri.canonical_uri}
            );
            if (!core::ok(static_mesh_products)) {
                assets.shutdown();
                return failureResult(1, "model cook failed: " + static_mesh_products.error().message, "runtime");
            }

            std::vector<MaterialTextureInspectRef> texture_refs;
            for (asset::model::StaticMeshProduct const &product: *static_mesh_products) {
                for (asset::mesh::StaticMeshMaterialSlot const &slot: product.asset.material_slots) {
                    appendMaterialTextureRefs(slot.default_material, texture_refs);
                }
            }
            std::vector<TextureLoadInspectResult> texture_loads = inspectTextureLoads(assets.server(), texture_refs);

            CommandResult result;
            if (format == "json") {
                result.stdout_lines.push_back(
                    assetInspectJson(
                        resolve_result->uri.canonical_uri,
                        resolve_result->resolved_path,
                        *facts,
                        *static_mesh_products,
                        texture_loads
                    )
                        .dump(2)
                );
            } else {
                appendAssetInspectText(
                    result.stdout_lines,
                    resolve_result->uri.canonical_uri,
                    resolve_result->resolved_path,
                    *facts,
                    *static_mesh_products,
                    texture_loads
                );
            }
            result.error_category = "ok";
            assets.shutdown();
            return result;
        }

    } // namespace

    void registerAssetInspectCommand(ConsoleKernel &kernel) {
        std::vector<std::string> const asset_inspect_options{
            "asset",
            "format",
        };

        kernel.registerCommand(
            CommandSpec{
                .name                = "asset-inspect",
                .aliases             = {},
                .help                = "Inspect a GLB model import, cooked products, and texture load status.",
                .allowed_options     = asset_inspect_options,
                .min_positional_args = 0,
                .max_positional_args = 0,
            },
            assetInspectCommand
        );
    }

} // namespace delta::grfx::console
