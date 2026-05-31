#include "shader/glsl_toolchain.hpp"

#include <doctest/doctest.h>

#include <filesystem>

namespace delta::grfx::shader {
    namespace {

        TEST_CASE("GLSL toolchain detects explicit executable paths") {
            CHECK_FALSE(isExplicitGlslCompilerPath(std::filesystem::path{"glslc"}));
            CHECK(isExplicitGlslCompilerPath(std::filesystem::path{"tools"} / "glslc"));

#if defined(_WIN32)
            CHECK(isExplicitGlslCompilerPath(std::filesystem::path{"C:/VulkanSDK/Bin/glslc.exe"}));
#else
            CHECK(isExplicitGlslCompilerPath(std::filesystem::path{"/opt/vulkan/bin/glslc"}));
#endif
        }

        TEST_CASE("GLSL toolchain derives executable path from Vulkan SDK root") {
            std::filesystem::path const root{"D:/VulkanSDK/1.4.341.1"};
            std::filesystem::path const path = glslCompilerExecutablePathFromVulkanSdk(root);

#if defined(_WIN32)
            CHECK(path == root / "Bin" / "glslc.exe");
#else
            CHECK(path == root / "bin" / "glslc");
#endif
        }

        TEST_CASE("GLSL toolchain default executable path is always available as a command") {
            CHECK(!defaultGlslCompilerExecutablePath().empty());
        }

    } // namespace
} // namespace delta::grfx::shader
