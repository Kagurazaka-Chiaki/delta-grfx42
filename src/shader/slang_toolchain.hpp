#ifndef DELTA_GRFX_SHADER_SLANG_TOOLCHAIN_HPP
#define DELTA_GRFX_SHADER_SLANG_TOOLCHAIN_HPP

#include <filesystem>

namespace delta::grfx::shader {

    [[nodiscard]] std::filesystem::path defaultSlangExecutablePath();
    [[nodiscard]] std::filesystem::path slangExecutablePathFromEnvironment();
    [[nodiscard]] std::filesystem::path slangExecutablePathFromVulkanSdk();
    [[nodiscard]] std::filesystem::path slangExecutablePathFromVulkanSdk(std::filesystem::path const &vulkan_sdk_root);
    [[nodiscard]] bool                  isExplicitSlangCompilerPath(std::filesystem::path const &path);

} // namespace delta::grfx::shader

#endif // DELTA_GRFX_SHADER_SLANG_TOOLCHAIN_HPP
