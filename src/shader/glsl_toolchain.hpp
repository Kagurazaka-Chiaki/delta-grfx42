#ifndef DELTA_GRFX_SHADER_GLSL_TOOLCHAIN_HPP
#define DELTA_GRFX_SHADER_GLSL_TOOLCHAIN_HPP

#include <filesystem>

namespace delta::grfx::shader {

    [[nodiscard]] std::filesystem::path defaultGlslCompilerExecutablePath();
    [[nodiscard]] std::filesystem::path glslCompilerExecutablePathFromEnvironment();
    [[nodiscard]] std::filesystem::path glslCompilerExecutablePathFromVulkanSdk();
    [[nodiscard]] std::filesystem::path glslCompilerExecutablePathFromVulkanSdk(
        std::filesystem::path const &vulkan_sdk_root
    );
    [[nodiscard]] bool isExplicitGlslCompilerPath(std::filesystem::path const &path);

} // namespace delta::grfx::shader

#endif // DELTA_GRFX_SHADER_GLSL_TOOLCHAIN_HPP
