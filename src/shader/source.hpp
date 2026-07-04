#ifndef DELTA_GRFX_SHADER_SOURCE_HPP
#define DELTA_GRFX_SHADER_SOURCE_HPP

#include "asset/asset_id.hpp"
#include "core/hash.hpp"

#include <string>
#include <string_view>
#include <utility>

namespace delta::grfx::shader {

    enum class ShaderStage {
        Vertex,
        Fragment,
        Compute,
    };

    enum class ShaderLanguage {
        Glsl,
        Slang,
    };

    enum class ShaderToolchain {
        Glsl,
        Slang,
    };

    // ShaderSourceRef 描述 shader 源文件的领域语义，不拥有源码文本或后端 GPU 对象。
    struct ShaderSourceRef {
        ShaderStage     stage     = ShaderStage::Vertex;
        ShaderLanguage  language  = ShaderLanguage::Glsl;
        ShaderToolchain toolchain = ShaderToolchain::Glsl;
        asset::AssetId  asset_id{};
        std::string     canonical_uri;
        std::string     entry_point = "main";

        [[nodiscard]] bool operator==(ShaderSourceRef const &) const = default;
    };

    [[nodiscard]] inline ShaderSourceRef shaderSourceRef(
        ShaderStage     stage,
        std::string     canonical_uri,
        ShaderLanguage  language    = ShaderLanguage::Glsl,
        std::string     entry_point = "main",
        ShaderToolchain toolchain   = ShaderToolchain::Glsl
    ) {
        asset::AssetId const asset_id{core::hashString64(canonical_uri)};
        return ShaderSourceRef{
            .stage         = stage,
            .language      = language,
            .toolchain     = toolchain,
            .asset_id      = asset_id,
            .canonical_uri = std::move(canonical_uri),
            .entry_point   = std::move(entry_point),
        };
    }

    [[nodiscard]] inline std::string_view shaderStageName(ShaderStage stage) noexcept {
        switch (stage) {
            case ShaderStage::Vertex:
                return "vertex";
            case ShaderStage::Fragment:
                return "fragment";
            case ShaderStage::Compute:
                return "compute";
        }

        return "unknown";
    }

    [[nodiscard]] inline std::string_view shaderLanguageName(ShaderLanguage language) noexcept {
        switch (language) {
            case ShaderLanguage::Glsl:
                return "glsl";
            case ShaderLanguage::Slang:
                return "slang";
        }

        return "unknown";
    }

    [[nodiscard]] inline std::string_view shaderToolchainName(ShaderToolchain toolchain) noexcept {
        switch (toolchain) {
            case ShaderToolchain::Glsl:
                return "glsl";
            case ShaderToolchain::Slang:
                return "slang";
        }

        return "unknown";
    }

} // namespace delta::grfx::shader

#endif // DELTA_GRFX_SHADER_SOURCE_HPP
