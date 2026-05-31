#include "rhi/graphics_pipeline.hpp"

#include "core/logger.hpp"
#include "core/types.hpp"
#include "math/matrix.hpp"
#include "math/vector.hpp"
#include "rhi/resource_set.hpp"
#include "rhi/texture.hpp"
#include "rhi/uniform_buffer.hpp"
#include "shader/binding_layout.hpp"

#include <glad/glad.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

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

        core::u32 compileShader(core::u32 shader_type, char const *stage_name, char const *source) {
            core::u32 const shader = glCreateShader(shader_type);
            glShaderSource(shader, 1, &source, nullptr);
            glCompileShader(shader);

            GLint compile_status = GL_FALSE;
            glGetShaderiv(shader, GL_COMPILE_STATUS, &compile_status);
            if (compile_status != GL_TRUE) {
                DELTA_GRFX_LOG_ERROR(
                    "OpenGL {} shader compilation failed: {}",
                    stage_name,
                    shaderInfoLog(shader)
                );
                glDeleteShader(shader);
                return 0;
            }

            return shader;
        }

        [[nodiscard]] GLenum depthCompareOpToOpenGL(DepthCompareOp compare_op) noexcept {
            switch (compare_op) {
                case DepthCompareOp::Less:
                    return GL_LESS;
                case DepthCompareOp::LessEqual:
                    return GL_LEQUAL;
                case DepthCompareOp::Always:
                    return GL_ALWAYS;
            }

            return GL_LESS;
        }

        [[nodiscard]] GLenum rasterFillModeToOpenGL(RasterFillMode fill_mode) noexcept {
            switch (fill_mode) {
                case RasterFillMode::Solid:
                    return GL_FILL;
                case RasterFillMode::Wireframe:
                    return GL_LINE;
            }

            return GL_FILL;
        }

        [[nodiscard]] GLenum cullModeToOpenGL(CullMode cull_mode) noexcept {
            switch (cull_mode) {
                case CullMode::Back:
                    return GL_BACK;
                case CullMode::Front:
                    return GL_FRONT;
                case CullMode::None:
                    return GL_BACK;
            }

            return GL_BACK;
        }

        [[nodiscard]] GLenum frontFaceToOpenGL(FrontFace front_face) noexcept {
            switch (front_face) {
                case FrontFace::CounterClockwise:
                    return GL_CCW;
                case FrontFace::Clockwise:
                    return GL_CW;
            }

            return GL_CCW;
        }

        [[nodiscard]] shader::OpenGLUniformBlockBinding const *findUniformBlockBinding(
            shader::OpenGLShaderBindingMap const &binding_map,
            std::string_view                      resource_name
        ) noexcept {
            return shader::findOpenGLUniformBlock(binding_map, resource_name);
        }

        [[nodiscard]] shader::OpenGLSampledTextureBinding const *findSampledTextureBinding(
            shader::OpenGLShaderBindingMap const &binding_map,
            std::string_view                      resource_name
        ) noexcept {
            return shader::findOpenGLSampledTexture(binding_map, resource_name);
        }

        core::Status applyBindingMap(core::u32 program, shader::OpenGLShaderBindingMap const &binding_map) {
            core::Status const binding_map_status = shader::validateOpenGLShaderBindingMap(binding_map);
            if (!core::ok(binding_map_status)) {
                return core::fail(binding_map_status.error());
            }

            GLint previous_program = 0;
            glGetIntegerv(GL_CURRENT_PROGRAM, &previous_program);
            glUseProgram(program);

            for (shader::OpenGLUniformBlockBinding const &binding: binding_map.uniform_blocks) {
                GLuint const block_index = glGetUniformBlockIndex(program, binding.glsl_name.c_str());
                if (block_index == GL_INVALID_INDEX) {
                    glUseProgram(static_cast<GLuint>(previous_program));
                    return core::fail(
                        core::ErrorCode::RuntimeError,
                        "Failed to bind uniform block '" + binding.resource_name + "'."
                    );
                }
                glUniformBlockBinding(program, block_index, binding.binding_slot);
            }

            for (shader::OpenGLSampledTextureBinding const &binding: binding_map.sampled_textures) {
                GLint const location = glGetUniformLocation(program, binding.glsl_name.c_str());
                if (location < 0) {
                    glUseProgram(static_cast<GLuint>(previous_program));
                    return core::fail(
                        core::ErrorCode::RuntimeError,
                        "Failed to bind sampled texture '" + binding.resource_name + "'."
                    );
                }
                glUniform1i(location, static_cast<GLint>(binding.texture_unit));
            }

            glUseProgram(static_cast<GLuint>(previous_program));
            return {};
        }

    } // namespace

    GraphicsPipeline::~GraphicsPipeline() {
        destroy();
    }

    core::Status GraphicsPipeline::create(GraphicsPipelineDesc const &desc) {
        if (desc.vertex_source == nullptr || desc.fragment_source == nullptr) {
            return core::fail(core::ErrorCode::InvalidArgument, "Graphics pipeline shader sources cannot be null.");
        }

        destroy();

        core::u32 const vertex_shader = compileShader(GL_VERTEX_SHADER, "vertex", desc.vertex_source);
        if (vertex_shader == 0) {
            return core::fail(core::ErrorCode::RuntimeError, "OpenGL vertex shader compilation failed.");
        }

        core::u32 const fragment_shader = compileShader(GL_FRAGMENT_SHADER, "fragment", desc.fragment_source);
        if (fragment_shader == 0) {
            glDeleteShader(vertex_shader);
            return core::fail(core::ErrorCode::RuntimeError, "OpenGL fragment shader compilation failed.");
        }

        program_ = glCreateProgram();
        glAttachShader(program_, vertex_shader);
        glAttachShader(program_, fragment_shader);
        glLinkProgram(program_);

        glDeleteShader(vertex_shader);
        glDeleteShader(fragment_shader);

        GLint link_status = GL_FALSE;
        glGetProgramiv(program_, GL_LINK_STATUS, &link_status);
        if (link_status != GL_TRUE) {
            DELTA_GRFX_LOG_ERROR("OpenGL graphics pipeline link failed: {}", programInfoLog(program_));
            destroy();
            return core::fail(core::ErrorCode::RuntimeError, "OpenGL graphics pipeline link failed.");
        }

        topology_     = desc.topology;
        depth_state_  = desc.depth_state;
        raster_state_ = desc.raster_state;
        binding_map_  = desc.opengl_binding_map != nullptr ? *desc.opengl_binding_map : shader::OpenGLShaderBindingMap{};

        if (desc.opengl_binding_map != nullptr) {
            core::Status const binding_status = applyBindingMap(program_, binding_map_);
            if (!core::ok(binding_status)) {
                destroy();
                return core::fail(binding_status.error());
            }
        }

        return {};
    }

    void GraphicsPipeline::destroy() {
        if (program_ != 0) {
            glDeleteProgram(program_);
            program_ = 0;
        }

        topology_                 = PrimitiveTopology::TriangleList;
        depth_state_              = {};
        raster_state_             = {};
        binding_map_              = {};
        was_depth_test_enabled_   = false;
        was_cull_face_enabled_    = false;
        previous_depth_mask_      = true;
        previous_depth_func_      = 0;
        previous_polygon_mode_[0] = 0;
        previous_polygon_mode_[1] = 0;
        previous_cull_face_mode_  = 0;
        previous_front_face_      = 0;
    }

    void GraphicsPipeline::swap(GraphicsPipeline &other) noexcept {
        using std::swap;
        swap(program_, other.program_);
        swap(topology_, other.topology_);
        swap(depth_state_, other.depth_state_);
        swap(raster_state_, other.raster_state_);
        swap(binding_map_, other.binding_map_);
        swap(was_depth_test_enabled_, other.was_depth_test_enabled_);
        swap(was_cull_face_enabled_, other.was_cull_face_enabled_);
        swap(previous_depth_mask_, other.previous_depth_mask_);
        swap(previous_depth_func_, other.previous_depth_func_);
        swap(previous_polygon_mode_, other.previous_polygon_mode_);
        swap(previous_cull_face_mode_, other.previous_cull_face_mode_);
        swap(previous_front_face_, other.previous_front_face_);
    }

    void GraphicsPipeline::bind() {
        was_depth_test_enabled_       = glIsEnabled(GL_DEPTH_TEST) == GL_TRUE;
        was_cull_face_enabled_        = glIsEnabled(GL_CULL_FACE) == GL_TRUE;
        GLboolean previous_depth_mask = GL_TRUE;
        glGetBooleanv(GL_DEPTH_WRITEMASK, &previous_depth_mask);
        previous_depth_mask_ = previous_depth_mask == GL_TRUE;
        glGetIntegerv(GL_DEPTH_FUNC, &previous_depth_func_);
        glGetIntegerv(GL_POLYGON_MODE, previous_polygon_mode_);
        glGetIntegerv(GL_CULL_FACE_MODE, &previous_cull_face_mode_);
        glGetIntegerv(GL_FRONT_FACE, &previous_front_face_);

        if (depth_state_.test_enabled) {
            glEnable(GL_DEPTH_TEST);
        } else {
            glDisable(GL_DEPTH_TEST);
        }
        glDepthMask(depth_state_.write_enabled ? GL_TRUE : GL_FALSE);
        glDepthFunc(depthCompareOpToOpenGL(depth_state_.compare_op));

        glPolygonMode(GL_FRONT_AND_BACK, rasterFillModeToOpenGL(raster_state_.fill_mode));
        if (raster_state_.cull_mode == CullMode::None) {
            glDisable(GL_CULL_FACE);
        } else {
            glEnable(GL_CULL_FACE);
            glCullFace(cullModeToOpenGL(raster_state_.cull_mode));
        }
        glFrontFace(frontFaceToOpenGL(raster_state_.front_face));

        glUseProgram(program_);
    }

    void GraphicsPipeline::unbind() {
        glUseProgram(0);

        if (was_depth_test_enabled_) {
            glEnable(GL_DEPTH_TEST);
        } else {
            glDisable(GL_DEPTH_TEST);
        }
        glDepthMask(previous_depth_mask_ ? GL_TRUE : GL_FALSE);
        if (previous_depth_func_ != 0) {
            glDepthFunc(static_cast<GLenum>(previous_depth_func_));
        }

        if (previous_polygon_mode_[0] != 0) {
            glPolygonMode(GL_FRONT_AND_BACK, static_cast<GLenum>(previous_polygon_mode_[0]));
        }
        if (was_cull_face_enabled_) {
            glEnable(GL_CULL_FACE);
        } else {
            glDisable(GL_CULL_FACE);
        }
        if (previous_cull_face_mode_ != 0) {
            glCullFace(static_cast<GLenum>(previous_cull_face_mode_));
        }
        if (previous_front_face_ != 0) {
            glFrontFace(static_cast<GLenum>(previous_front_face_));
        }
    }

    bool GraphicsPipeline::bindUniformBlock(char const *block_name, core::u32 binding_slot) {
        if (program_ == 0 || block_name == nullptr) {
            return false;
        }

        GLuint const block_index = glGetUniformBlockIndex(program_, block_name);
        if (block_index == GL_INVALID_INDEX) {
            return false;
        }

        glUniformBlockBinding(program_, block_index, binding_slot);
        return true;
    }

    void GraphicsPipeline::setMat4(char const *name, math::Mat4x4 const &value) {
        GLint const location = glGetUniformLocation(program_, name);
        if (location >= 0) {
            glUniformMatrix4fv(location, 1, GL_TRUE, value.raw());
        }
    }

    void GraphicsPipeline::setVec4(char const *name, math::Vec4 const &value) {
        GLint const location = glGetUniformLocation(program_, name);
        if (location >= 0) {
            glUniform4f(location, value.x, value.y, value.z, value.w);
        }
    }

    void GraphicsPipeline::setInt(char const *name, int value) {
        GLint const location = glGetUniformLocation(program_, name);
        if (location >= 0) {
            glUniform1i(location, value);
        }
    }

    core::Status GraphicsPipeline::bindResourceSet(ResourceSet const &resource_set) const {
        if (program_ == 0) {
            return core::fail(core::ErrorCode::InvalidArgument, "Graphics pipeline is not valid.");
        }

        ResourceSetDesc const &desc = resource_set.desc();
        for (UniformBufferBinding const &binding: desc.uniform_buffers) {
            if (binding.buffer == nullptr) {
                continue;
            }
            shader::OpenGLUniformBlockBinding const *opengl_binding =
                findUniformBlockBinding(binding_map_, binding.resource_name);
            if (opengl_binding == nullptr) {
                continue;
            }
            binding.buffer->bindToSlot(opengl_binding->binding_slot);
        }

        for (Texture2DBinding const &binding: desc.textures_2d) {
            if (binding.texture == nullptr && binding.texture_view == nullptr) {
                continue;
            }
            shader::OpenGLSampledTextureBinding const *opengl_binding =
                findSampledTextureBinding(binding_map_, binding.resource_name);
            if (opengl_binding == nullptr) {
                continue;
            }
            if (binding.texture != nullptr) {
                binding.texture->bindToSlot(opengl_binding->texture_unit);
            } else {
                binding.texture_view->bindToSlot(opengl_binding->texture_unit);
            }
        }

        for (TextureCubeBinding const &binding: desc.texture_cubes) {
            if (binding.texture == nullptr && binding.texture_view == nullptr) {
                continue;
            }
            shader::OpenGLSampledTextureBinding const *opengl_binding =
                findSampledTextureBinding(binding_map_, binding.resource_name);
            if (opengl_binding == nullptr) {
                continue;
            }
            if (binding.texture != nullptr) {
                binding.texture->bindToSlot(opengl_binding->texture_unit);
            } else {
                binding.texture_view->bindToSlot(opengl_binding->texture_unit);
            }
        }

        return {};
    }

    bool GraphicsPipeline::isValid() const {
        return program_ != 0;
    }

} // namespace delta::grfx::rhi
