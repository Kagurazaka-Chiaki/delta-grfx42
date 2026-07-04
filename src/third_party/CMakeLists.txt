if(EXISTS "${DELTA_GRFX_THIRD_PARTY_DIR}/stb/stb_image.h")
    add_library(delta_grfx_src_third_party STATIC EXCLUDE_FROM_ALL
        stb_image_impl.cpp
        stb_image_write_impl.cpp
        tiny_gltf_impl.cpp
    )

    delta_grfx_use_common(delta_grfx_src_third_party PUBLIC)

    target_include_directories(delta_grfx_src_third_party PUBLIC
        $<BUILD_INTERFACE:${DELTA_GRFX_THIRD_PARTY_DIR}/stb>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/third_party/stb>
    )

    target_link_libraries(delta_grfx_src_third_party PRIVATE
        ${DELTA_GRFX_TINYGLTF_TARGET}
    )
else()
    add_library(delta_grfx_src_third_party INTERFACE)

    delta_grfx_use_common(delta_grfx_src_third_party INTERFACE)
endif()
