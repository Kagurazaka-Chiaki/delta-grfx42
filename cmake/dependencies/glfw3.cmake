include_guard(GLOBAL)

option(
    DELTA_GRFX_ENABLE_GLFW3_SUBMODULE
    "Build GLFW3 from third_party/glfw3 instead of package manager."
    ${DELTA_GRFX_USE_THIRD_PARTY_SUBMODULES}
)

if(DELTA_GRFX_ENABLE_GLFW3_SUBMODULE)
    delta_grfx_require_submodule(glfw "glfw3/CMakeLists.txt")
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    add_subdirectory("${DELTA_GRFX_THIRD_PARTY_DIR}/glfw3" "${CMAKE_BINARY_DIR}/third_party/glfw3" EXCLUDE_FROM_ALL)
    set(DELTA_GRFX_GLFW_TARGET glfw)
    message(STATUS "Dependency glfw: submodule -> ${DELTA_GRFX_THIRD_PARTY_DIR}/glfw3")
else()
    find_package(glfw3 CONFIG REQUIRED)
    set(DELTA_GRFX_GLFW_TARGET glfw)
    message(STATUS "Dependency glfw: package -> ${glfw3_DIR}")
endif()
