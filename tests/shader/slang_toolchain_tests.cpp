#include "shader/slang_toolchain.hpp"

#include <doctest/doctest.h>

#include <filesystem>

namespace delta::grfx::shader {
    namespace {

        TEST_CASE("Slang toolchain detects explicit executable paths") {
            CHECK_FALSE(isExplicitSlangCompilerPath(std::filesystem::path{"slangc"}));
            CHECK(isExplicitSlangCompilerPath(std::filesystem::path{"tools"} / "slangc"));

#if defined(_WIN32)
            CHECK(isExplicitSlangCompilerPath(std::filesystem::path{"C:/VulkanSDK/Bin/slangc.exe"}));
#else
            CHECK(isExplicitSlangCompilerPath(std::filesystem::path{"/opt/vulkan/bin/slangc"}));
#endif
        }

        TEST_CASE("Slang toolchain derives executable path from Vulkan SDK root") {
            std::filesystem::path const root{"D:/VulkanSDK/1.4.341.1"};
            std::filesystem::path const path = slangExecutablePathFromVulkanSdk(root);

#if defined(_WIN32)
            CHECK(path == root / "Bin" / "slangc.exe");
#else
            CHECK(path == root / "bin" / "slangc");
#endif
        }

        TEST_CASE("Slang toolchain default executable path is always available as a command") {
            CHECK(!defaultSlangExecutablePath().empty());
        }

    } // namespace
} // namespace delta::grfx::shader
