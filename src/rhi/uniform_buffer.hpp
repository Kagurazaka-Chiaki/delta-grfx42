#ifndef DELTA_GRFX_RHI_UNIFORM_BUFFER_HPP
#define DELTA_GRFX_RHI_UNIFORM_BUFFER_HPP

#include "core/result.hpp"
#include "core/types.hpp"

namespace delta::grfx::rhi {

    struct UniformBufferDesc {
        core::usize size_bytes = 0;
    };

    class UniformBuffer {
      public:
        UniformBuffer()                                 = default;
        UniformBuffer(UniformBuffer const &)            = delete;
        UniformBuffer &operator=(UniformBuffer const &) = delete;
        UniformBuffer(UniformBuffer &&)                 = delete;
        UniformBuffer &operator=(UniformBuffer &&)      = delete;
        ~UniformBuffer();

        core::Status create(UniformBufferDesc const &desc);
        void         destroy();
        bool         update(void const *data, core::usize size_bytes, core::usize offset_bytes = 0);
        void         bindToSlot(core::u32 binding_slot) const;

        [[nodiscard]] bool        isValid() const;
        [[nodiscard]] core::usize sizeBytes() const;

      private:
        core::u32   buffer_     = 0;
        core::usize size_bytes_ = 0;
    };

} // namespace delta::grfx::rhi

#endif // DELTA_GRFX_RHI_UNIFORM_BUFFER_HPP
