#include "rhi/context.hpp"

#include "core/logger.hpp"
#include "rhi/types.hpp"

#include <glad/glad.h>

#include <string_view>

namespace delta::grfx::rhi {
    namespace {

        [[nodiscard]] std::string_view openGlString(GLenum name) noexcept {
            GLubyte const *value = glGetString(name);
            if (value == nullptr) {
                return "unknown";
            }

            return reinterpret_cast<char const *>(value);
        }

    } // namespace

    core::Status initialize(OpenGlProcAddressLoader load_proc) {
        if (gladLoadGLLoader(load_proc) == 0) {
            return core::fail(core::ErrorCode::RuntimeError, "Failed to initialize OpenGL function loader.");
        }
        glEnable(GL_FRAMEBUFFER_SRGB);
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

        DELTA_GRFX_LOG_INFO("render : opengl vendor {}", openGlString(GL_VENDOR));
        DELTA_GRFX_LOG_INFO("render : opengl renderer {}", openGlString(GL_RENDERER));
        DELTA_GRFX_LOG_INFO("render : opengl version {}", openGlString(GL_VERSION));

        return {};
    }

    void clearDefaultFramebuffer(Extent2D extent, ClearColor color) {
        glViewport(0, 0, extent.width, extent.height);
        glClearColor(color.red, color.green, color.blue, color.alpha);
        glClear(GL_COLOR_BUFFER_BIT);
    }

} // namespace delta::grfx::rhi
