include_guard(GLOBAL)

if(DELTA_GRFX_USE_THIRD_PARTY_SUBMODULES)
    delta_grfx_require_submodule(tinygltf "tinygltf/tiny_gltf.h")
    set(DELTA_GRFX_TINYGLTF_INCLUDE_DIR "${DELTA_GRFX_THIRD_PARTY_DIR}/tinygltf")
    message(STATUS "Dependency tinygltf: submodule -> ${DELTA_GRFX_TINYGLTF_INCLUDE_DIR}")
else()
    find_path(DELTA_GRFX_TINYGLTF_INCLUDE_DIR tiny_gltf.h REQUIRED)
    message(STATUS "Dependency tinygltf: include -> ${DELTA_GRFX_TINYGLTF_INCLUDE_DIR}")
endif()

if(NOT TARGET delta_grfx_dep_tinygltf)
    add_library(delta_grfx_dep_tinygltf INTERFACE)
    target_include_directories(delta_grfx_dep_tinygltf INTERFACE
        $<BUILD_INTERFACE:${DELTA_GRFX_TINYGLTF_INCLUDE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/third_party/tinygltf>
    )
endif()
set(DELTA_GRFX_TINYGLTF_TARGET delta_grfx_dep_tinygltf)
