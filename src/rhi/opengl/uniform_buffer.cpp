#include "rhi/uniform_buffer.hpp"

#include "core/types.hpp"

#include <glad/glad.h>

namespace delta::grfx::rhi {

    UniformBuffer::~UniformBuffer() {
        destroy();
    }

    core::Status UniformBuffer::create(UniformBufferDesc const &desc) {
        if (desc.size_bytes == 0) {
            return core::fail(core::ErrorCode::InvalidArgument, "Uniform buffer size must be greater than zero.");
        }

        destroy();

        glGenBuffers(1, &buffer_);
        glBindBuffer(GL_UNIFORM_BUFFER, buffer_);
        glBufferData(GL_UNIFORM_BUFFER, static_cast<GLsizeiptr>(desc.size_bytes), nullptr, GL_DYNAMIC_DRAW);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);

        size_bytes_ = desc.size_bytes;
        return {};
    }

    void UniformBuffer::destroy() {
        if (buffer_ != 0) {
            glDeleteBuffers(1, &buffer_);
            buffer_ = 0;
        }

        size_bytes_ = 0;
    }

    bool UniformBuffer::update(void const *data, core::usize size_bytes, core::usize offset_bytes) {
        if (!isValid() || data == nullptr || size_bytes == 0 || offset_bytes > size_bytes_ ||
            size_bytes > size_bytes_ - offset_bytes) {
            return false;
        }

        glBindBuffer(GL_UNIFORM_BUFFER, buffer_);
        glBufferSubData(
            GL_UNIFORM_BUFFER,
            static_cast<GLintptr>(offset_bytes),
            static_cast<GLsizeiptr>(size_bytes),
            data
        );
        glBindBuffer(GL_UNIFORM_BUFFER, 0);
        return true;
    }

    void UniformBuffer::bindToSlot(core::u32 binding_slot) const {
        if (!isValid()) {
            return;
        }

        glBindBufferBase(GL_UNIFORM_BUFFER, binding_slot, buffer_);
    }

    bool UniformBuffer::isValid() const {
        return buffer_ != 0 && size_bytes_ > 0;
    }

    core::usize UniformBuffer::sizeBytes() const {
        return size_bytes_;
    }

} // namespace delta::grfx::rhi
