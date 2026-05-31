#include "asset/gltf/gltf_fact_importer.hpp"

#include "asset/gltf/gltf_node_transform.hpp"
#include "asset/model/model_diagnostic.hpp"
#include "asset/model/model_fact.hpp"
#include "asset/model/model_provenance.hpp"
#include "asset/source/asset_source_id.hpp"
#include "asset/source/source_range.hpp"
#include "core/types.hpp"

#include <optional>
#include <string>
#include <utility>

#define TINYGLTF_NOEXCEPTION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include <tiny_gltf.h>

namespace delta::grfx::asset::gltf {
    namespace {

        [[nodiscard]] asset::model::ModelAddress address(
            std::string const &source_uri,
            std::string const &fragment
        ) {
            return asset::model::modelAddress(source_uri, fragment);
        }

        [[nodiscard]] std::string indexedFragment(std::string_view kind, core::usize index) {
            std::string fragment{"#"};
            fragment += kind;
            fragment += "[";
            fragment += std::to_string(index);
            fragment += "]";
            return fragment;
        }

        [[nodiscard]] std::string primitiveFragment(core::usize mesh_index, core::usize primitive_index) {
            std::string fragment = indexedFragment("mesh", mesh_index);
            fragment += "/primitive[";
            fragment += std::to_string(primitive_index);
            fragment += "]";
            return fragment;
        }

        void addProvenance(
            asset::model::ModelFactGraph &graph,
            asset::model::ModelAddress    target,
            std::string                   source_path,
            std::string                   import_pass = "GltfFactImporter"
        ) {
            graph.provenance.push_back(asset::model::ModelProvenance{
                .target       = std::move(target),
                .source_range = asset::source::SourceRange{.source_path = source_path},
                .source_path  = std::move(source_path),
                .import_pass  = std::move(import_pass),
            });
        }

        void addDiagnostic(
            asset::model::ModelFactGraph         &graph,
            asset::model::ModelDiagnosticSeverity severity,
            asset::model::ModelDiagnosticCode     code,
            asset::model::ModelAddress            target,
            std::string                           message
        ) {
            graph.diagnostics.push_back(asset::model::ModelDiagnostic{
                .severity        = severity,
                .code            = code,
                .target          = std::move(target),
                .message         = std::move(message),
                .suggested_fixes = {},
            });
        }

        [[nodiscard]] asset::model::ModelPrimitiveTopology topologyFrom(int mode) noexcept {
            switch (mode) {
                case TINYGLTF_MODE_POINTS:
                    return asset::model::ModelPrimitiveTopology::Points;
                case TINYGLTF_MODE_LINE:
                    return asset::model::ModelPrimitiveTopology::Lines;
                case TINYGLTF_MODE_LINE_LOOP:
                    return asset::model::ModelPrimitiveTopology::LineLoop;
                case TINYGLTF_MODE_LINE_STRIP:
                    return asset::model::ModelPrimitiveTopology::LineStrip;
                case TINYGLTF_MODE_TRIANGLES:
                    return asset::model::ModelPrimitiveTopology::Triangles;
                case TINYGLTF_MODE_TRIANGLE_STRIP:
                    return asset::model::ModelPrimitiveTopology::TriangleStrip;
                case TINYGLTF_MODE_TRIANGLE_FAN:
                    return asset::model::ModelPrimitiveTopology::TriangleFan;
                default:
                    return asset::model::ModelPrimitiveTopology::Unknown;
            }
        }

        [[nodiscard]] asset::model::ModelAlphaMode alphaModeFrom(std::string const &alpha_mode) noexcept {
            if (alpha_mode == "MASK") {
                return asset::model::ModelAlphaMode::Mask;
            }
            if (alpha_mode == "BLEND") {
                return asset::model::ModelAlphaMode::Blend;
            }
            return asset::model::ModelAlphaMode::Opaque;
        }

        [[nodiscard]] std::optional<core::u32> indexIfValid(int index, core::usize size) noexcept {
            if (index < 0 || static_cast<core::usize>(index) >= size) {
                return std::nullopt;
            }
            return static_cast<core::u32>(index);
        }

        [[nodiscard]] asset::model::ModelTextureFilter filterFrom(int filter) noexcept {
            switch (filter) {
                case TINYGLTF_TEXTURE_FILTER_NEAREST:
                    return asset::model::ModelTextureFilter::Nearest;
                case TINYGLTF_TEXTURE_FILTER_LINEAR:
                    return asset::model::ModelTextureFilter::Linear;
                case TINYGLTF_TEXTURE_FILTER_NEAREST_MIPMAP_NEAREST:
                    return asset::model::ModelTextureFilter::NearestMipmapNearest;
                case TINYGLTF_TEXTURE_FILTER_LINEAR_MIPMAP_NEAREST:
                    return asset::model::ModelTextureFilter::LinearMipmapNearest;
                case TINYGLTF_TEXTURE_FILTER_NEAREST_MIPMAP_LINEAR:
                    return asset::model::ModelTextureFilter::NearestMipmapLinear;
                case TINYGLTF_TEXTURE_FILTER_LINEAR_MIPMAP_LINEAR:
                    return asset::model::ModelTextureFilter::LinearMipmapLinear;
                default:
                    return asset::model::ModelTextureFilter::Unknown;
            }
        }

        [[nodiscard]] asset::model::ModelTextureWrap wrapFrom(int wrap) noexcept {
            switch (wrap) {
                case TINYGLTF_TEXTURE_WRAP_REPEAT:
                    return asset::model::ModelTextureWrap::Repeat;
                case TINYGLTF_TEXTURE_WRAP_CLAMP_TO_EDGE:
                    return asset::model::ModelTextureWrap::ClampToEdge;
                case TINYGLTF_TEXTURE_WRAP_MIRRORED_REPEAT:
                    return asset::model::ModelTextureWrap::MirroredRepeat;
                default:
                    return asset::model::ModelTextureWrap::Unknown;
            }
        }

        [[nodiscard]] std::optional<core::u32> textureIndexIfValid(
            tinygltf::Model const       &raw,
            tinygltf::TextureInfo const &texture_info
        ) noexcept {
            return indexIfValid(texture_info.index, raw.textures.size());
        }

        [[nodiscard]] std::optional<core::u32> normalTextureIndexIfValid(
            tinygltf::Model const             &raw,
            tinygltf::NormalTextureInfo const &texture_info
        ) noexcept {
            return indexIfValid(texture_info.index, raw.textures.size());
        }

        [[nodiscard]] std::optional<core::u32> occlusionTextureIndexIfValid(
            tinygltf::Model const                &raw,
            tinygltf::OcclusionTextureInfo const &texture_info
        ) noexcept {
            return indexIfValid(texture_info.index, raw.textures.size());
        }

        void importScenes(
            tinygltf::Model const        &raw,
            std::string const            &source_uri,
            asset::model::ModelFactGraph &graph
        ) {
            if (raw.defaultScene >= 0 && static_cast<core::usize>(raw.defaultScene) < raw.scenes.size()) {
                graph.default_scene = static_cast<core::u32>(raw.defaultScene);
            }

            for (core::usize scene_index = 0; scene_index < raw.scenes.size(); ++scene_index) {
                tinygltf::Scene const       &scene = raw.scenes[scene_index];
                asset::model::ModelSceneFact fact{
                    .address    = address(source_uri, indexedFragment("scene", scene_index)),
                    .name       = scene.name,
                    .root_nodes = {},
                };
                for (int node_index: scene.nodes) {
                    if (node_index >= 0 && static_cast<core::usize>(node_index) < raw.nodes.size()) {
                        fact.root_nodes.push_back(static_cast<core::u32>(node_index));
                    }
                }
                addProvenance(graph, fact.address, "/scenes/" + std::to_string(scene_index));
                graph.scenes.push_back(std::move(fact));
            }
        }

        void importNodes(
            tinygltf::Model const        &raw,
            std::string const            &source_uri,
            asset::model::ModelFactGraph &graph
        ) {
            for (core::usize node_index = 0; node_index < raw.nodes.size(); ++node_index) {
                tinygltf::Node const           &node         = raw.nodes[node_index];
                auto const                      node_address = address(source_uri, indexedFragment("node", node_index));
                core::Result<GltfNodeTransform> transform    = localNodeTransform(node);

                asset::model::ModelNodeFact fact{
                    .address  = node_address,
                    .name     = node.name,
                    .children = {},
                    .mesh     = indexIfValid(node.mesh, raw.meshes.size()),
                };
                for (int child: node.children) {
                    if (child >= 0 && static_cast<core::usize>(child) < raw.nodes.size()) {
                        fact.children.push_back(static_cast<core::u32>(child));
                    }
                }

                if (core::ok(transform)) {
                    fact.local_matrix = transform->position;
                    fact.uses_matrix  = transform->uses_matrix;
                    if (transform->uses_matrix) {
                        addDiagnostic(
                            graph,
                            asset::model::ModelDiagnosticSeverity::Info,
                            asset::model::ModelDiagnosticCode::NodeTransformUsesMatrix,
                            node_address,
                            "GLB node uses a matrix transform."
                        );
                    }
                } else {
                    addDiagnostic(
                        graph,
                        asset::model::ModelDiagnosticSeverity::Error,
                        asset::model::ModelDiagnosticCode::UnsupportedAccessorType,
                        node_address,
                        transform.error().message
                    );
                }

                addProvenance(graph, fact.address, "/nodes/" + std::to_string(node_index));
                graph.nodes.push_back(std::move(fact));
            }
        }

        void importAccessors(
            tinygltf::Model const        &raw,
            std::string const            &source_uri,
            asset::model::ModelFactGraph &graph
        ) {
            for (core::usize accessor_index = 0; accessor_index < raw.accessors.size(); ++accessor_index) {
                tinygltf::Accessor const       &accessor = raw.accessors[accessor_index];
                asset::model::ModelAccessorFact fact{
                    .address        = address(source_uri, indexedFragment("accessor", accessor_index)),
                    .count          = static_cast<core::u32>(accessor.count),
                    .component_type = static_cast<core::u32>(accessor.componentType),
                    .type           = static_cast<core::u32>(accessor.type),
                    .normalized     = accessor.normalized,
                };
                addProvenance(graph, fact.address, "/accessors/" + std::to_string(accessor_index));
                graph.accessors.push_back(std::move(fact));
            }
        }

        void importMeshes(
            tinygltf::Model const        &raw,
            std::string const            &source_uri,
            asset::model::ModelFactGraph &graph
        ) {
            for (core::usize mesh_index = 0; mesh_index < raw.meshes.size(); ++mesh_index) {
                tinygltf::Mesh const       &mesh = raw.meshes[mesh_index];
                asset::model::ModelMeshFact mesh_fact{
                    .address    = address(source_uri, indexedFragment("mesh", mesh_index)),
                    .name       = mesh.name,
                    .primitives = {},
                };

                for (core::usize primitive_index = 0; primitive_index < mesh.primitives.size(); ++primitive_index) {
                    tinygltf::Primitive const &primitive              = mesh.primitives[primitive_index];
                    core::u32 const            global_primitive_index = static_cast<core::u32>(graph.primitives.size());
                    auto const                 primitive_address      = address(source_uri, primitiveFragment(mesh_index, primitive_index));

                    asset::model::ModelPrimitiveFact primitive_fact{
                        .address    = primitive_address,
                        .topology   = topologyFrom(primitive.mode),
                        .attributes = {},
                        .indices    = indexIfValid(primitive.indices, raw.accessors.size()),
                        .material   = indexIfValid(primitive.material, raw.materials.size()),
                    };
                    for (auto const &[semantic, accessor_index]: primitive.attributes) {
                        if (accessor_index >= 0 && static_cast<core::usize>(accessor_index) < raw.accessors.size()) {
                            primitive_fact.attributes.push_back(asset::model::ModelPrimitiveAttributeFact{
                                .semantic = semantic,
                                .accessor = static_cast<core::u32>(accessor_index),
                            });
                        }
                    }

                    if (primitive_fact.topology != asset::model::ModelPrimitiveTopology::Triangles) {
                        addDiagnostic(
                            graph,
                            asset::model::ModelDiagnosticSeverity::Warning,
                            asset::model::ModelDiagnosticCode::UnsupportedPrimitiveMode,
                            primitive_address,
                            "GLB primitive is not TRIANGLES; P0 renderer may not draw it."
                        );
                    }

                    mesh_fact.primitives.push_back(global_primitive_index);
                    addProvenance(
                        graph,
                        primitive_fact.address,
                        "/meshes/" + std::to_string(mesh_index) + "/primitives/" + std::to_string(primitive_index)
                    );
                    graph.primitives.push_back(std::move(primitive_fact));
                }

                addProvenance(graph, mesh_fact.address, "/meshes/" + std::to_string(mesh_index));
                graph.meshes.push_back(std::move(mesh_fact));
            }
        }

        void importMaterials(
            tinygltf::Model const        &raw,
            std::string const            &source_uri,
            asset::model::ModelFactGraph &graph
        ) {
            for (core::usize material_index = 0; material_index < raw.materials.size(); ++material_index) {
                tinygltf::Material const             &material = raw.materials[material_index];
                tinygltf::PbrMetallicRoughness const &pbr      = material.pbrMetallicRoughness;

                asset::model::ModelMaterialFact fact{
                    .address                    = address(source_uri, indexedFragment("material", material_index)),
                    .name                       = material.name,
                    .metallic_factor            = static_cast<float>(pbr.metallicFactor),
                    .roughness_factor           = static_cast<float>(pbr.roughnessFactor),
                    .base_color_texture         = textureIndexIfValid(raw, pbr.baseColorTexture),
                    .metallic_roughness_texture = textureIndexIfValid(raw, pbr.metallicRoughnessTexture),
                    .normal_texture             = normalTextureIndexIfValid(raw, material.normalTexture),
                    .occlusion_texture          = occlusionTextureIndexIfValid(raw, material.occlusionTexture),
                    .emissive_texture           = textureIndexIfValid(raw, material.emissiveTexture),
                    .alpha_mode                 = alphaModeFrom(material.alphaMode),
                    .alpha_cutoff               = static_cast<float>(material.alphaCutoff),
                    .double_sided               = material.doubleSided,
                };

                if (pbr.baseColorFactor.size() == 4U) {
                    fact.base_color = {
                        static_cast<float>(pbr.baseColorFactor[0]),
                        static_cast<float>(pbr.baseColorFactor[1]),
                        static_cast<float>(pbr.baseColorFactor[2]),
                        static_cast<float>(pbr.baseColorFactor[3]),
                    };
                }
                if (material.emissiveFactor.size() == 3U) {
                    fact.emissive_factor = {
                        static_cast<float>(material.emissiveFactor[0]),
                        static_cast<float>(material.emissiveFactor[1]),
                        static_cast<float>(material.emissiveFactor[2]),
                    };
                }

                addProvenance(graph, fact.address, "/materials/" + std::to_string(material_index));
                graph.materials.push_back(std::move(fact));
            }
        }

        void importTexturesImagesSamplers(
            tinygltf::Model const        &raw,
            std::string const            &source_uri,
            asset::model::ModelFactGraph &graph
        ) {
            for (core::usize texture_index = 0; texture_index < raw.textures.size(); ++texture_index) {
                tinygltf::Texture const       &texture = raw.textures[texture_index];
                asset::model::ModelTextureFact fact{
                    .address = address(source_uri, indexedFragment("texture", texture_index)),
                    .name    = texture.name,
                    .image   = indexIfValid(texture.source, raw.images.size()),
                    .sampler = indexIfValid(texture.sampler, raw.samplers.size()),
                };
                addProvenance(graph, fact.address, "/textures/" + std::to_string(texture_index));
                graph.textures.push_back(std::move(fact));
            }

            for (core::usize image_index = 0; image_index < raw.images.size(); ++image_index) {
                tinygltf::Image const       &image = raw.images[image_index];
                asset::model::ModelImageFact fact{
                    .address   = address(source_uri, indexedFragment("image", image_index)),
                    .name      = image.name,
                    .mime_type = image.mimeType,
                    .width     = image.width > 0 ? static_cast<core::u32>(image.width) : 0U,
                    .height    = image.height > 0 ? static_cast<core::u32>(image.height) : 0U,
                };
                addProvenance(graph, fact.address, "/images/" + std::to_string(image_index));
                graph.images.push_back(std::move(fact));
            }

            for (core::usize sampler_index = 0; sampler_index < raw.samplers.size(); ++sampler_index) {
                tinygltf::Sampler const       &sampler = raw.samplers[sampler_index];
                asset::model::ModelSamplerFact fact{
                    .address    = address(source_uri, indexedFragment("sampler", sampler_index)),
                    .min_filter = filterFrom(sampler.minFilter),
                    .mag_filter = filterFrom(sampler.magFilter),
                    .wrap_s     = wrapFrom(sampler.wrapS),
                    .wrap_t     = wrapFrom(sampler.wrapT),
                };
                addProvenance(graph, fact.address, "/samplers/" + std::to_string(sampler_index));
                graph.samplers.push_back(std::move(fact));
            }
        }

    } // namespace

    GltfFactImportResult importGltfFacts(GltfDocument const &document) {
        tinygltf::Model const &raw        = document.raw();
        std::string const     &source_uri = document.sourceUri().canonical_uri;

        asset::model::ModelFactGraph graph{};
        graph.source = asset::source::assetSourceId(source_uri);

        if (!document.warning().empty()) {
            addDiagnostic(
                graph,
                asset::model::ModelDiagnosticSeverity::Warning,
                asset::model::ModelDiagnosticCode::None,
                address(source_uri, "#document"),
                document.warning()
            );
        }

        importScenes(raw, source_uri, graph);
        importNodes(raw, source_uri, graph);
        importAccessors(raw, source_uri, graph);
        importMeshes(raw, source_uri, graph);
        importMaterials(raw, source_uri, graph);
        importTexturesImagesSamplers(raw, source_uri, graph);

        return graph;
    }

} // namespace delta::grfx::asset::gltf
