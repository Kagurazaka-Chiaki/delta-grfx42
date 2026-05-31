#ifndef DELTA_GRFX_FEATURE_CAMERA_SCHEMA_HPP
#define DELTA_GRFX_FEATURE_CAMERA_SCHEMA_HPP

#include "scene/schema.hpp"

namespace delta::grfx::scene {
    class SceneComponentRegistryBuilder;
}

namespace delta::grfx::feature {

    [[nodiscard]] scene::ComponentSchema cameraComponentSchema() noexcept;
    void                                 registerCameraSceneFeature(scene::SceneComponentRegistryBuilder &registry);

} // namespace delta::grfx::feature

#endif // DELTA_GRFX_FEATURE_CAMERA_SCHEMA_HPP
