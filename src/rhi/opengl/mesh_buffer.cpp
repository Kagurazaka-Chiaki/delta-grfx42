#include "rhi/mesh_buffer.hpp"

#include "rhi/types.hpp"

#include <glad/glad.h>

namespace delta::grfx::rhi {
    namespace {

        GLint vertexFormatComponentCount(VertexFormat format) {
            switch (format) {
                case VertexFormat::Float2:
                    return 2;
                case VertexFormat::Float3:
                    return 3;
                case VertexFormat::Float4:
                    return 4;
            }

            return 0;
        }

    } // namespace

    MeshBuffer::~MeshBuffer() {
        destroy();
    }

    core::Status MeshBuffer::create(MeshBufferDesc const &desc) {
        if (desc.vertices == nullptr || desc.indices == nullptr || desc.vertex_size_bytes == 0 ||
            desc.index_size_bytes == 0 || desc.vertex_stride == 0 || desc.index_count == 0 ||
            desc.vertex_attributes.empty()) {
            return core::fail(core::ErrorCode::InvalidArgument, "Mesh buffer descriptor is incomplete.");
        }

        destroy();

        glGenVertexArrays(1, &vertex_array_);
        glGenBuffers(1, &vertex_buffer_);
        glGenBuffers(1, &index_buffer_);

        glBindVertexArray(vertex_array_);

        glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(desc.vertex_size_bytes), desc.vertices, GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer_);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(desc.index_size_bytes), desc.indices, GL_STATIC_DRAW);

        for (VertexAttributeDesc const &attribute: desc.vertex_attributes) {
            glEnableVertexAttribArray(attribute.location);
            glVertexAttribPointer(
                attribute.location,
                vertexFormatComponentCount(attribute.format),
                GL_FLOAT,
                GL_FALSE,
                static_cast<GLsizei>(desc.vertex_stride),
                reinterpret_cast<void const *>(attribute.offset)
            );
        }

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);

        index_count_ = desc.index_count;
        return {};
    }

    void MeshBuffer::destroy() {
        if (index_buffer_ != 0) {
            glDeleteBuffers(1, &index_buffer_);
            index_buffer_ = 0;
        }

        if (vertex_buffer_ != 0) {
            glDeleteBuffers(1, &vertex_buffer_);
            vertex_buffer_ = 0;
        }

        if (vertex_array_ != 0) {
            glDeleteVertexArrays(1, &vertex_array_);
            vertex_array_ = 0;
        }

        index_count_ = 0;
    }

    void MeshBuffer::drawIndexed() const {
        if (!isValid()) {
            return;
        }

        glBindVertexArray(vertex_array_);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(index_count_), GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }

    void MeshBuffer::drawIndexedRange(core::usize index_start, core::usize index_count) const {
        if (!isValid() || index_count == 0 || index_start > index_count_ || index_count > index_count_ - index_start) {
            return;
        }

        glBindVertexArray(vertex_array_);
        glDrawElements(
            GL_TRIANGLES,
            static_cast<GLsizei>(index_count),
            GL_UNSIGNED_INT,
            reinterpret_cast<void const *>(index_start * sizeof(core::u32))
        );
        glBindVertexArray(0);
    }

    bool MeshBuffer::isValid() const {
        return vertex_array_ != 0 && index_buffer_ != 0 && index_count_ > 0;
    }

} // namespace delta::grfx::rhi
