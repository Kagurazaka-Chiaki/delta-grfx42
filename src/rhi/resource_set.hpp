#ifndef DELTA_GRFX_RHI_RESOURCE_SET_HPP
#define DELTA_GRFX_RHI_RESOURCE_SET_HPP

#include "core/types.hpp"

#include <span>
#include <string_view>

namespace delta::grfx::rhi {

    class Texture2D;
    struct Texture2DView;
    class TextureCube;
    struct TextureCubeView;
    class UniformBuffer;

    struct UniformBufferBinding {
        std::string_view     resource_name;
        UniformBuffer const *buffer = nullptr;
    };

    struct Texture2DBinding {
        std::string_view     resource_name;
        Texture2D const     *texture      = nullptr;
        Texture2DView const *texture_view = nullptr;
    };

    struct TextureCubeBinding {
        std::string_view       resource_name;
        TextureCube const     *texture      = nullptr;
        TextureCubeView const *texture_view = nullptr;
    };

    struct ResourceSetDesc {
        std::span<UniformBufferBinding const> uniform_buffers;
        std::span<Texture2DBinding const>     textures_2d;
        std::span<TextureCubeBinding const>   texture_cubes;
    };

    class ResourceSet {
      public:
        ResourceSet() = default;

        explicit ResourceSet(ResourceSetDesc desc) : desc_(desc) {}

        [[nodiscard]] ResourceSetDesc const &desc() const noexcept {
            return desc_;
        }

      private:
        ResourceSetDesc desc_;
    };

} // namespace delta::grfx::rhi

#endif // DELTA_GRFX_RHI_RESOURCE_SET_HPP
