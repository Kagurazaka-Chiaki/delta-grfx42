include(cmake/engine_sources.cmake)
include(cmake/engine_headers.cmake)
include(cmake/interface_headers.cmake)

add_subdirectory(core)
add_subdirectory(math)
add_subdirectory(color)
add_subdirectory(geometry)

delta_grfx_add_object_static_module(
    OBJECT_TARGET delta_grfx_engine_objects
    STATIC_TARGET delta_grfx_engine
    SOURCES
        ${DELTA_GRFX_ENGINE_SOURCES}
    OBJECT_PRIVATE_LIBS
        delta_grfx_core
        delta_grfx_color
        ${DELTA_GRFX_APP_GLFW_TARGET}
        ${DELTA_GRFX_GLAD_TARGET}
        ${DELTA_GRFX_IMGUI_TARGET}
        ${DELTA_GRFX_JSON_TARGET}
        ${DELTA_GRFX_TINYGLTF_TARGET}
        ${DELTA_GRFX_TINYOBJLOADER_TARGET}
    STATIC_PUBLIC_LIBS
        delta_grfx_core
    STATIC_PRIVATE_LIBS
        ${DELTA_GRFX_APP_GLFW_TARGET}
        ${DELTA_GRFX_GLAD_TARGET}
        ${DELTA_GRFX_IMGUI_TARGET}
        opengl32
)

target_sources(delta_grfx_engine PUBLIC
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        ${DELTA_GRFX_ENGINE_HEADERS}
)

add_library(delta_grfx_coordinate INTERFACE)

delta_grfx_use_common(delta_grfx_coordinate INTERFACE)

target_link_libraries(delta_grfx_coordinate INTERFACE
    delta_grfx_math
)

target_sources(delta_grfx_coordinate INTERFACE
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        ${DELTA_GRFX_COORDINATE_HEADERS}
)

add_library(delta_grfx_mesh INTERFACE)

delta_grfx_use_common(delta_grfx_mesh INTERFACE)

target_link_libraries(delta_grfx_mesh INTERFACE
    delta_grfx_core
    delta_grfx_math
)

target_sources(delta_grfx_mesh INTERFACE
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        ${DELTA_GRFX_MESH_HEADERS}
)

add_library(delta_grfx_asset INTERFACE)

delta_grfx_use_common(delta_grfx_asset INTERFACE)

target_link_libraries(delta_grfx_asset INTERFACE
    delta_grfx_coordinate
    delta_grfx_core
    delta_grfx_mesh
)

target_sources(delta_grfx_asset INTERFACE
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        ${DELTA_GRFX_ASSET_HEADERS}
)

add_library(delta_grfx_shader INTERFACE)

delta_grfx_use_common(delta_grfx_shader INTERFACE)

target_link_libraries(delta_grfx_shader INTERFACE
    delta_grfx_asset
    delta_grfx_core
)

target_sources(delta_grfx_shader INTERFACE
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        ${DELTA_GRFX_SHADER_HEADERS}
)

add_library(delta_grfx_camera INTERFACE)

delta_grfx_use_common(delta_grfx_camera INTERFACE)

target_link_libraries(delta_grfx_camera INTERFACE
    delta_grfx_coordinate
    delta_grfx_geometry
    delta_grfx_math
)

target_sources(delta_grfx_camera INTERFACE
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        ${DELTA_GRFX_CAMERA_HEADERS}
)

add_library(delta_grfx_scene INTERFACE)

delta_grfx_use_common(delta_grfx_scene INTERFACE)

target_link_libraries(delta_grfx_scene INTERFACE
    delta_grfx_asset
    delta_grfx_camera
    delta_grfx_coordinate
    delta_grfx_geometry
    ${DELTA_GRFX_JSON_TARGET}
    delta_grfx_mesh
)

target_sources(delta_grfx_scene INTERFACE
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        ${DELTA_GRFX_SCENE_HEADERS}
)

target_link_libraries(delta_grfx_engine_objects PRIVATE
    delta_grfx_asset
    delta_grfx_camera
    delta_grfx_color
    delta_grfx_coordinate
    delta_grfx_mesh
    delta_grfx_scene
    delta_grfx_shader
)

target_link_libraries(delta_grfx_engine PUBLIC
    delta_grfx_asset
    delta_grfx_camera
    delta_grfx_color
    delta_grfx_coordinate
    delta_grfx_mesh
    delta_grfx_scene
    delta_grfx_shader
)

if(EXISTS "${DELTA_GRFX_THIRD_PARTY_DIR}/stb/stb_image.h")
    add_library(delta_grfx_src_third_party STATIC EXCLUDE_FROM_ALL
        third_party/stb_image_impl.cpp
    )

    delta_grfx_use_common(delta_grfx_src_third_party PUBLIC)

    target_include_directories(delta_grfx_src_third_party PUBLIC
        $<BUILD_INTERFACE:${DELTA_GRFX_THIRD_PARTY_DIR}/stb>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/third_party/stb>
    )
else()
    add_library(delta_grfx_src_third_party INTERFACE)

    delta_grfx_use_common(delta_grfx_src_third_party INTERFACE)
endif()

target_link_libraries(delta_grfx_engine_objects PRIVATE
    delta_grfx_src_third_party
)

target_link_libraries(delta_grfx_engine PUBLIC
    delta_grfx_src_third_party
)
