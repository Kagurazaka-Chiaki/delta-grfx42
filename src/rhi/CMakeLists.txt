add_library(delta_grfx_rhi STATIC
    opengl/compute_pipeline.cpp
    opengl/context.cpp
    opengl/dynamic_vertex_buffer.cpp
    opengl/graphics_pipeline.cpp
    opengl/mesh_buffer.cpp
    opengl/render_target.cpp
    opengl/texture.cpp
    opengl/uniform_buffer.cpp
)

delta_grfx_use_common(delta_grfx_rhi PUBLIC)

target_link_libraries(delta_grfx_rhi
    PUBLIC
        delta_grfx_core
        delta_grfx_math
    PRIVATE
        ${DELTA_GRFX_GLAD_TARGET}
        opengl32
)

target_sources(delta_grfx_rhi PUBLIC
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        context.hpp
        compute_pipeline.hpp
        dynamic_vertex_buffer.hpp
        format.hpp
        graphics_pipeline.hpp
        mesh_buffer.hpp
        render_target.hpp
        resource_binding.hpp
        resource_set.hpp
        texture.hpp
        texture_transform.hpp
        types.hpp
        uniform_buffer.hpp
)
