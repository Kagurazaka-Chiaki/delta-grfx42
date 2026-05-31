#ifndef DELTA_GRFX_RENDER_IBL_CUBEMAP_PIXELS_HPP
#define DELTA_GRFX_RENDER_IBL_CUBEMAP_PIXELS_HPP

#include "core/types.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "render/ibl/diffuse_irradiance_bake.hpp"
#include "render/ibl/skybox_faces.hpp"

#include <vector>

namespace delta::grfx::render {

    inline constexpr core::u32 kDefaultDiffuseIrradianceSize = 16;

    void writeR16G16B16A16Float(std::vector<core::u16> &target, CpuCubemapImage const &image, core::u32 face_index);

    [[nodiscard]] CpuCubemapImage makeLinearCpuCubemap(
        LoadedSkyboxFaces const &loaded_faces,
        core::u32                max_size
    );

    [[nodiscard]] CpuCubemapImage makeIrradianceSourceCubemap(
        LoadedSkyboxFaces const &loaded_faces,
        core::u32                max_size = kDefaultDiffuseIrradianceSize
    );

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_IBL_CUBEMAP_PIXELS_HPP
