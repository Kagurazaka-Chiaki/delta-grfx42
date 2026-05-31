#ifndef DELTA_GRFX_RENDER_SERVER_VIEWPORT_RENDER_TARGET_HPP
#define DELTA_GRFX_RENDER_SERVER_VIEWPORT_RENDER_TARGET_HPP

#include "core/result.hpp"
#include "core/types.hpp"
#include "platform/window.hpp"
#include "rhi/render_target.hpp"

namespace delta::grfx::render {

    class ViewportRenderTarget {
      public:
        ViewportRenderTarget()                                        = default;
        ViewportRenderTarget(ViewportRenderTarget const &)            = delete;
        ViewportRenderTarget &operator=(ViewportRenderTarget const &) = delete;
        ViewportRenderTarget(ViewportRenderTarget &&)                 = delete;
        ViewportRenderTarget &operator=(ViewportRenderTarget &&)      = delete;
        ~ViewportRenderTarget();

        core::Status create(int width, int height);
        void         destroy();
        bool         resize(int width, int height);

        void begin();
        void end();
        void presentToDefaultFramebuffer(FramebufferSize destination_size) const;

        [[nodiscard]] core::Result<rhi::RenderTargetReadback> readColorRgba8() const;
        core::u32                                             textureId() const;
        [[nodiscard]] rhi::Texture2DView                      colorTextureView() const noexcept;
        [[nodiscard]] rhi::Texture2DView                      depthTextureView() const noexcept;
        FramebufferSize                                       size() const;

      private:
        rhi::RenderTarget render_target_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_SERVER_VIEWPORT_RENDER_TARGET_HPP
