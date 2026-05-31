#ifndef DELTA_GRFX_RENDER_IBL_EQUIRECTANGULAR_CUBEMAP_HPP
#define DELTA_GRFX_RENDER_IBL_EQUIRECTANGULAR_CUBEMAP_HPP

#include "asset/texture/hdr_texture_loader.hpp"
#include "core/types.hpp"
#include "render/ibl/diffuse_irradiance_bake.hpp"

namespace delta::grfx::render {

    struct EquirectangularCubemapBakeDesc {
        asset::texture::HdrTextureAsset const *source = nullptr;
        core::u32                              size   = 0;
    };

    [[nodiscard]] CpuCubemapImage bakeEquirectangularHdrToCubemap(
        EquirectangularCubemapBakeDesc const &desc
    );

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_IBL_EQUIRECTANGULAR_CUBEMAP_HPP
