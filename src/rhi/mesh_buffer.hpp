#ifndef DELTA_GRFX_RHI_MESH_BUFFER_HPP
#define DELTA_GRFX_RHI_MESH_BUFFER_HPP

#include "core/result.hpp"
#include "rhi/types.hpp"

#include <span>

namespace delta::grfx::rhi {

    struct MeshBufferDesc {
        void const                          *vertices          = nullptr;
        core::usize                          vertex_size_bytes = 0;
        core::usize                          vertex_stride     = 0;
        std::span<VertexAttributeDesc const> vertex_attributes;
        void const                          *indices          = nullptr;
        core::usize                          index_size_bytes = 0;
        core::usize                          index_count      = 0;
    };

    class MeshBuffer {
      public:
        MeshBuffer()                              = default;
        MeshBuffer(MeshBuffer const &)            = delete;
        MeshBuffer &operator=(MeshBuffer const &) = delete;
        MeshBuffer(MeshBuffer &&)                 = delete;
        MeshBuffer &operator=(MeshBuffer &&)      = delete;
        ~MeshBuffer();

        core::Status create(MeshBufferDesc const &desc);
        void         destroy();
        void         drawIndexed() const;
        void         drawIndexedRange(core::usize index_start, core::usize index_count) const;

        bool isValid() const;

      private:
        core::u32   vertex_array_  = 0;
        core::u32   vertex_buffer_ = 0;
        core::u32   index_buffer_  = 0;
        core::usize index_count_   = 0;
    };

} // namespace delta::grfx::rhi

#endif // DELTA_GRFX_RHI_MESH_BUFFER_HPP
