#ifndef DELTA_GRFX_FEATURE_SKYBOX_PERSIST_HPP
#define DELTA_GRFX_FEATURE_SKYBOX_PERSIST_HPP

#include "core/result.hpp"

namespace delta::grfx::persist::scene {
    class SceneComponentCodecRegistry;
}

namespace delta::grfx::scene {

    [[nodiscard]] core::Status registerSkyboxScenePersistCodec(
        persist::scene::SceneComponentCodecRegistry &registry
    );

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_FEATURE_SKYBOX_PERSIST_HPP
