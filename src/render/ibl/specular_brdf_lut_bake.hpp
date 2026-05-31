#ifndef DELTA_GRFX_RENDER_IBL_SPECULAR_BRDF_LUT_BAKE_HPP
#define DELTA_GRFX_RENDER_IBL_SPECULAR_BRDF_LUT_BAKE_HPP

#include "core/types.hpp"
#include "math/vector.hpp"

#include <vector>

namespace delta::grfx::render {

    inline constexpr core::u32 kDefaultSpecularBrdfLutSize        = 128;
    inline constexpr core::u32 kDefaultSpecularBrdfLutSampleCount = 256;

    struct CpuSpecularBrdfLutImage {
        core::u32               size = 0;
        std::vector<math::Vec2> texels;

        [[nodiscard]] bool       isValid() const noexcept;
        [[nodiscard]] math::Vec2 texel(core::u32 x, core::u32 y) const noexcept;
    };

    struct SpecularBrdfLutBakeDesc {
        core::u32 size         = kDefaultSpecularBrdfLutSize;
        core::u32 sample_count = kDefaultSpecularBrdfLutSampleCount;
    };

    [[nodiscard]] CpuSpecularBrdfLutImage bakeSpecularBrdfLut(SpecularBrdfLutBakeDesc const &desc = {});

    void writeR16G16B16A16Float(std::vector<core::u16> &target, CpuSpecularBrdfLutImage const &image);

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_IBL_SPECULAR_BRDF_LUT_BAKE_HPP
