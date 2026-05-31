#include "rhi/dynamic_vertex_buffer.hpp"

#include "rhi/types.hpp"

#include <glad/glad.h>

namespace delta::grfx::rhi {
    namespace {

        [[nodiscard]] GLint vertexFormatComponentCount(VertexFormat format) noexcept {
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

        [[nodiscard]] GLenum primitiveTopologyToOpenGL(PrimitiveTopology topology) noexcept {
            switch (topology) {
                case PrimitiveTopology::TriangleList:
                    return GL_TRIANGLES;
                case PrimitiveTopology::LineList:
                    return GL_LINES;
            }

            return GL_TRIANGLES;
        }

        [[nodiscard]] GLuint proceduralVertexArray() noexcept {
            static GLuint vertex_array = 0;
            if (vertex_array == 0) {
                glGenVertexArrays(1, &vertex_array);
            }
            return vertex_array;
        }

    } // namespace

    DynamicVertexBuffer::~DynamicVertexBuffer() {
        destroy();
    }

    core::Status DynamicVertexBuffer::create(DynamicVertexBufferDesc const &desc) {
        if (desc.vertex_stride == 0 || desc.vertex_attributes.empty()) {
            return core::fail(core::ErrorCode::InvalidArgument, "Dynamic vertex buffer descriptor is incomplete.");
        }

        destroy();

        glGenVertexArrays(1, &vertex_array_);
        glGenBuffers(1, &vertex_buffer_);
        if (vertex_array_ == 0 || vertex_buffer_ == 0) {
            destroy();
            return core::fail(core::ErrorCode::RuntimeError, "Failed to create dynamic vertex buffer.");
        }

        glBindVertexArray(vertex_array_);
        glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_);
        glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);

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
        return {};
    }

    void DynamicVertexBuffer::destroy() {
        if (vertex_buffer_ != 0) {
            glDeleteBuffers(1, &vertex_buffer_);
            vertex_buffer_ = 0;
        }
        if (vertex_array_ != 0) {
            glDeleteVertexArrays(1, &vertex_array_);
            vertex_array_ = 0;
        }
        vertex_count_ = 0;
    }

    bool DynamicVertexBuffer::update(void const *vertices, core::usize size_bytes, core::usize vertex_count) {
        if (!isValid() || vertices == nullptr || size_bytes == 0 || vertex_count == 0) {
            return false;
        }

        glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer_);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(size_bytes), vertices, GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        vertex_count_ = vertex_count;
        return true;
    }

    void DynamicVertexBuffer::draw(PrimitiveTopology topology) const {
        if (!isValid() || vertex_count_ == 0) {
            return;
        }

        glBindVertexArray(vertex_array_);
        glDrawArrays(primitiveTopologyToOpenGL(topology), 0, static_cast<GLsizei>(vertex_count_));
        glBindVertexArray(0);
    }

    bool DynamicVertexBuffer::isValid() const noexcept {
        return vertex_array_ != 0 && vertex_buffer_ != 0;
    }

    core::usize DynamicVertexBuffer::vertexCount() const noexcept {
        return vertex_count_;
    }

    void drawProcedural(PrimitiveTopology topology, core::usize vertex_count) {
        if (vertex_count == 0) {
            return;
        }

        glBindVertexArray(proceduralVertexArray());
        glDrawArrays(primitiveTopologyToOpenGL(topology), 0, static_cast<GLsizei>(vertex_count));
        glBindVertexArray(0);
    }

} // namespace delta::grfx::rhi
