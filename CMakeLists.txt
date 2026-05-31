cmake_minimum_required(VERSION 3.31)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

project(delta_grfx02 LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules")

include(GNUInstallDirs)
include(cmake/function.cmake)

option(BUILD_TESTING "Build tests" ON)
option(DELTA_GRFX_ENABLE_DEPENDENCIES "Configure third-party dependency targets." OFF)
option(DELTA_GRFX_USE_THIRD_PARTY_SUBMODULES "Prefer dependencies from third_party git submodules when supported by the dependency wrapper." ON)
option(DELTA_GRFX_BUILD_DEMOS "Build demo executables." ON)
option(DELTA_GRFX_ENABLE_RTTI "Enable C++ RTTI for project targets." OFF)

set(DELTA_GRFX_THIRD_PARTY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party" CACHE PATH "Third-party dependency root.")

add_library(delta_project_options INTERFACE)
target_compile_features(delta_project_options INTERFACE cxx_std_23)

if(NOT DELTA_GRFX_ENABLE_RTTI)
    if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        target_compile_options(delta_project_options INTERFACE
            $<$<COMPILE_LANGUAGE:CXX>:/GR->
        )
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(AppleClang|Clang|GNU)$")
        target_compile_options(delta_project_options INTERFACE
            $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
        )
    endif()
endif()

add_library(delta_project_headers INTERFACE)
target_include_directories(delta_project_headers INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

include(cmake/dependencies/common.cmake)
include(cmake/dependencies/glfw3.cmake)
include(cmake/dependencies/glad.cmake)
include(cmake/dependencies/imgui.cmake)
include(cmake/dependencies/json.cmake)
include(cmake/dependencies/spdlog.cmake)
include(cmake/dependencies/tinygltf.cmake)
include(cmake/dependencies/tinyobjloader.cmake)

set(DELTA_GRFX_APP_GLFW_TARGET ${DELTA_GRFX_GLFW_TARGET})

add_subdirectory(src)

add_executable(delta_grfx02 main.cpp)
delta_grfx_use_common(delta_grfx02 PRIVATE)
delta_grfx_set_content_root(delta_grfx02 "${PROJECT_SOURCE_DIR}/content")
target_link_libraries(delta_grfx02 PRIVATE delta_grfx_engine)

add_executable(delta_grfx02_console cli.cpp)
delta_grfx_use_common(delta_grfx02_console PRIVATE)
delta_grfx_set_content_root(delta_grfx02_console "${PROJECT_SOURCE_DIR}/content")
target_link_libraries(delta_grfx02_console PRIVATE delta_grfx_engine)

if(DELTA_GRFX_BUILD_DEMOS)
    add_subdirectory(demos)
endif()

if(BUILD_TESTING)
    include(CTest)

    if(NOT TARGET doctest::doctest)
        if(DELTA_GRFX_USE_THIRD_PARTY_SUBMODULES AND EXISTS "${DELTA_GRFX_THIRD_PARTY_DIR}/doctest/CMakeLists.txt")
            set(DOCTEST_WITH_TESTS OFF CACHE BOOL "" FORCE)
            add_subdirectory("${DELTA_GRFX_THIRD_PARTY_DIR}/doctest" "${CMAKE_BINARY_DIR}/third_party/doctest" EXCLUDE_FROM_ALL)
            set(DELTA_GRFX_DOCTEST_TARGET doctest::doctest)
        else()
            find_package(doctest CONFIG REQUIRED)
            set(DELTA_GRFX_DOCTEST_TARGET doctest::doctest)
        endif()
    elseif(NOT DEFINED DELTA_GRFX_DOCTEST_TARGET)
        set(DELTA_GRFX_DOCTEST_TARGET doctest::doctest)
    endif()

    add_subdirectory(tests)
endif()
