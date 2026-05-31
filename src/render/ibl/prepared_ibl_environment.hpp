#ifndef DELTA_GRFX_RENDER_IBL_PREPARED_IBL_ENVIRONMENT_HPP
#define DELTA_GRFX_RENDER_IBL_PREPARED_IBL_ENVIRONMENT_HPP

#include "core/types.hpp"

namespace delta::grfx::rhi {
    class Texture2D;
    class TextureCube;
} // namespace delta::grfx::rhi

namespace delta::grfx::render {

    // PreparedIblEnvironment 表达 render side 已准备好的环境贴图语义。
    // 当前首刀只建立边界，真实 IBL bake/cache 会在后续切片接入。
    struct PreparedIblEnvironment {
        bool                    has_background               = false;
        bool                    has_diffuse_irradiance       = false;
        bool                    has_specular_ibl             = false;
        rhi::TextureCube const *background_cubemap           = nullptr;
        rhi::TextureCube const *diffuse_irradiance_cubemap   = nullptr;
        rhi::TextureCube const *specular_prefiltered_cubemap = nullptr;
        rhi::Texture2D const   *specular_brdf_lut            = nullptr;
        rhi::TextureCube const *fallback_black_cubemap       = nullptr;
        rhi::Texture2D const   *fallback_brdf_lut            = nullptr;
        core::f32               diffuse_intensity            = 0.0F;
        core::f32               specular_intensity           = 0.0F;
        core::u32               specular_mip_count           = 0;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_IBL_PREPARED_IBL_ENVIRONMENT_HPP
