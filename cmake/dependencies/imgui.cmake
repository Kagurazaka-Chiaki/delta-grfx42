include_guard(GLOBAL)

if(DELTA_GRFX_USE_THIRD_PARTY_SUBMODULES)
    delta_grfx_require_submodule(imgui "imgui/imgui.h")
else()
    message(FATAL_ERROR "imgui currently requires the third_party/imgui submodule.")
endif()

if(NOT TARGET delta_grfx_dep_imgui)
    add_library(delta_grfx_dep_imgui STATIC
        "${DELTA_GRFX_THIRD_PARTY_DIR}/imgui/imgui.cpp"
        "${DELTA_GRFX_THIRD_PARTY_DIR}/imgui/imgui_draw.cpp"
        "${DELTA_GRFX_THIRD_PARTY_DIR}/imgui/imgui_tables.cpp"
        "${DELTA_GRFX_THIRD_PARTY_DIR}/imgui/imgui_widgets.cpp"
        "${DELTA_GRFX_THIRD_PARTY_DIR}/imgui/imgui_demo.cpp"
        "${DELTA_GRFX_THIRD_PARTY_DIR}/imgui/backends/imgui_impl_glfw.cpp"
        "${DELTA_GRFX_THIRD_PARTY_DIR}/imgui/backends/imgui_impl_opengl3.cpp"
    )
    target_include_directories(delta_grfx_dep_imgui PUBLIC
        $<BUILD_INTERFACE:${DELTA_GRFX_THIRD_PARTY_DIR}/imgui>
        $<BUILD_INTERFACE:${DELTA_GRFX_THIRD_PARTY_DIR}/imgui/backends>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/third_party/imgui>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/third_party/imgui/backends>
    )
    target_compile_definitions(delta_grfx_dep_imgui PUBLIC
        IMGUI_IMPL_OPENGL_LOADER_GLAD
    )
    target_link_libraries(delta_grfx_dep_imgui PUBLIC
        ${DELTA_GRFX_GLFW_TARGET}
        ${DELTA_GRFX_GLAD_TARGET}
    )
endif()
set(DELTA_GRFX_IMGUI_TARGET delta_grfx_dep_imgui)
message(STATUS "Dependency imgui: submodule -> ${DELTA_GRFX_THIRD_PARTY_DIR}/imgui")
