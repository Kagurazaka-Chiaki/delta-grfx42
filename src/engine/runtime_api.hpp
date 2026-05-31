#ifndef DELTA_GRFX_ENGINE_RUNTIME_API_HPP
#define DELTA_GRFX_ENGINE_RUNTIME_API_HPP

#include "asset/material/material_asset.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/entity_preset.hpp"
#include "scene/server.hpp"
#include "scene/world.hpp"

#include "coordinate/space.hpp"
#include "feature/camera/component.hpp"
#include "feature/camera/world_camera.hpp"
#include "feature/directional_light/component.hpp"
#include "feature/directional_light/preset.hpp"
#include "feature/point_light/component.hpp"
#include "feature/point_light/preset.hpp"
#include "feature/skybox/component.hpp"
#include "feature/skybox/preset.hpp"
#include "feature/static_mesh/component.hpp"
#include "feature/static_mesh/preset.hpp"

namespace delta::grfx {

    // Runtime API 是应用层常用类型的轻量聚合入口。
    // 这里仅转发高频 scene / asset / coordinate 名称，不改变底层模块所有权。

    // Scene 构建语义：用于应用层创建实体描述、组件和相机。
    using CameraComponent           = scene::CameraComponent;
    using CameraDesc                = scene::CameraDesc;
    using DirectionalLightComponent = scene::DirectionalLightComponent;
    using EntityId                  = scene::EntityId;
    using EntityPreset              = scene::EntityPreset;
    using EntityPresetBuilder       = scene::EntityPresetBuilder;
    using PointLightComponent       = scene::PointLightComponent;
    using SceneServer               = scene::SceneServer;
    using StaticMeshComponent       = scene::StaticMeshComponent;
    using SkyboxComponent           = scene::SkyboxComponent;
    using TransformComponent        = scene::TransformComponent;

    // Asset 引用语义：只描述要绑定的资源，不拥有实际资产数据。
    using MaterialAssetRef   = asset::material::MaterialAssetRef;
    using StaticMeshAssetRef = asset::mesh::StaticMeshAssetRef;

    // Coordinate 语义：用于显式表达资源空间和运行时世界空间转换。
    using WorldSpaceId = coordinate::WorldSpaceId;

    // Scene builder 入口。
    using scene::directionalLightPreset;
    using scene::entityPreset;
    using scene::pointLightPreset;
    using scene::skyboxPreset;
    using scene::staticMeshPreset;

    // 常用 asset ref 构造函数。
    using asset::material::assetMaterialAssetRef;
    using asset::material::builtinDefaultMaterialAssetRef;
    using asset::mesh::assetStaticMeshAssetRef;
    using asset::mesh::builtinCubeStaticMeshAssetRef;

} // namespace delta::grfx

#endif // DELTA_GRFX_ENGINE_RUNTIME_API_HPP
