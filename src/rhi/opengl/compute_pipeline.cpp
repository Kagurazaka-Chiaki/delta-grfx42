#include "rhi/compute_pipeline.hpp"

#include "core/logger.hpp"

#include <glad/glad.h>

#include <cstddef>
#include <string>

namespace delta::grfx::rhi {
    namespace {

        [[nodiscard]] std::string shaderInfoLog(core::u32 shader) {
            GLint log_length = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_length);
            if (log_length <= 1) {
                return {};
            }

            std::string log(static_cast<std::size_t>(log_length), '\0');
            GLsizei     written = 0;
            glGetShaderInfoLog(shader, log_length, &written, log.data());
            log.resize(static_cast<std::size_t>(written));
            return log;
        }

        [[nodiscard]] std::string programInfoLog(core::u32 program) {
            GLint log_length = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_length);
            if (log_length <= 1) {
                return {};
            }

            std::string log(static_cast<std::size_t>(log_length), '\0');
            GLsizei     written = 0;
            glGetProgramInfoLog(program, log_length, &written, log.data());
            log.resize(static_cast<std::size_t>(written));
            return log;
        }

    } // namespace

    ComputePipeline::~ComputePipeline() {
        destroy();
    }

    core::Status ComputePipeline::create(ComputePipelineDesc const &desc) {
        if (!isValidComputePipelineDesc(desc)) {
            return core::fail(core::ErrorCode::InvalidArgument, "Compute pipeline shader source cannot be null or empty.");
        }

        destroy();

        core::u32 const shader = glCreateShader(GL_COMPUTE_SHADER);
        glShaderSource(shader, 1, &desc.compute_source, nullptr);
        glCompileShader(shader);

        GLint compile_status = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &compile_status);
        if (compile_status != GL_TRUE) {
            DELTA_GRFX_LOG_ERROR("OpenGL compute shader compilation failed: {}", shaderInfoLog(shader));
            glDeleteShader(shader);
            return core::fail(core::ErrorCode::RuntimeError, "OpenGL compute shader compilation failed.");
        }

        program_ = glCreateProgram();
        glAttachShader(program_, shader);
        glLinkProgram(program_);
        glDeleteShader(shader);

        GLint link_status = GL_FALSE;
        glGetProgramiv(program_, GL_LINK_STATUS, &link_status);
        if (link_status != GL_TRUE) {
            DELTA_GRFX_LOG_ERROR("OpenGL compute pipeline link failed: {}", programInfoLog(program_));
            destroy();
            return core::fail(core::ErrorCode::RuntimeError, "OpenGL compute pipeline link failed.");
        }

        return {};
    }

    void ComputePipeline::destroy() {
        if (program_ != 0) {
            glDeleteProgram(program_);
            program_ = 0;
        }
    }

    void ComputePipeline::dispatch(core::u32 groups_x, core::u32 groups_y, core::u32 groups_z) const {
        if (!isValid() || groups_x == 0U || groups_y == 0U || groups_z == 0U) {
            return;
        }

        glUseProgram(program_);
        glDispatchCompute(groups_x, groups_y, groups_z);
        glUseProgram(0);
    }

    void ComputePipeline::setInt(char const *name, int value) const {
        if (!isValid() || name == nullptr) {
            return;
        }

        GLint previous_program = 0;
        glGetIntegerv(GL_CURRENT_PROGRAM, &previous_program);
        glUseProgram(program_);
        GLint const location = glGetUniformLocation(program_, name);
        if (location >= 0) {
            glUniform1i(location, value);
        }
        glUseProgram(static_cast<GLuint>(previous_program));
    }

    bool ComputePipeline::isValid() const noexcept {
        return program_ != 0;
    }

    void memoryBarrierForTextureFetch() {
        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
    }

} // namespace delta::grfx::rhi
