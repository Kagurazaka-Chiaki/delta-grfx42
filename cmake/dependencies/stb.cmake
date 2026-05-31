include_guard(GLOBAL)

if(DELTA_GRFX_USE_THIRD_PARTY_SUBMODULES)
    delta_grfx_require_submodule(stb "stb/stb_image.h")
    set(DELTA_GRFX_STB_INCLUDE_DIR "${DELTA_GRFX_THIRD_PARTY_DIR}/stb")
    message(STATUS "Dependency stb: submodule -> ${DELTA_GRFX_STB_INCLUDE_DIR}")
else()
    find_path(DELTA_GRFX_STB_INCLUDE_DIR stb_image.h REQUIRED)
    message(STATUS "Dependency stb: include -> ${DELTA_GRFX_STB_INCLUDE_DIR}")
endif()

if(NOT TARGET delta_grfx_dep_stb)
    add_library(delta_grfx_dep_stb INTERFACE)
    target_include_directories(delta_grfx_dep_stb INTERFACE
        $<BUILD_INTERFACE:${DELTA_GRFX_STB_INCLUDE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/third_party/stb>
    )
endif()
set(DELTA_GRFX_STB_TARGET delta_grfx_dep_stb)

if(NOT TARGET delta_grfx_dep_stb_image)
    add_library(delta_grfx_dep_stb_image STATIC
        "${PROJECT_SOURCE_DIR}/src/third_party/stb_image_impl.cpp"
    )
    target_link_libraries(delta_grfx_dep_stb_image PUBLIC delta_grfx_dep_stb)
endif()
set(DELTA_GRFX_STB_IMAGE_TARGET delta_grfx_dep_stb_image)
