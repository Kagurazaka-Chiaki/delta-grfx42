#ifndef DELTA_GRFX_PERSIST_SCENE_SCENE_COMPONENT_CODEC_REGISTRY_HPP
#define DELTA_GRFX_PERSIST_SCENE_SCENE_COMPONENT_CODEC_REGISTRY_HPP

#include "core/result.hpp"

#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "persist/scene/scene_component_codec.hpp"

namespace delta::grfx::persist::scene {

    class SceneComponentCodecRegistry {
      public:
        [[nodiscard]] core::Status                                          add(std::unique_ptr<SceneComponentCodec> codec);
        [[nodiscard]] SceneComponentCodec const                            *find(std::string_view component_id) const noexcept;
        [[nodiscard]] std::span<std::unique_ptr<SceneComponentCodec> const> codecs() const noexcept;

      private:
        std::vector<std::unique_ptr<SceneComponentCodec>>            codecs_;
        std::unordered_map<std::string, SceneComponentCodec const *> by_id_;
    };
} // namespace delta::grfx::persist::scene

#endif // DELTA_GRFX_PERSIST_SCENE_SCENE_COMPONENT_CODEC_REGISTRY_HPP
