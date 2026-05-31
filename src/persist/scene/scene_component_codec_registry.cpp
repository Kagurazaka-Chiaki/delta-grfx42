#include "persist/scene/scene_component_codec_registry.hpp"

#include "core/result.hpp"

#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace delta::grfx::persist::scene {

    core::Status SceneComponentCodecRegistry::add(std::unique_ptr<SceneComponentCodec> codec) {
        if (codec == nullptr) {
            return core::fail(core::ErrorCode::InvalidArgument, "Scene component codec must not be null.");
        }

        std::string component_id{codec->componentId()};
        if (component_id.empty()) {
            return core::fail(core::ErrorCode::InvalidArgument, "Scene component codec id must not be empty.");
        }
        if (by_id_.contains(component_id)) {
            return core::fail(
                core::ErrorCode::InvalidArgument,
                "Scene component codec is already registered: " + component_id
            );
        }

        SceneComponentCodec const *codec_ptr = codec.get();
        codecs_.push_back(std::move(codec));
        by_id_[std::move(component_id)] = codec_ptr;
        return {};
    }

    SceneComponentCodec const *SceneComponentCodecRegistry::find(std::string_view component_id) const noexcept {
        auto const found = by_id_.find(std::string{component_id});
        if (found == by_id_.end()) {
            return nullptr;
        }
        return found->second;
    }

    std::span<std::unique_ptr<SceneComponentCodec> const> SceneComponentCodecRegistry::codecs() const noexcept {
        return codecs_;
    }

} // namespace delta::grfx::persist::scene
