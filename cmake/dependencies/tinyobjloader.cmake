include_guard(GLOBAL)

if(DELTA_GRFX_USE_THIRD_PARTY_SUBMODULES)
    delta_grfx_require_submodule(tinyobjloader "tinyobjloader/tiny_obj_loader.h")
    set(DELTA_GRFX_TINYOBJLOADER_INCLUDE_DIR "${DELTA_GRFX_THIRD_PARTY_DIR}/tinyobjloader")
    message(STATUS "Dependency tinyobjloader: submodule -> ${DELTA_GRFX_TINYOBJLOADER_INCLUDE_DIR}")
else()
    find_path(DELTA_GRFX_TINYOBJLOADER_INCLUDE_DIR tiny_obj_loader.h REQUIRED)
    message(STATUS "Dependency tinyobjloader: include -> ${DELTA_GRFX_TINYOBJLOADER_INCLUDE_DIR}")
endif()

if(NOT TARGET delta_grfx_dep_tinyobjloader)
    add_library(delta_grfx_dep_tinyobjloader INTERFACE)
    target_include_directories(delta_grfx_dep_tinyobjloader INTERFACE
        $<BUILD_INTERFACE:${DELTA_GRFX_TINYOBJLOADER_INCLUDE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/third_party/tinyobjloader>
    )
endif()
set(DELTA_GRFX_TINYOBJLOADER_TARGET delta_grfx_dep_tinyobjloader)
