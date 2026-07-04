include(cmake/engine_sources.cmake)
include(cmake/engine_headers.cmake)
include(cmake/interface_headers.cmake)

add_subdirectory(core)
add_subdirectory(math)
add_subdirectory(color)
add_subdirectory(geometry)
add_subdirectory(coordinate)
add_subdirectory(rhi)
add_subdirectory(third_party)

delta_grfx_add_object_static_module(
    OBJECT_TARGET delta_grfx_engine_objects
    STATIC_TARGET delta_grfx_engine
    SOURCES
        ${DELTA_GRFX_ENGINE_SOURCES}
    OBJECT_PRIVATE_LIBS
        delta_grfx_core
        delta_grfx_color
        delta_grfx_rhi
        ${DELTA_GRFX_APP_GLFW_TARGET}
        ${DELTA_GRFX_IMGUI_TARGET}
        ${DELTA_GRFX_JSON_TARGET}
        ${DELTA_GRFX_TINYGLTF_TARGET}
        ${DELTA_GRFX_TINYOBJLOADER_TARGET}
    STATIC_PUBLIC_LIBS
        delta_grfx_core
    STATIC_PRIVATE_LIBS
        ${DELTA_GRFX_APP_GLFW_TARGET}
        ${DELTA_GRFX_IMGUI_TARGET}
)

target_sources(delta_grfx_engine PUBLIC
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        ${DELTA_GRFX_ENGINE_HEADERS}
)

add_subdirectory(camera)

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
    delta_grfx_rhi
)

target_sources(delta_grfx_shader INTERFACE
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        ${DELTA_GRFX_SHADER_HEADERS}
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
    delta_grfx_rhi
    delta_grfx_scene
    delta_grfx_shader
)

target_link_libraries(delta_grfx_engine PUBLIC
    delta_grfx_asset
    delta_grfx_camera
    delta_grfx_color
    delta_grfx_coordinate
    delta_grfx_mesh
    delta_grfx_rhi
    delta_grfx_scene
    delta_grfx_shader
)

target_link_libraries(delta_grfx_engine_objects PRIVATE
    delta_grfx_src_third_party
)

target_link_libraries(delta_grfx_engine PUBLIC
    delta_grfx_src_third_party
)
