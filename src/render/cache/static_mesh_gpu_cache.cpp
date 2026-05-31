#include "render/cache/static_mesh_gpu_cache.hpp"

#include "asset/asset_server.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/mesh/static_mesh_loader.hpp"
#include "asset/model/model_product_cache.hpp"
#include "core/logger.hpp"
#include "core/types.hpp"
#include "mesh/mesh_data.hpp"
#include "mesh/tangent.hpp"
#include "render/resource/gpu_mesh.hpp"
#include "rhi/types.hpp"

#include <cstddef>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "coordinate/space.hpp"

namespace delta::grfx::render {
    namespace {

        struct StaticMeshGpuVertex {
            float position[3];
            float normal[3];
            float tex_coord[2];
            float tangent[4];
        };

        [[nodiscard]] StaticMeshGpuVertex makeStaticMeshGpuVertex(mesh::MeshVertex const &vertex) noexcept {
            return {
                .position  = {vertex.position.x, vertex.position.y, vertex.position.z},
                .normal    = {vertex.normal.x, vertex.normal.y, vertex.normal.z},
                .tex_coord = {vertex.tex_coord.x, vertex.tex_coord.y},
                .tangent   = {vertex.tangent.x, vertex.tangent.y, vertex.tangent.z, vertex.tangent.w},
            };
        }

        [[nodiscard]] std::vector<StaticMeshGpuVertex> makeStaticMeshGpuVertices(
            mesh::MeshData const &mesh_data
        ) {
            std::vector<StaticMeshGpuVertex> vertices;
            vertices.reserve(mesh_data.vertices.size());
            for (mesh::MeshVertex const &vertex: mesh_data.vertices) {
                vertices.push_back(makeStaticMeshGpuVertex(vertex));
            }
            return vertices;
        }

        [[nodiscard]] std::string makeCacheKey(asset::mesh::StaticMeshAssetRef const &static_mesh) {
            if (asset::mesh::isBuiltinStaticMeshAsset(static_mesh, asset::mesh::BuiltinStaticMeshAssetKind::Cube)) {
                return static_mesh.canonical_uri;
            }

            if (static_mesh.kind == asset::mesh::StaticMeshAssetRefKind::Asset) {
                if (static_mesh.canonical_uri.empty()) {
                    return {};
                }

                return static_mesh.canonical_uri + "#source_space=" +
                       coordinate::worldSpaceName(static_mesh.source_space) + "#target_space=" +
                       coordinate::worldSpaceName(static_mesh.target_space);
            }

            return {};
        }

    } // namespace

    void StaticMeshGpuCache::initialize(
        asset::AssetServer const        &asset_server,
        asset::model::ModelProductCache &model_product_cache
    ) noexcept {
        asset_server_        = &asset_server;
        model_product_cache_ = &model_product_cache;
    }

    void StaticMeshGpuCache::shutdown() {
        failed_mesh_cache_keys_.clear();
        mesh_cache_.clear();
        model_product_cache_ = nullptr;
        asset_server_        = nullptr;
    }

    StaticMeshGpuCacheEntry *StaticMeshGpuCache::resolve(StaticMeshRenderItem const &item) {
        if (item.geometry_source == StaticMeshGeometrySourceKind::ModelStaticMeshProduct) {
            return resolve(item.mesh_product);
        }
        return resolve(item.mesh);
    }

    StaticMeshGpuCacheEntry *StaticMeshGpuCache::resolve(asset::mesh::StaticMeshAssetRef const &static_mesh) {
        std::string const cache_key = makeCacheKey(static_mesh);
        if (cache_key.empty() || failed_mesh_cache_keys_.contains(cache_key)) {
            return nullptr;
        }

        auto const existing_mesh = mesh_cache_.find(cache_key);
        if (existing_mesh != mesh_cache_.end()) {
            return existing_mesh->second.get();
        }

        if (asset_server_ == nullptr) {
            failed_mesh_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Cannot load static mesh '{}': asset server is unavailable.", cache_key);
            return nullptr;
        }

        asset::mesh::StaticMeshAssetLoader const     loader{*asset_server_};
        asset::mesh::StaticMeshAssetLoadResult const load_result = loader.load(static_mesh);
        if (!core::ok(load_result)) {
            failed_mesh_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Failed to load static mesh '{}': {}", cache_key, load_result.error().message);
            return nullptr;
        }

        auto         gpu_mesh      = std::make_unique<StaticMeshGpuCacheEntry>();
        core::Status upload_status = upload(load_result->asset, *gpu_mesh);
        if (!core::ok(upload_status)) {
            failed_mesh_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Failed to upload static mesh '{}': {}", cache_key, upload_status.error().message);
            return nullptr;
        }

        StaticMeshGpuCacheEntry *result = gpu_mesh.get();
        mesh_cache_.insert_or_assign(cache_key, std::move(gpu_mesh));
        return result;
    }

    StaticMeshGpuCacheEntry *StaticMeshGpuCache::resolve(asset::model::StaticMeshProductRef const &product_ref) {
        if (!asset::model::isValid(product_ref)) {
            return nullptr;
        }

        std::string const cache_key = "model-product:" + product_ref.product_uri;
        if (failed_mesh_cache_keys_.contains(cache_key)) {
            return nullptr;
        }

        auto const existing_mesh = mesh_cache_.find(cache_key);
        if (existing_mesh != mesh_cache_.end()) {
            return existing_mesh->second.get();
        }

        if (model_product_cache_ == nullptr) {
            failed_mesh_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Cannot load static mesh product '{}': model product cache is unavailable.", cache_key);
            return nullptr;
        }

        asset::model::StaticMeshProduct const *product = model_product_cache_->resolveStaticMeshProduct(product_ref);
        if (product == nullptr) {
            failed_mesh_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Failed to resolve static mesh product '{}'.", cache_key);
            return nullptr;
        }

        auto         gpu_mesh      = std::make_unique<StaticMeshGpuCacheEntry>();
        core::Status upload_status = upload(product->asset, *gpu_mesh);
        if (!core::ok(upload_status)) {
            failed_mesh_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Failed to upload static mesh product '{}': {}", cache_key, upload_status.error().message);
            return nullptr;
        }

        StaticMeshGpuCacheEntry *result = gpu_mesh.get();
        mesh_cache_.insert_or_assign(cache_key, std::move(gpu_mesh));
        return result;
    }

    core::Status StaticMeshGpuCache::upload(
        asset::mesh::StaticMeshAsset const &asset,
        StaticMeshGpuCacheEntry            &gpu_mesh
    ) {
        if (!asset.isValid()) {
            return core::fail(core::ErrorCode::InvalidArgument, "Static mesh asset is invalid.");
        }

        constexpr core::usize kPositionOffset = offsetof(StaticMeshGpuVertex, position);
        constexpr core::usize kNormalOffset   = offsetof(StaticMeshGpuVertex, normal);
        constexpr core::usize kTexCoordOffset = offsetof(StaticMeshGpuVertex, tex_coord);
        constexpr core::usize kTangentOffset  = offsetof(StaticMeshGpuVertex, tangent);
        // clang-format off
        constexpr rhi::VertexAttributeDesc kVertexAttributes[] = {
            {0, rhi::VertexFormat::Float3, kPositionOffset},
            {1, rhi::VertexFormat::Float3, kNormalOffset},
            {2, rhi::VertexFormat::Float2, kTexCoordOffset},
            {3, rhi::VertexFormat::Float4, kTangentOffset},
        };
        // clang-format on

        mesh::MeshData mesh_data = asset.lods.front().mesh;
        mesh::generateMissingTangents(mesh_data);
        std::vector<StaticMeshGpuVertex> gpu_vertices = makeStaticMeshGpuVertices(mesh_data);

        core::Status const create_status = gpu_mesh.mesh.create(
            {
                .vertices          = gpu_vertices.data(),
                .vertex_size_bytes = gpu_vertices.size() * sizeof(StaticMeshGpuVertex),
                .vertex_stride     = sizeof(StaticMeshGpuVertex),
                .vertex_attributes = std::span{kVertexAttributes},
                .indices           = mesh_data.indices.data(),
                .index_size_bytes  = mesh_data.indices.size() * sizeof(core::u32),
                .index_count       = mesh_data.indices.size(),
            }
        );
        if (!core::ok(create_status)) {
            return core::fail(create_status.error());
        }

        asset::mesh::StaticMeshAssetLod const &lod = asset.lods.front();
        gpu_mesh.primitives                        = lod.primitives;
        gpu_mesh.material_slots                    = asset.material_slots;
        return {};
    }

} // namespace delta::grfx::render
