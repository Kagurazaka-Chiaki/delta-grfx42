#ifndef DELTA_GRFX_RHI_DYNAMIC_VERTEX_BUFFER_HPP
#define DELTA_GRFX_RHI_DYNAMIC_VERTEX_BUFFER_HPP

#include "core/result.hpp"
#include "core/types.hpp"
#include "rhi/types.hpp"

#include <span>

namespace delta::grfx::rhi {

    struct DynamicVertexBufferDesc {
        core::usize                          vertex_stride = 0;
        std::span<VertexAttributeDesc const> vertex_attributes;
    };

    class DynamicVertexBuffer {
      public:
        DynamicVertexBuffer()                                       = default;
        DynamicVertexBuffer(DynamicVertexBuffer const &)            = delete;
        DynamicVertexBuffer &operator=(DynamicVertexBuffer const &) = delete;
        DynamicVertexBuffer(DynamicVertexBuffer &&)                 = delete;
        DynamicVertexBuffer &operator=(DynamicVertexBuffer &&)      = delete;
        ~DynamicVertexBuffer();

        [[nodiscard]] core::Status create(DynamicVertexBufferDesc const &desc);
        void                       destroy();
        [[nodiscard]] bool         update(void const *vertices, core::usize size_bytes, core::usize vertex_count);
        void                       draw(PrimitiveTopology topology) const;

        [[nodiscard]] bool        isValid() const noexcept;
        [[nodiscard]] core::usize vertexCount() const noexcept;

      private:
        core::u32   vertex_array_  = 0;
        core::u32   vertex_buffer_ = 0;
        core::usize vertex_count_  = 0;
    };

    void drawProcedural(PrimitiveTopology topology, core::usize vertex_count);

} // namespace delta::grfx::rhi

#endif // DELTA_GRFX_RHI_DYNAMIC_VERTEX_BUFFER_HPP
