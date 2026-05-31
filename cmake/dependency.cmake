include_guard(GLOBAL)

# Dependency strategy:
# 1) Prefer local git submodules under third_party/
# 2) Fallback to find_package(...) / find_path(...) when explicitly requested.

include("${CMAKE_CURRENT_LIST_DIR}/dependencies/common.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dependencies/doctest.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dependencies/glfw3.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dependencies/sdl3.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dependencies/glm.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dependencies/glad.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dependencies/stb.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dependencies/tinyobjloader.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dependencies/tinygltf.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dependencies/vulkan_stack.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dependencies/imgui.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dependencies/spdlog.cmake")
