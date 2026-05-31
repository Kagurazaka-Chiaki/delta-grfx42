#include "shader/slang_toolchain.hpp"

#include "shader/detail/environment.hpp"

#include <filesystem>
#include <system_error>

namespace delta::grfx::shader {
    std::filesystem::path defaultSlangExecutablePath() {
        std::filesystem::path const explicit_path = slangExecutablePathFromEnvironment();
        if (!explicit_path.empty()) {
            return explicit_path;
        }

        std::filesystem::path const vulkan_sdk_path = slangExecutablePathFromVulkanSdk();
        if (!vulkan_sdk_path.empty()) {
            return vulkan_sdk_path;
        }

        return std::filesystem::path{"slangc"};
    }

    std::filesystem::path slangExecutablePathFromEnvironment() {
        return detail::environmentPath("DELTA_GRFX_SLANGC");
    }

    std::filesystem::path slangExecutablePathFromVulkanSdk() {
        std::filesystem::path const vulkan_sdk_root = detail::environmentPath("VULKAN_SDK");
        if (vulkan_sdk_root.empty()) {
            return {};
        }

        std::filesystem::path const candidate = slangExecutablePathFromVulkanSdk(vulkan_sdk_root);
        std::error_code             error_code;
        if (!std::filesystem::exists(candidate, error_code) || error_code) {
            return {};
        }
        return candidate;
    }

    std::filesystem::path slangExecutablePathFromVulkanSdk(std::filesystem::path const &vulkan_sdk_root) {
        if (vulkan_sdk_root.empty()) {
            return {};
        }

#if defined(_WIN32)
        return vulkan_sdk_root / "Bin" / "slangc.exe";
#else
        return vulkan_sdk_root / "bin" / "slangc";
#endif
    }

    bool isExplicitSlangCompilerPath(std::filesystem::path const &path) {
        return path.has_root_path() || path.has_parent_path();
    }

} // namespace delta::grfx::shader
