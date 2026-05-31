#ifndef DELTA_GRFX_RHI_RENDER_TARGET_HPP
#define DELTA_GRFX_RHI_RENDER_TARGET_HPP

#include "core/result.hpp"
#include "core/types.hpp"
#include "rhi/texture.hpp"
#include "rhi/types.hpp"

#include <vector>

#include "color/encoding.hpp"

namespace delta::grfx::rhi {

    struct RenderTargetReadback {
        Extent2D              extent;
        color::ColorEncoding  encoding = color::kSrgbEncoding;
        std::vector<core::u8> pixels_rgba8;
    };

    class RenderTarget {
      public:
        RenderTarget()                                = default;
        RenderTarget(RenderTarget const &)            = delete;
        RenderTarget &operator=(RenderTarget const &) = delete;
        RenderTarget(RenderTarget &&)                 = delete;
        RenderTarget &operator=(RenderTarget &&)      = delete;
        ~RenderTarget();

        core::Status create(Extent2D extent);
        void         destroy();
        bool         resize(Extent2D extent);

        void begin(ClearColor clear_color);
        void end();

        void blitColorToDefaultFramebuffer(Extent2D destination_extent) const;

        [[nodiscard]] core::Result<RenderTargetReadback> readColorRgba8() const;
        core::u32                                        textureId() const;
        [[nodiscard]] Texture2DView                      colorTextureView() const noexcept;
        [[nodiscard]] Texture2DView                      depthTextureView() const noexcept;
        Extent2D                                         extent() const;

      private:
        core::u32 framebuffer_          = 0;
        core::u32 color_texture_        = 0;
        core::u32 depth_texture_        = 0;
        core::i32 previous_framebuffer_ = 0;
        Extent2D  extent_;
    };

} // namespace delta::grfx::rhi

#endif // DELTA_GRFX_RHI_RENDER_TARGET_HPP
