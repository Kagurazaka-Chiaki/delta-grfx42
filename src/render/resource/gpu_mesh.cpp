#include "render/resource/gpu_mesh.hpp"

#include "core/types.hpp"
#include "rhi/mesh_buffer.hpp"

#include <utility>

namespace delta::grfx::render {

    GpuMesh::~GpuMesh() {
        destroy();
    }

    core::Status GpuMesh::create(rhi::MeshBufferDesc const &desc) {
        core::Status status = mesh_buffer_.create(desc);
        if (!core::ok(status)) {
            index_count_ = 0;
            return core::fail(std::move(status.error()));
        }

        index_count_ = desc.index_count;
        return {};
    }

    void GpuMesh::destroy() {
        mesh_buffer_.destroy();
        index_count_ = 0;
    }

    void GpuMesh::drawIndexed() const {
        mesh_buffer_.drawIndexed();
    }

    void GpuMesh::drawIndexedRange(core::usize index_start, core::usize index_count) const {
        mesh_buffer_.drawIndexedRange(index_start, index_count);
    }

    bool GpuMesh::isValid() const {
        return mesh_buffer_.isValid();
    }

    core::usize GpuMesh::indexCount() const noexcept {
        return index_count_;
    }

} // namespace delta::grfx::render
