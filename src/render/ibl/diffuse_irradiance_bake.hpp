#ifndef DELTA_GRFX_RENDER_IBL_DIFFUSE_IRRADIANCE_BAKE_HPP
#define DELTA_GRFX_RENDER_IBL_DIFFUSE_IRRADIANCE_BAKE_HPP

#include "core/types.hpp"
#include "math/vector.hpp"
#include "render/ibl/cubemap_face.hpp"

#include <array>
#include <vector>

namespace delta::grfx::render {

    struct CpuCubemapImage {
        core::u32                                              size = 0;
        std::array<std::vector<math::Vec3>, kCubemapFaceCount> faces;

        [[nodiscard]] bool       isValid() const noexcept;
        [[nodiscard]] math::Vec3 texel(CubemapFace face, core::u32 x, core::u32 y) const noexcept;
        [[nodiscard]] math::Vec3 sampleDirection(math::Vec3 direction) const noexcept;
    };

    struct DiffuseIrradianceBakeDesc {
        CpuCubemapImage const *source      = nullptr;
        core::u32              output_size = 0;
    };

    [[nodiscard]] CpuCubemapImage makeConstantCpuCubemap(core::u32 size, math::Vec3 value);

    [[nodiscard]] CpuCubemapImage bakeDiffuseIrradiance(DiffuseIrradianceBakeDesc const &desc);

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_IBL_DIFFUSE_IRRADIANCE_BAKE_HPP
