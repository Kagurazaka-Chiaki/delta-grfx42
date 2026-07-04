#include "engine/sample_scene.hpp"

#include "asset/gltf/gltf_document.hpp"
#include "asset/gltf/gltf_fact_importer.hpp"
#include "asset/gltf/static_mesh/cook.hpp"
#include "asset/model/model_asset_builder.hpp"
#include "asset/model/model_bounds.hpp"
#include "asset/model/model_fact_graph.hpp"
#include "asset/model/model_product.hpp"
#include "asset/texture/texture_asset.hpp"
#include "camera/framing.hpp"
#include "camera/projection.hpp"
#include "core/logger.hpp"
#include "core/result.hpp"
#include "engine/application.hpp"
#include "engine/runtime_api.hpp"
#include "scene/server.hpp"

#include <algorithm>
#include <cmath>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "coordinate/texture.hpp"
#include "feature/camera/world_camera.hpp"
#include "feature/model/component.hpp"

namespace delta::grfx {
    namespace {

        constexpr std::string_view kDefaultSampleSceneAppName  = "delta-grfx02 Box GLB";
        constexpr std::string_view kDefaultSampleSceneAssetUri = "content://models/Box.glb";

        struct SampleModelLoad {
            asset::model::ModelAsset                     model;
            std::vector<asset::model::StaticMeshProduct> static_meshes;
        };

        [[nodiscard]] core::Result<SampleModelLoad> loadSampleModel(
            Application     &app,
            std::string_view asset_uri
        ) {
            asset::AssetResolveResult const resolve_result = app.assets().resolveUri(asset_uri);
            if (!core::ok(resolve_result)) {
                return core::fail(
                    resolve_result.error().code,
                    "Sample model URI resolve failed: " + resolve_result.error().message
                );
            }

            core::Result<asset::gltf::GltfDocument> document = asset::gltf::loadGltfDocument(
                resolve_result->resolved_path,
                resolve_result->uri.canonical_uri
            );
            if (!core::ok(document)) {
                return core::fail(document.error().code, "Sample GLB document load failed: " + document.error().message);
            }

            asset::gltf::GltfFactImportResult facts = asset::gltf::importGltfFacts(*document);
            if (!core::ok(facts)) {
                return core::fail(facts.error().code, "Sample GLB fact import failed: " + facts.error().message);
            }
            if (asset::model::hasFatalDiagnostics(*facts)) {
                return core::fail(core::ErrorCode::ParseError, "Sample GLB fact import produced fatal diagnostics.");
            }

            asset::model::ModelAsset model_asset = asset::model::buildModelAsset(*facts);
            if (!asset::model::isValid(model_asset)) {
                return core::fail(core::ErrorCode::ParseError, "Sample GLB produced an invalid ModelAsset.");
            }

            asset::gltf::GltfStaticMeshCookResult static_meshes =
                asset::gltf::cookStaticMeshProductsFromGltf(*document);
            if (!core::ok(static_meshes)) {
                return core::fail(
                    static_meshes.error().code,
                    "Sample GLB static mesh cook failed: " + static_meshes.error().message
                );
            }

            DELTA_GRFX_LOG_INFO("Model sample uri: {}", resolve_result->uri.canonical_uri);
            DELTA_GRFX_LOG_INFO("Model sample resolved path: {}", resolve_result->resolved_path.string());
            DELTA_GRFX_LOG_INFO(
                "Model sample facts: scenes={}, nodes={}, meshes={}, primitives={}, materials={}, textures={}, images={}, diagnostics={}",
                facts->scenes.size(),
                facts->nodes.size(),
                facts->meshes.size(),
                facts->primitives.size(),
                facts->materials.size(),
                facts->textures.size(),
                facts->images.size(),
                facts->diagnostics.size()
            );

            return SampleModelLoad{
                .model         = std::move(model_asset),
                .static_meshes = std::move(*static_meshes),
            };
        }

        void frameMainCameraToSampleModel(
            Application                                     &app,
            std::span<asset::model::StaticMeshProduct const> products,
            float                                            preview_aspect_ratio
        ) {
            std::optional<asset::mesh::StaticMeshBounds> const bounds = asset::model::staticMeshProductBounds(products);
            if (!bounds.has_value()) {
                return;
            }

            scene::EntityId const camera_entity = scene::findMainCameraEntity(app.world());
            if (!camera_entity.isValid()) {
                return;
            }

            camera::Camera current_camera = scene::camera(app.world(), camera_entity);
            if (std::isfinite(preview_aspect_ratio) && preview_aspect_ratio > 0.0F) {
                camera::Projection projection = current_camera.projection();
                camera::setAspectRatio(projection, preview_aspect_ratio);
                current_camera.setProjection(projection);
            }

            camera::CameraFrameBounds const frame_bounds{
                .minimum = bounds->minimum,
                .maximum = bounds->maximum,
            };
            math::Vec3 const center = camera::frameBoundsCenter(frame_bounds);

            math::Vec3 const forward = {0.0F, 0.0F, -1.0F};
            math::Vec3 const up      = app.world().settings().world_up;

            std::optional<math::Scalar> const distance =
                camera::cameraFrameDistanceForBounds(frame_bounds, current_camera, center, forward, up);
            if (!distance.has_value() || !std::isfinite(*distance)) {
                return;
            }

            math::Vec3 const eye = center - forward * *distance;
            if (!camera::isFiniteFramePoint(eye)) {
                return;
            }

            math::Scalar depth_extent = 0.0F;
            for (math::Vec3 const corner: camera::frameBoundsCorners(frame_bounds)) {
                depth_extent = std::max(depth_extent, std::abs(math::dot(corner - center, forward)));
            }
            math::Scalar const safe_radius =
                math::maximum(camera::frameBoundsRadius(frame_bounds, center), camera::kMinimumFrameRadius);
            depth_extent = math::maximum(depth_extent, camera::kMinimumFrameRadius);

            current_camera.setCameraToWorld(camera::cameraToWorldFromLookAt(eye, center, up));
            math::Scalar const near_plane =
                math::maximum(math::Scalar{0.001F}, *distance - depth_extent - safe_radius * math::Scalar{0.5F});
            math::Scalar const far_plane =
                math::maximum(near_plane + math::Scalar{0.1F}, *distance + depth_extent + safe_radius * math::Scalar{2.0F});
            camera::Projection projection = current_camera.projection();
            camera::setNearPlane(projection, near_plane);
            camera::setFarPlane(projection, far_plane);
            current_camera.setProjection(projection);
            scene::setCamera(app.world(), camera_entity, current_camera);
        }

    } // namespace

    std::string_view defaultSampleSceneAppName() noexcept {
        return kDefaultSampleSceneAppName;
    }

    std::string_view defaultSampleSceneAssetUri() noexcept {
        return kDefaultSampleSceneAssetUri;
    }

    core::Status populateSampleScene(
        Application     &app,
        std::string_view asset_uri,
        float            preview_aspect_ratio,
        std::string_view environment_uri
    ) {
        core::Result<SampleModelLoad> const model_load = loadSampleModel(app, asset_uri);
        if (!core::ok(model_load)) {
            return core::fail(model_load.error().code, "Model sample load failed: " + model_load.error().message);
        }

        std::string const canonical_uri = model_load->model.source.canonical_uri;

        scene::SceneServer   &server = app.scene();
        scene::ModelComponent model_component;
        model_component.model = asset::model::assetModelAssetRef(canonical_uri);
        model_component.scene = model_load->model.default_scene.value_or(0U);
        (void) server.spawn(scene::entityPreset("Model Sample").with(std::move(model_component)).build());
        frameMainCameraToSampleModel(
            app,
            std::span<asset::model::StaticMeshProduct const>{model_load->static_meshes},
            preview_aspect_ratio
        );

        auto skybox = skyboxPreset();
        if (!environment_uri.empty()) {
            skybox.environmentMap(asset::texture::assetTextureAssetRef(std::string{environment_uri}, coordinate::TextureVOrigin::Top));
        }
        (void) server.spawn(skybox.build());
        (void) server.spawn(
            directionalLightPreset("Sun").color({1.0F, 0.95F, 0.85F}).intensity(1.0F).build()
        );
        (void) server.spawn(
            pointLightPreset("Fill Light")
                .position({1.5F, 1.8F, 2.0F})
                .color({0.55F, 0.7F, 1.0F})
                .intensity(3.0F)
                .range(6.0F)
                .build()
        );

        return {};
    }

    core::Status populateDefaultSampleScene(
        Application     &app,
        float            preview_aspect_ratio,
        std::string_view environment_uri
    ) {
        return populateSampleScene(app, kDefaultSampleSceneAssetUri, preview_aspect_ratio, environment_uri);
    }

} // namespace delta::grfx
