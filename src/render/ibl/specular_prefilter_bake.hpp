#ifndef DELTA_GRFX_RENDER_IBL_SPECULAR_PREFILTER_BAKE_HPP
#define DELTA_GRFX_RENDER_IBL_SPECULAR_PREFILTER_BAKE_HPP

#include "core/types.hpp"
#include "math/vector.hpp"
#include "render/ibl/cubemap_face.hpp"
#include "render/ibl/diffuse_irradiance_bake.hpp"

#include <array>
#include <vector>

namespace delta::grfx::render {

    inline constexpr core::u32 kDefaultSpecularPrefilterBaseSize    = 128;
    inline constexpr core::u32 kDefaultSpecularPrefilterMipCount    = 6;
    inline constexpr core::u32 kDefaultSpecularPrefilterSampleCount = 128;

    struct SpecularPrefilterBakeDesc {
        CpuCubemapImage const *source       = nullptr;
        core::u32              base_size    = kDefaultSpecularPrefilterBaseSize;
        core::u32              mip_count    = kDefaultSpecularPrefilterMipCount;
        core::u32              sample_count = kDefaultSpecularPrefilterSampleCount;
    };

    struct CpuSpecularPrefilterMip {
        core::u32                                              size = 0;
        std::array<std::vector<math::Vec3>, kCubemapFaceCount> faces;

        [[nodiscard]] bool       isValid() const noexcept;
        [[nodiscard]] math::Vec3 texel(CubemapFace face, core::u32 x, core::u32 y) const noexcept;
    };

    struct CpuSpecularPrefilteredCubemap {
        core::u32                            base_size = 0;
        std::vector<CpuSpecularPrefilterMip> mips;

        [[nodiscard]] bool      isValid() const noexcept;
        [[nodiscard]] core::u32 mipCount() const noexcept;
    };

    [[nodiscard]] CpuSpecularPrefilteredCubemap bakeSpecularPrefilteredCubemap(
        SpecularPrefilterBakeDesc const &desc = {}
    );

    void writeR16G16B16A16Float(
        std::vector<core::u16>              &target,
        CpuSpecularPrefilteredCubemap const &image,
        core::u32                            mip_index,
        core::u32                            face_index
    );

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_IBL_SPECULAR_PREFILTER_BAKE_HPP
