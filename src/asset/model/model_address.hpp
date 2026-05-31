#ifndef DELTA_GRFX_ASSET_MODEL_MODEL_ADDRESS_HPP
#define DELTA_GRFX_ASSET_MODEL_MODEL_ADDRESS_HPP

#include <string>
#include <string_view>
#include <utility>

namespace delta::grfx::asset::model {

    // ModelAddress 是 AI/editor/CLI 操作模型事实的稳定目标地址。
    struct ModelAddress {
        std::string value;
    };

    [[nodiscard]] inline ModelAddress modelAddress(std::string value) {
        return ModelAddress{.value = std::move(value)};
    }

    [[nodiscard]] inline ModelAddress modelAddress(std::string_view source_uri, std::string_view fragment) {
        std::string value{source_uri};
        value += fragment;
        return ModelAddress{.value = std::move(value)};
    }

    [[nodiscard]] inline bool isValid(ModelAddress const &address) noexcept {
        return !address.value.empty();
    }

    [[nodiscard]] inline bool operator==(ModelAddress const &lhs, ModelAddress const &rhs) noexcept {
        return lhs.value == rhs.value;
    }

} // namespace delta::grfx::asset::model

#endif // DELTA_GRFX_ASSET_MODEL_MODEL_ADDRESS_HPP
