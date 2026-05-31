#ifndef DELTA_GRFX_RENDER_RESOURCE_GPU_MESH_HPP
#define DELTA_GRFX_RENDER_RESOURCE_GPU_MESH_HPP

#include "core/result.hpp"
#include "rhi/mesh_buffer.hpp"

namespace delta::grfx::render {

    // GpuMesh 只包装 GPU 侧 buffer 和 draw metadata；不表达 asset、scene component 或每帧提交项。
    class GpuMesh {
      public:
        GpuMesh()                           = default;
        GpuMesh(GpuMesh const &)            = delete;
        GpuMesh &operator=(GpuMesh const &) = delete;
        GpuMesh(GpuMesh &&)                 = delete;
        GpuMesh &operator=(GpuMesh &&)      = delete;
        ~GpuMesh();

        [[nodiscard]] core::Status create(rhi::MeshBufferDesc const &desc);
        void                       destroy();
        void                       drawIndexed() const;
        void                       drawIndexedRange(core::usize index_start, core::usize index_count) const;
        [[nodiscard]] bool         isValid() const;
        [[nodiscard]] core::usize  indexCount() const noexcept;

      private:
        rhi::MeshBuffer mesh_buffer_;
        core::usize     index_count_ = 0;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_RESOURCE_GPU_MESH_HPP
